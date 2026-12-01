/* ML-MC-F5: one integrated two-engine x three-protocol C23 experiment.
 * External changes in the mathematical target are declared in a CSV bank;
 * loss jumps across contexts are kept separate from within-step learning.
 * No motor or policy is modified based on observed outcomes.
 */
#include "vmar_mlp/dynamics.h"
#include "vmar_mlp_rl/rl.h"
#include "vmar_ml/meta_execution.h"
#include "vmar_ml/trace.h"
#include "vmar_ml/metrics.h"
#include "vmar_ml/regimes.h"
#include "vmar_ml/frontier.h"
#include "vmar_ml/evaluation.h"

#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAIRS = 3, PROTOCOLS = 3, UPDATES = 24, RL_SAMPLES = 4, MAX_PARAMS = 4 };
typedef enum context_kind { SUPERVISED = 0, RL_FITTED_Q = 1 } context_kind;
typedef struct protocol_case {
    char id[32];
    int period;
    double amplitude;
    size_t change_at;
} protocol_case;
typedef struct bank_case {
    uint64_t seed;
    double supervised[2];
    double rl[4];
} bank_case;
typedef struct engine_context {
    context_kind kind;
    vmar_mlp_model *online;
    vmar_mlp_model *target;
    double memory[2];
    double time;
    size_t steps;
    double td_rmse;
    double forcing;
    double supervised_y[3];
    vmar_mlp_rl_transition transitions[RL_SAMPLES];
} engine_context;
typedef struct run_info {
    vmar_ml_trace *trace;
    char id[96];
    double loss_initial, loss_final;
    double grad_initial;
    double eta_final;
    double nominal_final, nominal_initial;
    size_t accepted, high_gradient, eta_at_min, regressions;
} run_info;

static const double sup_x[] = {-1.0, 0.0, 1.0};
static const double sup_y[] = {-0.6, 0.2, 1.0};
static const double rl_x[] = {-1.0, 0.0, 0.5, 1.0};
static const double rl_next0[] = {-0.5};
static const double rl_next1[] = {1.0};
static const double rl_next3[] = {0.25};
static const vmar_mlp_rl_transition rl_bank[RL_SAMPLES] = {
    {&rl_x[0], 0,  0.2, rl_next0, 0, 0},
    {&rl_x[1], 1,  0.7, rl_next1, 0, 0},
    {&rl_x[2], 0, -0.6, NULL,     1, 0},
    {&rl_x[3], 1,  1.0, rl_next3, 0, 1}
};

/* k=0 uses the k=1 objective. All policies observe identical exogenous
 * schedules; no phase depends on an action or on a learned parameter. */
static double phase_at(const protocol_case *p, size_t k) {
    if (strcmp(p->id,"regular")==0) return 0.0;
    if (strcmp(p->id,"periodic")==0) {
        size_t phase=((k ? k : 1u)-1u)/(size_t)p->period;
        return phase%2u == 0u ? p->amplitude : -p->amplitude;
    }
    return k>=p->change_at ? p->amplitude : 0.0;
}
static void set_forcing(engine_context *e, double shift) {
    e->forcing=shift;
    for(size_t i=0;i<3;++i)e->supervised_y[i]=sup_y[i]+shift;
    for(size_t i=0;i<RL_SAMPLES;++i) {
        e->transitions[i]=rl_bank[i];
        e->transitions[i].reward=rl_bank[i].reward+shift;
    }
}

static void demand(int valid, const char *why) {
    if (!valid) { fprintf(stderr, "ML-MC-F5 ERROR: %s\n", why); exit(2); }
}
static const char *engine_id(context_kind kind) {
    return kind == SUPERVISED ? "supervised_mlp" : "frozen_bellman_rl";
}
static size_t num_params(context_kind kind) {
    return kind == SUPERVISED ? 2u : 4u;
}
static const char *loss_id(context_kind kind) {
    return kind == SUPERVISED ? "supervised_mse" : "frozen_target_td_full_mse";
}
static const char *dataset_id(context_kind kind) {
    return kind == SUPERVISED ? "linear_three_samples" : "bellman_four_transitions";
}

/* The reported RL loss is the freshly evaluated, full-output MSE for the
 * current online Q network. Its derivative is a SEMI-gradient with fixed
 * per-observation Bellman targets (the fixed target network never moves).
 */
