/* ML-MC-F3: native vMAR.MLP M0 (Euler) intervention with ML-MC policies.
 * Three frozen, paired initial conditions, 24 accepted updates per arm.
 * Actual pre/post theta, M01 trace and M05 strict offline comparison.
 */
#include "vmar_mlp/dynamics.h"
#include "vmar_ml/meta_execution.h"
#include "vmar_ml/trace.h"
#include "vmar_ml/evaluation.h"

#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N_PAIRS = 3, N_UPDATES = 24, N_SAMPLES = 3 };
static const double xs[N_SAMPLES] = {-1.0, 0.0, 1.0};
static const double ys[N_SAMPLES] = {-0.6, 0.2, 1.0};

typedef struct experiment_case {
    uint64_t seed;
    double initial_w, initial_b;
} experiment_case;
typedef struct engine_context {
    vmar_mlp_model *model;
    double memory[2];
    double time;
    size_t engine_steps;
} engine_context;
typedef struct arm_run {
    vmar_ml_trace *trace;
    char run_id[80];
    double final_loss;
    size_t accepted;
} arm_run;

static void require(int ok, const char *message) {
    if (!ok) { fprintf(stderr, "ML-MC-F3 ERROR: %s\n", message); exit(2); }
}
static vmar_ml_status observe_mlp(void *ctx, double *theta, size_t count,
                                  double *loss, double *grad_norm) {
    engine_context *e = ctx;
    if (count != 2 || vmar_mlp_parameter_count(e->model) != 2)
        return VMAR_ML_ERR_DIMENSION;
    const double *actual = vmar_mlp_parameters(e->model);
    if (!actual) return VMAR_ML_ERR_STATE;
    double gradient[2];
    vmar_status s = vmar_mlp_loss_gradient(e->model, xs, ys, N_SAMPLES,
                                          loss, gradient);
    if (s != VMAR_OK) return VMAR_ML_ERR_STATE;
    theta[0] = actual[0]; theta[1] = actual[1];
    *grad_norm = hypot(gradient[0], gradient[1]);
    return isfinite(*grad_norm) ? VMAR_ML_OK : VMAR_ML_ERR_NUMERIC;
}
static vmar_ml_status apply_mlp(void *ctx, double eta_proposed,
                                vmar_ml_mc_engine_reply *out) {
    engine_context *e = ctx;
    vmar_mlp_dynamics dynamics = {
        .mode = VMAR_MLP_M0, .eta = eta_proposed,
        .tau = 1.0, .coupling = 0.0
    };
    vmar_mlp_observation result = {0};
    vmar_status s = vmar_mlp_dynamic_step(e->model, xs, ys, N_SAMPLES,
        VMAR_EULER, &dynamics, 1.0, e->memory, 2,
        &e->time, &e->engine_steps, &result);
    if (s != VMAR_OK) return VMAR_ML_ERR_STATE;
    out->accepted = result.accepted;
    out->eta_applied = result.accepted ? dynamics.eta : 0.0;
    out->effective_step = result.accepted ? result.effective_step : 0.0;
    out->field_evaluations = result.field_evaluations;
    out->rejected_attempts = result.rejected;
    return VMAR_ML_OK;
}
static void write_state(FILE *file, uint64_t seed, const char *arm, size_t k,
                        double loss, double grad_norm,
                        const double *theta, double eta, int eta_available,
                        double learning_time) {
    fprintf(file, "%" PRIu64 ",%s,%zu,%.17g,%.17g,%.17g,%.17g,",
            seed, arm, k, loss, grad_norm, theta[0], theta[1]);
    if (eta_available) fprintf(file, "%.17g", eta);
    fprintf(file, ",%.17g\n", learning_time);
}
static arm_run run_arm(const experiment_case *spec, int adaptive,
                       FILE *states, FILE *receipts) {
    const size_t widths[] = {1, 1};
    const vmar_activation acts[] = {VMAR_ACT_IDENTITY};
    engine_context e = {0};
    e.model = vmar_mlp_create(widths, 2, acts, spec->seed);
    require(e.model && vmar_mlp_parameter_count(e.model) == 2, "MLP creation");
    double *real_theta = vmar_mlp_parameters(e.model);
    real_theta[0] = spec->initial_w;
    real_theta[1] = spec->initial_b;
    vmar_ml_mc_engine_adapter adapter = {
        .struct_size = sizeof(adapter), .engine_context = &e,
        .parameter_count = 2, .observe = observe_mlp, .apply = apply_mlp
    };
    vmar_ml_mc_policy_config policy = {.struct_size = sizeof(policy)};
    require(vmar_ml_mc_policy_legacy(VMAR_ML_MC_REACTIVE, VMAR_ML_MC_RECURSIVE,
                                    &policy) == VMAR_ML_OK, "MC policy config");
    arm_run run = {0};
    const char *arm = adaptive ? "adapt_reactiva_recursiva" : "fija_003";
    int length = snprintf(run.run_id, sizeof(run.run_id), "mc-f3-%s-%" PRIu64,
                          arm, spec->seed);
    require(length > 0 && (size_t)length < sizeof(run.run_id), "run id");
    vmar_ml_trace_config tc = {
        .struct_size = sizeof(tc), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 2, .state_capacity = N_UPDATES + 1,
        .attempt_capacity = N_UPDATES, .theta_capture = VMAR_ML_THETA_FULL,
        .run_id = run.run_id, .variable_id = "linear_w_b",
        .dataset_id = "mc_f3_linear_v1", .source_engine = "vmar-mlp-c23",
        .source_revision = "mc_f3_m0_euler_v1", .loss_definition = "mse"
    };
    require(vmar_ml_trace_create(&tc, &run.trace) == VMAR_ML_OK, "M01 create");
    double theta[2], loss, grad;
    require(observe_mlp(&e, theta, 2, &loss, &grad) == VMAR_ML_OK,
            "native initial measurement");
    vmar_ml_state_input initial = {
        .struct_size = sizeof(initial), .k = 0,
        .present = VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                   VMAR_ML_HAS_THETA | VMAR_ML_HAS_LEARNING_TIME,
        .loss = loss, .gradient_norm = grad, .theta = theta,
        .theta_length = 2, .learning_time = 0.0
    };
    require(vmar_ml_trace_append_state(run.trace, &initial) == VMAR_ML_OK,
            "M01 initial state");
    write_state(states, spec->seed, arm, 0, loss, grad, theta, 0.0, 0, 0.0);
    double previous_loss = 0.0, previous_velocity = 0.0;
    int previous_available = 0;
    double eta_previous = policy.eta_base;
    for (size_t k = 1; k <= N_UPDATES; ++k) {
        vmar_ml_mc_observation current = {
            .struct_size = sizeof(current),
            .loss = loss, .previous_loss = previous_loss,
            .gradient_norm = grad, .parameter_velocity = previous_velocity,
            .has_previous_loss = previous_available
        };
        vmar_ml_mc_classification cls = {.struct_size = sizeof(cls)};
        require(vmar_ml_mc_classify_online(&policy, &current, &cls) == VMAR_ML_OK,
                "online classification");
        vmar_ml_mc_decision proposed = {.struct_size = sizeof(proposed)};
        if (adaptive) {
            require(vmar_ml_mc_decide(&policy, cls.event, eta_previous, &proposed)
                    == VMAR_ML_OK, "proposed adaptive decision");
        } else {
            proposed.event = cls.event;
            proposed.event_id = vmar_ml_mc_event_id(cls.event);
            proposed.action_id = "mantener_eta_fija";
            proposed.eta_reference = policy.eta_base;
            proposed.factor = 1.0;
            proposed.eta_proposed = policy.eta_base;
        }
        double before[2], after[2];
        vmar_ml_mc_application_receipt applied = {.struct_size = sizeof(applied)};
        require(vmar_ml_mc_execute(&adapter, &proposed, k,
                                   before, after, 2, &applied) == VMAR_ML_OK,
                "vMAR.MLP native engine step and receipt");
        require(applied.accepted && applied.eta_applied_available
                && e.engine_steps == k, "M0 accepted real step");
        require(fabs(applied.loss_before - loss) <= 1e-13,
                "pre-step loss differs from observation");
        fprintf(receipts,
          "%" PRIu64 ",%s,%zu,%s,%s,%.17g,%.17g,%d,"
          "%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%zu\n",
          spec->seed, arm, k, proposed.event_id, applied.action_id,
          applied.eta_proposed, applied.eta_applied, applied.accepted,
          applied.loss_before, applied.loss_after,
          applied.gradient_norm_before, applied.gradient_norm_after,
          before[0], before[1], after[0], after[1],
          applied.theta_displacement, applied.effective_step,
          applied.field_evaluations);
        vmar_ml_attempt_summary attempt = {
            .struct_size = sizeof(attempt), .proposal_id = k,
            .base_k = k-1, .attempts = 1, .rejected = 0,
            .accepted = 1, .field_evaluations = applied.field_evaluations,
            .requested_step = 1.0, .effective_step = applied.effective_step
        };
        require(vmar_ml_trace_append_attempt(run.trace, &attempt) == VMAR_ML_OK,
                "M01 append confirmed attempt");
        vmar_ml_state_input state = {
            .struct_size = sizeof(state), .k = k,
            .present = VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                       VMAR_ML_HAS_ETA | VMAR_ML_HAS_THETA |
                       VMAR_ML_HAS_LEARNING_TIME | VMAR_ML_HAS_INTEGRATOR_STEP,
            .loss = applied.loss_after, .gradient_norm = applied.gradient_norm_after,
            .theta = after, .theta_length = 2, .eta = applied.eta_applied,
            .integrator_step = applied.effective_step, .learning_time = e.time
        };
        require(vmar_ml_trace_append_state(run.trace, &state) == VMAR_ML_OK,
                "M01 confirmed post-step state");
        write_state(states, spec->seed, arm, k, applied.loss_after,
                    applied.gradient_norm_after, after, applied.eta_applied, 1, e.time);
        previous_loss = loss; previous_available = 1;
        previous_velocity = applied.theta_displacement;
        eta_previous = applied.eta_applied;
        loss = applied.loss_after; grad = applied.gradient_norm_after;
        ++run.accepted;
    }
    run.final_loss = loss;
    require(vmar_ml_trace_seal(run.trace) == VMAR_ML_OK &&
            vmar_ml_trace_state_count(run.trace) == N_UPDATES+1 &&
            vmar_ml_trace_attempt_count(run.trace) == N_UPDATES,
            "M01 trace closure");
    vmar_mlp_free(e.model);
    return run;
}
static size_t read_bank(const char *path, experiment_case *cases, size_t capacity) {
    FILE *fp = fopen(path, "r");
    require(fp != NULL, "input bank not found");
    char line[256];
    require(fgets(line, sizeof(line), fp) != NULL &&
            strcmp(line, "seed,initial_w,initial_b\n") == 0, "bank header");
    size_t n = 0;
    while (fgets(line, sizeof(line), fp)) {
        unsigned long long seed; double w,b; char extra;
        require(n < capacity && sscanf(line, "%llu,%lf,%lf %c", &seed,&w,&b,&extra)
                == 3 && isfinite(w) && isfinite(b), "invalid bank row");
        cases[n].seed = (uint64_t)seed;
        cases[n].initial_w = w; cases[n].initial_b = b;
        ++n;
    }
    fclose(fp);
    require(n == N_PAIRS, "bank must contain exactly 3 pairs");
    return n;
}
static FILE *output(const char *dir, const char *name) {
    char path[1024];
    int n = snprintf(path, sizeof(path), "%s/%s", dir, name);
    require(n > 0 && (size_t)n < sizeof(path), "output path too long");
    FILE *f = fopen(path, "w");
    require(f != NULL, "output directory must exist");
    return f;
}
int main(int argc, char **argv) {
    require(argc == 3, "usage: mc_f3_runner cases.csv output_directory");
    experiment_case cases[N_PAIRS];
    (void)read_bank(argv[1], cases, N_PAIRS);
    FILE *states = output(argv[2], "mc_f3_states_c.csv");
    FILE *receipts = output(argv[2], "mc_f3_receipts_c.csv");
    FILE *eval = output(argv[2], "mc_f3_evaluation_c.csv");
    fputs("seed,arm,k,loss,grad_norm,theta_w,theta_b,eta_applied,learning_time\n", states);
    fputs("seed,arm,k,event,action,eta_proposed,eta_applied,accepted,loss_before,loss_after,grad_before,grad_after,theta_w_before,theta_b_before,theta_w_after,theta_b_after,theta_displacement,effective_step,field_evaluations\n", receipts);
    fputs("seed,comparable,baseline_final,adaptive_final,difference,relative,equivalence_tested,baseline_updates,adaptive_updates\n", eval);
    for (size_t i = 0; i < N_PAIRS; ++i) {
        arm_run baseline = run_arm(&cases[i], 0, states, receipts);
        arm_run adaptive = run_arm(&cases[i], 1, states, receipts);
        vmar_ml_eval_case base_case = {
            .struct_size = sizeof(base_case), .trace = baseline.trace,
            .architecture_id = "mlp_1_1_identity", .cohort_id = "mc_f3_linear_v1",
            .split_id = "train", .dynamics_mode = "m0", .integrator_id = "euler",
            .policy_id = "fixed", .metric_source_id = "native-mlp-mse",
            .seed = cases[i].seed, .attempt_budget = N_UPDATES
        };
        vmar_ml_eval_case alt_case = base_case;
        alt_case.trace = adaptive.trace;
        alt_case.policy_id = "reactiva-recursiva";
        vmar_ml_eval_report rep = {.struct_size = sizeof(rep)};
        require(vmar_ml_evaluate_offline(&base_case, &alt_case, &rep) == VMAR_ML_OK,
                "M05 strict paired evaluation");
        require(rep.comparability == VMAR_ML_EVAL_COMPARABLE &&
                rep.equivalence == VMAR_ML_EVAL_EQUIVALENCE_NOT_TESTED &&
                rep.mismatch_reasons == 0,
                "M05 comparable matched pair");
        fprintf(eval, "%" PRIu64 ",%d,%.17g,%.17g,%.17g,%.17g,%d,%zu,%zu\n",
                cases[i].seed, rep.comparability == VMAR_ML_EVAL_COMPARABLE,
                rep.baseline_final_loss, rep.candidate_final_loss,
                rep.descriptive_difference, rep.relative_difference,
                rep.equivalence != VMAR_ML_EVAL_EQUIVALENCE_NOT_TESTED,
                baseline.accepted, adaptive.accepted);
        printf("seed=%" PRIu64 " baseline_loss=%.9g adaptive_loss=%.9g diff=%.9g M05=comparable\n",
               cases[i].seed, baseline.final_loss, adaptive.final_loss,
               rep.descriptive_difference);
        vmar_ml_trace_free(baseline.trace);
        vmar_ml_trace_free(adaptive.trace);
    }
    fclose(states); fclose(receipts); fclose(eval);
    puts("ML-MC-F3 native vMAR.MLP application PASS: paired=3, runs=6, states=150, receipts=144");
    return 0;
}
