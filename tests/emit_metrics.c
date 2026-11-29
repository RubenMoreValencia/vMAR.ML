#include "vmar_ml/metrics.h"

#include <stdio.h>

static int generate(void) {
    vmar_ml_trace_config cfg = {
        .struct_size=sizeof(cfg), .api_version=VMAR_ML_API_VERSION,
        .parameter_count=2, .state_capacity=3, .attempt_capacity=2,
        .theta_capture=VMAR_ML_THETA_FULL,
        .run_id="oracle-001", .variable_id="x_1", .dataset_id="synthetic-001",
        .source_engine="vMAR.MLP", .source_revision="F1-2636e71d",
        .loss_definition="fixed historical metric fixture"
    };
    vmar_ml_trace *t = NULL;
    if (vmar_ml_trace_create(&cfg, &t) != VMAR_ML_OK) return 1;
    const double theta[][2] = {{0,0},{.3,.4},{.3,.5}};
    const double loss[] = {1,.8,.7};
    const double grad[] = {.5,.2,.1};
    for (size_t k=0;k<3;++k) {
        if (k) {
            vmar_ml_attempt_summary a = {
                .struct_size=sizeof(a), .proposal_id=k, .base_k=k-1,
                .attempts=1, .field_evaluations=4,
                .accepted=1, .requested_step=.1,
                .effective_step=.1
            };
            if (vmar_ml_trace_append_attempt(t,&a) != VMAR_ML_OK) goto fail;
        }
        vmar_ml_state_input s = {
            .struct_size=sizeof(s), .k=k,
            .present=VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                     VMAR_ML_HAS_THETA | VMAR_ML_HAS_LEARNING_TIME |
                     VMAR_ML_HAS_INTEGRATOR_STEP,
            .learning_time=.1*k, .integrator_step=k ? .1 : 0,
            .loss=loss[k], .gradient_norm=grad[k],
            .theta=theta[k], .theta_length=2
        };
        if (vmar_ml_trace_append_state(t,&s) != VMAR_ML_OK) goto fail;
    }
    if (vmar_ml_trace_seal(t) != VMAR_ML_OK) goto fail;
    puts("k,delta_loss,theta_displacement,energy_proxy,gradient_norm,relative_loss_reduction");
    for (size_t k=0;k<3;++k) {
        vmar_ml_metrics m = { .struct_size=sizeof(m) };
        if (vmar_ml_metrics_compute(t,k,.1,&m) != VMAR_ML_OK) goto fail;
        printf("%zu,",k);
        if (m.available & VMAR_ML_METRIC_DELTA_LOSS) printf("%.17g",m.delta_loss);
        putchar(',');
        if (m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT)
            printf("%.17g",m.theta_displacement);
        putchar(',');
        if (m.available & VMAR_ML_METRIC_ENERGY_PROXY) printf("%.17g",m.energy_proxy);
        putchar(',');
        if (m.available & VMAR_ML_METRIC_GRAD_NORM) printf("%.17g",m.gradient_norm);
        putchar(',');
        if (m.available & VMAR_ML_METRIC_RELATIVE_LOSS_REDUCTION)
            printf("%.17g",m.relative_loss_reduction);
        putchar('\n');
    }
    vmar_ml_trace_free(t);
    return 0;
fail:
    vmar_ml_trace_free(t);
    return 1;
}

int main(void) { return generate(); }