static vmar_ml_status measure_rl(engine_context *e, double *loss,
                                 double gradient[4], double *td_rmse) {
    double q[RL_SAMPLES * 2], next_q[RL_SAMPLES * 2] = {0};
    double td[RL_SAMPLES], full[RL_SAMPLES * 2];
    for (size_t i = 0; i < RL_SAMPLES; ++i) {
        if (vmar_mlp_predict(e->online, e->transitions[i].observation, &q[2*i]) != VMAR_OK)
            return VMAR_ML_ERR_STATE;
        if (!e->transitions[i].terminated &&
            vmar_mlp_predict(e->target, e->transitions[i].next_observation,
                             &next_q[2*i]) != VMAR_OK)
            return VMAR_ML_ERR_STATE;
    }
    if (vmar_mlp_rl_bellman_targets(e->transitions, RL_SAMPLES, next_q, 2,
                                    NULL, 0.9, td) != VMAR_MLP_RL_OK ||
        vmar_mlp_rl_full_targets(e->transitions, RL_SAMPLES, q, 2, td,
                                 full) != VMAR_MLP_RL_OK)
        return VMAR_ML_ERR_STATE;
    if (vmar_mlp_loss_gradient(e->online, rl_x, full, RL_SAMPLES,
                               loss, gradient) != VMAR_OK)
        return VMAR_ML_ERR_STATE;
    double squared = 0.0;
    for (size_t i = 0; i < RL_SAMPLES; ++i) {
        const double residual = q[2*i + e->transitions[i].action] - td[i];
        squared += residual * residual;
    }
    *td_rmse = sqrt(squared / RL_SAMPLES);
    return isfinite(*loss) && isfinite(*td_rmse) ? VMAR_ML_OK : VMAR_ML_ERR_NUMERIC;
}
static vmar_ml_status engine_observe(void *opaque, double *theta, size_t n,
                                     double *loss, double *grad_norm) {
    engine_context *e = opaque;
    if (!e || n != num_params(e->kind) ||
        n != vmar_mlp_parameter_count(e->online)) return VMAR_ML_ERR_DIMENSION;
    const double *live = vmar_mlp_parameters(e->online);
    if (!live) return VMAR_ML_ERR_STATE;
    double gradient[MAX_PARAMS] = {0};
    if (e->kind == SUPERVISED) {
        if (vmar_mlp_loss_gradient(e->online, sup_x, e->supervised_y, 3,
                                   loss, gradient) != VMAR_OK)
            return VMAR_ML_ERR_STATE;
        e->td_rmse = NAN; /* absence is explicit, never treated as zero */
    } else {
        vmar_ml_status s = measure_rl(e, loss, gradient, &e->td_rmse);
        if (s != VMAR_ML_OK) return s;
    }
    *grad_norm = 0.0;
    for (size_t i = 0; i < n; ++i) {
        theta[i] = live[i];
        *grad_norm = hypot(*grad_norm, gradient[i]);
    }
    return isfinite(*grad_norm) && isfinite(*loss) ? VMAR_ML_OK : VMAR_ML_ERR_NUMERIC;
}
/* Independent read-only nominal objective at offset 0 for every update.
 * Unlike observed training loss, its meaning does not change at k=13. */
static double nominal_probe(engine_context *e) {
    double theta[MAX_PARAMS]={0},loss=0,grad=0;
    const double saved=e->forcing;
    const double saved_td=e->td_rmse;
    set_forcing(e,0.0);
    vmar_ml_status s=engine_observe(e,theta,num_params(e->kind),&loss,&grad);
    set_forcing(e,saved);
    e->td_rmse=saved_td;
    demand(s==VMAR_ML_OK,"read-only common nominal probe");
    return loss;
}
static vmar_ml_status engine_apply(void *opaque, double eta,
                                   vmar_ml_mc_engine_reply *reply) {
    engine_context *e = opaque;
    if (e->kind == SUPERVISED) {
        vmar_mlp_dynamics dyn = {.mode=VMAR_MLP_M0, .eta=eta,
                                 .tau=1.0, .coupling=0.0};
        vmar_mlp_observation info = {0};
        if (vmar_mlp_dynamic_step(e->online, sup_x, e->supervised_y, 3,
                VMAR_EULER, &dyn, 1.0, e->memory, 2,
                &e->time, &e->steps, &info) != VMAR_OK)
            return VMAR_ML_ERR_STATE;
        reply->accepted = info.accepted;
        reply->eta_applied = info.accepted ? dyn.eta : 0.0;
        reply->effective_step = info.accepted ? info.effective_step : 0.0;
        reply->field_evaluations = info.field_evaluations;
        reply->rejected_attempts = info.rejected;
    } else {
        /* Successful RL C23 batch update is the acceptance receipt; the
         * facade exposes no field evaluation count, so 0 means UNKNOWN. */
        if (vmar_mlp_rl_train_batch(e->online, e->target, e->transitions, RL_SAMPLES,
                NULL, 0.9, VMAR_EULER, e->time, 1.0, eta) != VMAR_MLP_RL_OK)
            return VMAR_ML_ERR_STATE;
        e->time += 1.0;
        ++e->steps;
        reply->accepted = 1;
        reply->eta_applied = eta;
        reply->effective_step = 1.0;
        reply->field_evaluations = 0;
        reply->rejected_attempts = 0;
    }
    return VMAR_ML_OK;
}
static void make_engine(engine_context *e, context_kind kind,
                        const bank_case *b) {
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    const size_t widths[2] = {1, kind == SUPERVISED ? 1u : 2u};
    const vmar_activation acts[1] = {VMAR_ACT_IDENTITY};
    e->online = vmar_mlp_create(widths, 2, acts, b->seed);
    demand(e->online && vmar_mlp_parameter_count(e->online)==num_params(kind),
           "native online network create");
    memcpy(vmar_mlp_parameters(e->online), kind == SUPERVISED ? b->supervised : b->rl,
           num_params(kind)*sizeof(double));
    if (kind == RL_FITTED_Q) {
        e->target = vmar_mlp_create(widths, 2, acts, b->seed);
        demand(e->target && vmar_mlp_parameter_count(e->target)==num_params(kind),
               "native frozen RL target create");
        memcpy(vmar_mlp_parameters(e->target), b->rl, num_params(kind)*sizeof(double));
    }
    set_forcing(e,0.0);
}
static void free_engine(engine_context *e) {
    vmar_mlp_free(e->target);
    vmar_mlp_free(e->online);
}

static void print_optional(FILE *f, double v, int available) {
    if (available) fprintf(f, "%.17g", v);
}
static void put_state(FILE *f, const protocol_case *p, context_kind kind,
                      uint64_t seed, const char *arm,
                      size_t k, double loss, double grad, double initial_loss,
                      double initial_grad, double eta, int has_eta,
                      const double theta[MAX_PARAMS], double td, double time,
                      double phase, double nominal) {
    fprintf(f, "%s,%s,%" PRIu64 ",%s,%zu,%.17g,%.17g,%.17g,%.17g,",
            p->id,engine_id(kind),seed,arm,k,loss,grad,loss/initial_loss,
            initial_grad > 0 ? grad/initial_grad : 0.0);
    print_optional(f,eta,has_eta);
    for (size_t j = 0; j < MAX_PARAMS; ++j) {
        fputc(',',f);
        print_optional(f,theta[j],j<num_params(kind));
    }
    fputc(',',f);
    print_optional(f,td,kind==RL_FITTED_Q);
    fprintf(f,",%.17g,%.17g,%.17g\n",time,phase,nominal);
}

static run_info execute_arm(const protocol_case *p, context_kind kind,
                            const bank_case *b, int adaptive,
                             FILE *states, FILE *receipts, FILE *metrics) {
    engine_context e;
    make_engine(&e,kind,b);
    vmar_ml_mc_engine_adapter adapter = {
        .struct_size=sizeof(adapter), .engine_context=&e,
        .parameter_count=num_params(kind), .observe=engine_observe,
        .apply=engine_apply
    };
    vmar_ml_mc_policy_config policy = {.struct_size=sizeof(policy)};
    demand(vmar_ml_mc_policy_legacy(VMAR_ML_MC_REACTIVE,
        VMAR_ML_MC_RECURSIVE,&policy)==VMAR_ML_OK,"policy source F2");
    run_info run = {0};
    const char *arm = adaptive ? "reactiva_recursiva" : "fija_003";
    int chars = snprintf(run.id,sizeof(run.id),"f5-%s-%s-%s-%" PRIu64,
                         p->id,engine_id(kind),arm,b->seed);
    demand(chars>0 && (size_t)chars<sizeof(run.id),"run id");
    vmar_ml_trace_config tc = {
        .struct_size=sizeof(tc), .api_version=VMAR_ML_API_VERSION,
        .parameter_count=num_params(kind), .state_capacity=UPDATES+1,
        .attempt_capacity=UPDATES, .theta_capture=VMAR_ML_THETA_FULL,
        .run_id=run.id, .variable_id=kind==SUPERVISED ? "w_b" : "q_w_b",
        .dataset_id=dataset_id(kind), .source_engine=engine_id(kind),
        .source_revision="mc_f5_frozen_v1",.loss_definition=loss_id(kind)
    };
    demand(vmar_ml_trace_create(&tc,&run.trace)==VMAR_ML_OK,"M01 trace create");
    double theta[MAX_PARAMS]={0}, loss=0, grad=0;
    set_forcing(&e,phase_at(p,1));
    demand(engine_observe(&e,theta,num_params(kind),&loss,&grad)==VMAR_ML_OK,
           "initial real engine observation");
    run.loss_initial=loss; run.grad_initial=grad;
    run.nominal_initial=nominal_probe(&e);
    demand(loss>0 && grad>0,"nonzero initial reference metric");
    vmar_ml_state_input state = {
        .struct_size=sizeof(state), .k=0,
        .present=VMAR_ML_HAS_LOSS|VMAR_ML_HAS_GRAD_NORM|
                 VMAR_ML_HAS_THETA|VMAR_ML_HAS_LEARNING_TIME,
        .loss=loss,.gradient_norm=grad,.theta=theta,
        .theta_length=num_params(kind),.learning_time=0
    };
    demand(vmar_ml_trace_append_state(run.trace,&state)==VMAR_ML_OK,"initial M01 state");
    put_state(states,p,kind,b->seed,arm,0,loss,grad,run.loss_initial,
              run.grad_initial,0,0,theta,e.td_rmse,e.time,
              e.forcing,run.nominal_initial);
    double prior_loss=0, prior_velocity=0, prior_eta=policy.eta_base;
    int prior_available=0;
    for(size_t k=1;k<=UPDATES;++k) {
        /* A context change occurs BETWEEN two confirmed updates. Observe
         * its effect BEFORE deciding or applying the next update. */
        const double previous_post=loss;
        set_forcing(&e,phase_at(p,k));
        demand(engine_observe(&e,theta,num_params(kind),&loss,&grad)==VMAR_ML_OK,
               "pre-decision observation at declared context phase");
        const double external_jump=loss-previous_post;
        vmar_ml_mc_observation obs={.struct_size=sizeof(obs),.loss=loss,
            .previous_loss=prior_loss,.gradient_norm=grad,
            .parameter_velocity=prior_velocity,.has_previous_loss=prior_available};
        vmar_ml_mc_classification cls={.struct_size=sizeof(cls)};
        demand(vmar_ml_mc_classify_online(&policy,&obs,&cls)==VMAR_ML_OK,
               "F2 online event");
        vmar_ml_mc_decision decision={.struct_size=sizeof(decision)};
        if(adaptive) {
            demand(vmar_ml_mc_decide(&policy,cls.event,prior_eta,&decision)==VMAR_ML_OK,
                   "F2 adaptive decision");
        } else {
            decision.event=cls.event;
            decision.event_id=vmar_ml_mc_event_id(cls.event);
            decision.action_id="mantener_eta_fija";
            decision.eta_reference=policy.eta_base;
            decision.factor=1.0;
            decision.eta_proposed=policy.eta_base;
        }
        double before[MAX_PARAMS]={0},after[MAX_PARAMS]={0};
        const double td_before=e.td_rmse;
        vmar_ml_mc_application_receipt applied={.struct_size=sizeof(applied)};
        demand(vmar_ml_mc_execute(&adapter,&decision,k,before,after,
            MAX_PARAMS,&applied)==VMAR_ML_OK,"real engine application");
        demand(applied.accepted && applied.eta_applied_available && e.steps==k,
               "accepted actual step with effective eta");
        fprintf(receipts,"%s,%s,%" PRIu64 ",%s,%zu,%s,%s,%s,%.17g,%.17g,%d,"
                "%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%zu,",
                p->id,engine_id(kind),b->seed,arm,k,decision.event_id,
                vmar_ml_mc_regime_id(cls.regime),applied.action_id,
                applied.eta_proposed,applied.eta_applied,applied.accepted,
                applied.loss_before,applied.loss_after,
                applied.gradient_norm_before,applied.gradient_norm_after,
                applied.theta_displacement,applied.theta_norm_before,
                applied.theta_norm_after,applied.effective_step,
                applied.field_evaluations);
        print_optional(receipts,td_before,kind==RL_FITTED_Q);
        fputc(',',receipts);
        print_optional(receipts,e.td_rmse,kind==RL_FITTED_Q);
        fprintf(receipts,",%d,%.17g,%.17g,%.17g\n",
                kind==SUPERVISED,e.forcing,external_jump,
                applied.loss_after-applied.loss_before);
        vmar_ml_attempt_summary attempt={.struct_size=sizeof(attempt),
            .proposal_id=k,.base_k=k-1,.attempts=1,.rejected=0,
            .accepted=1,.field_evaluations=applied.field_evaluations,
            .requested_step=1.0,.effective_step=applied.effective_step};
        demand(vmar_ml_trace_append_attempt(run.trace,&attempt)==VMAR_ML_OK,
               "M01 actual accepted attempt");
        vmar_ml_state_input next={.struct_size=sizeof(next),.k=k,
            .present=VMAR_ML_HAS_LOSS|VMAR_ML_HAS_GRAD_NORM|
                     VMAR_ML_HAS_THETA|VMAR_ML_HAS_ETA|
                     VMAR_ML_HAS_LEARNING_TIME|VMAR_ML_HAS_INTEGRATOR_STEP,
            .loss=applied.loss_after,.gradient_norm=applied.gradient_norm_after,
            .eta=applied.eta_applied,.theta=after,.theta_length=num_params(kind),
            .learning_time=e.time,.integrator_step=applied.effective_step};
        demand(vmar_ml_trace_append_state(run.trace,&next)==VMAR_ML_OK,
               "M01 accepted post-engine state");
        put_state(states,p,kind,b->seed,arm,k,applied.loss_after,
                  applied.gradient_norm_after,run.loss_initial,run.grad_initial,
                  applied.eta_applied,1,after,e.td_rmse,e.time,
                  e.forcing,nominal_probe(&e));
        prior_loss=loss;
        prior_velocity=applied.theta_displacement;
        prior_available=1;
        prior_eta=applied.eta_applied;
        loss=applied.loss_after;grad=applied.gradient_norm_after;
        ++run.accepted;
        run.eta_final=prior_eta;
        if(cls.event==VMAR_ML_MC_HIGH_GRADIENT)++run.high_gradient;
        if(cls.event==VMAR_ML_MC_REGRESSION)++run.regressions;
        if(adaptive && applied.eta_applied <= policy.eta_min+1e-14)++run.eta_at_min;
    }
    run.loss_final=loss;
    run.nominal_final=nominal_probe(&e);
    demand(vmar_ml_trace_seal(run.trace)==VMAR_ML_OK,"sealed M01 trace");
    vmar_ml_regime_config m03_reg_cfg={.struct_size=sizeof(m03_reg_cfg)};
    vmar_ml_frontier_config m03_fr_cfg={.struct_size=sizeof(m03_fr_cfg)};
    demand(vmar_ml_regime_config_legacy(&m03_reg_cfg)==VMAR_ML_OK &&
           vmar_ml_frontier_config_legacy(&m03_fr_cfg)==VMAR_ML_OK,
           "historically validated M03 profiles");
    for(size_t k=1;k<=UPDATES;++k){
        vmar_ml_metrics m={.struct_size=sizeof(m)};
        demand(vmar_ml_metrics_compute(run.trace,k,0.1,&m)==VMAR_ML_OK,
               "post-seal pure M02 computation");
        demand((m.available&(VMAR_ML_METRIC_ENERGY_PROXY|
               VMAR_ML_METRIC_THETA_DISPLACEMENT))==
               (VMAR_ML_METRIC_ENERGY_PROXY|VMAR_ML_METRIC_THETA_DISPLACEMENT),
               "M02 observed energy and theta");
        vmar_ml_regime_report reg={.struct_size=sizeof(reg)};
        vmar_ml_frontier_report frontier={.struct_size=sizeof(frontier)};
        demand(vmar_ml_regimes_classify(run.trace,k,&m03_reg_cfg,&reg)==VMAR_ML_OK &&
               vmar_ml_frontiers_detect(run.trace,k,&m03_reg_cfg,
                                        &m03_fr_cfg,&frontier)==VMAR_ML_OK &&
               frontier.energy_threshold_available,
               "pure retrospective M03 after trace sealing");
        fprintf(metrics,"%s,%s,%" PRIu64 ",%s,%zu,%.17g,%.17g,%.17g,%s,%s,%zu,%.17g\n",
                p->id,engine_id(kind),b->seed,arm,k,m.delta_loss,
                m.theta_displacement,m.energy_proxy,reg.rule_id,
                frontier.rule_id,reg.oscillation_sign_changes,
                frontier.effective_energy_threshold);
    }
    free_engine(&e);
    return run;
}
static size_t load_cases(const char *path, bank_case *out) {
    FILE *f=fopen(path,"r");
    demand(f!=NULL,"bank file");
    char line[300];
    demand(fgets(line,sizeof(line),f)!=NULL && strcmp(line,
        "seed,supervised_w,supervised_b,rl_w0,rl_w1,rl_b0,rl_b1\n")==0,
        "bank header");
    size_t n=0;
    while(fgets(line,sizeof(line),f)){
        unsigned long long seed=0;
        double w=0,b=0,q0=0,q1=0,b0=0,b1=0;
        char extra='\0';
        int parsed=sscanf(line,"%llu,%lf,%lf,%lf,%lf,%lf,%lf %c",
                          &seed,&w,&b,&q0,&q1,&b0,&b1,&extra);
        demand(n<PAIRS && parsed==7 && isfinite(w) && isfinite(b) &&
               isfinite(q0) && isfinite(q1) && isfinite(b0) && isfinite(b1),
               "malformed bank condition");
        out[n]=(bank_case){.seed=(uint64_t)seed,
            .supervised={w,b},.rl={q0,q1,b0,b1}};
        ++n;
    }
    fclose(f);
    demand(n==PAIRS,"three frozen paired initial conditions");
    return n;
}
static size_t load_protocols(const char *path, protocol_case *out) {
    FILE *f=fopen(path,"r");
    demand(f!=NULL,"protocol bank file");
    char line[300];
    demand(fgets(line,sizeof(line),f)!=NULL && strcmp(line,
        "protocol,description,period,amplitude,change_at\n")==0,
        "protocol bank header");
    size_t n=0;
    while(fgets(line,sizeof(line),f)) {
        char id[32]={0},description[64]={0},extra='\0';
        int period=0;
        double amplitude=0;
        size_t change_at=0;
        int parsed=sscanf(line,"%31[^,],%63[^,],%d,%lf,%zu %c",
                   id,description,&period,&amplitude,&change_at,&extra);
        demand(n<PROTOCOLS && parsed==5 && isfinite(amplitude),
               "malformed protocol record");
        if(n==0) demand(strcmp(id,"regular")==0 && period==0 &&
                        amplitude==0.0 && change_at==0,
                        "frozen regular protocol");
        if(n==1) demand(strcmp(id,"periodic")==0 && period==3 &&
                        amplitude==0.35 && change_at==0,
                        "frozen periodic protocol");
        if(n==2) demand(strcmp(id,"switch")==0 && period==0 &&
                        amplitude==0.70 && change_at==13,
                        "frozen one-time switch protocol");
        out[n]=(protocol_case){.period=period,.amplitude=amplitude,
                               .change_at=change_at};
        memcpy(out[n].id,id,strlen(id)+1);
        ++n;
    }
    fclose(f);
    demand(n==PROTOCOLS,"three declared dynamic protocols required");
    return n;
}
static FILE *output(const char *directory,const char *filename) {
    char path[1024];
    int n=snprintf(path,sizeof(path),"%s/%s",directory,filename);
    demand(n>0 && (size_t)n<sizeof(path),"output path");
    FILE *f=fopen(path,"w");
    demand(f!=NULL,"output file path");
    return f;
}
int main(int argc,char **argv){
    demand(argc==4,"usage: mc_f5_runner seeds.csv protocols.csv output_directory");
    bank_case bank[PAIRS];
    protocol_case protocols[PROTOCOLS];
    (void)load_cases(argv[1],bank);
    (void)load_protocols(argv[2],protocols);
    FILE *states=output(argv[3],"mc_f5_states_c.csv");
    FILE *receipts=output(argv[3],"mc_f5_receipts_c.csv");
    FILE *metrics=output(argv[3],"mc_f5_metrics_c.csv");
    FILE *evaluation=output(argv[3],"mc_f5_evaluation_c.csv");
    fputs("protocol,engine,seed,arm,k,loss,grad_norm,loss_ratio,grad_ratio,eta_applied,theta0,theta1,theta2,theta3,td_rmse,learning_time,phase_offset,nominal_probe\n",states);
    fputs("protocol,engine,seed,arm,k,event,regime,action,eta_proposed,eta_applied,accepted,loss_before,loss_after,grad_before,grad_after,theta_displacement,theta_norm_before,theta_norm_after,effective_step,field_evaluations,td_rmse_before,td_rmse_after,field_evaluations_known,phase_offset,external_loss_jump,update_loss_delta\n",receipts);
    fputs("protocol,engine,seed,arm,k,delta_loss,theta_displacement,energy_proxy,m03_regime,m03_frontier,m03_sign_changes,m03_energy_quantile90\n",metrics);
    fputs("protocol,engine,seed,comparable,baseline_final,adaptive_final,difference,relative,baseline_loss_ratio,adaptive_loss_ratio,baseline_high_gradient,adaptive_high_gradient,adaptive_eta_at_min,baseline_regressions,adaptive_regressions,baseline_eta_last,adaptive_eta_last,baseline_nominal_initial,adaptive_nominal_initial,baseline_nominal_final,adaptive_nominal_final,nominal_difference,equivalence_tested\n",evaluation);
    for(size_t p=0;p<PROTOCOLS;++p)for(int kind=SUPERVISED;kind<=RL_FITTED_Q;++kind) {
        for(size_t i=0;i<PAIRS;++i){
            const context_kind engine=(context_kind)kind;
            run_info base=execute_arm(&protocols[p],engine,&bank[i],0,states,receipts,metrics);
            run_info adapt=execute_arm(&protocols[p],engine,&bank[i],1,states,receipts,metrics);
            vmar_ml_eval_case case_base={
                .struct_size=sizeof(case_base),.trace=base.trace,
                .architecture_id=engine==SUPERVISED ? "mlp_1_1" : "mlp_1_2",
                .cohort_id=dataset_id(engine),.split_id="train",
                .dynamics_mode=engine==SUPERVISED ? "m0" : "bellman_frozen",
                .integrator_id="euler",.policy_id="fixed",
                .metric_source_id=loss_id(engine),.seed=bank[i].seed,
                .attempt_budget=UPDATES
            };
            vmar_ml_eval_case case_adapt=case_base;
            case_adapt.trace=adapt.trace;
            case_adapt.policy_id="reactiva-recursiva";
            vmar_ml_eval_report r={.struct_size=sizeof(r)};
            demand(vmar_ml_evaluate_offline(&case_base,&case_adapt,&r)==VMAR_ML_OK &&
                   r.comparability==VMAR_ML_EVAL_COMPARABLE &&
                   r.equivalence==VMAR_ML_EVAL_EQUIVALENCE_NOT_TESTED,
                   "within-engine only M05 gate");
            fprintf(evaluation,"%s,%s,%" PRIu64 ",1,%.17g,%.17g,%.17g,%.17g,"
                    "%.17g,%.17g,%zu,%zu,%zu,%zu,%zu,%.17g,%.17g,"
                    "%.17g,%.17g,%.17g,%.17g,%.17g,0\n",
                    protocols[p].id,engine_id(engine),bank[i].seed,r.baseline_final_loss,
                    r.candidate_final_loss,r.descriptive_difference,
                    r.relative_difference,base.loss_final/base.loss_initial,
                    adapt.loss_final/adapt.loss_initial,base.high_gradient,
                    adapt.high_gradient,adapt.eta_at_min,base.regressions,
                    adapt.regressions,base.eta_final,adapt.eta_final,
                    base.nominal_initial,adapt.nominal_initial,
                    base.nominal_final,adapt.nominal_final,
                    base.nominal_final-adapt.nominal_final);
            printf("protocol=%s engine=%s seed=%" PRIu64
                   " fixed=%.8g adaptive=%.8g nominal_diff=%.8g\n",
                   protocols[p].id,engine_id(engine),bank[i].seed,
                   base.loss_final,adapt.loss_final,
                   base.nominal_final-adapt.nominal_final);
            vmar_ml_trace_free(base.trace);
            vmar_ml_trace_free(adapt.trace);
        }
    }
    fclose(states);fclose(receipts);fclose(metrics);fclose(evaluation);
    puts("ML-MC-F5 C23 dynamic-context integration PASS: "
         "engines=2 protocols=3 paired=18 states=900 receipts=864 metrics=864");
    return 0;
}
