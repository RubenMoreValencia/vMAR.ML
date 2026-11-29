#include "vmar_ml/metrics.h"

#include <math.h>
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
    return 1; \
} } while (0)

static int near(double actual, double expected) {
    return fabs(actual - expected) <= 1e-12 + 1e-10*fabs(expected);
}

static vmar_ml_trace *fixture(vmar_ml_theta_capture capture, double initial_loss,
                              int missing_last_grad) {
    vmar_ml_trace_config cfg = {
        .struct_size=sizeof(cfg), .api_version=VMAR_ML_API_VERSION,
        .parameter_count=2, .state_capacity=3, .attempt_capacity=2,
        .theta_capture=capture, .run_id="r", .variable_id="x",
        .dataset_id="f3-algebra", .source_engine="R/C23 comparison",
        .source_revision="f1-sha", .loss_definition="MSE"
    };
    vmar_ml_trace *t = NULL;
    if (vmar_ml_trace_create(&cfg, &t) != VMAR_ML_OK) return NULL;
    double theta[3][2] = {{0.0,0.0},{0.3,0.4},{0.3,0.5}};
    double loss[3] = {initial_loss, 0.8, 0.7};
    double grad[3] = {0.5, 0.2, 0.1};
    for (size_t k = 0; k < 3; ++k) {
        if (k) {
            vmar_ml_attempt_summary a = {
                .struct_size=sizeof(a), .proposal_id=k, .base_k=k-1,
                .attempts=1, .field_evaluations=4,
                .accepted=1, .requested_step=.1,
                .effective_step=.1
            };
            if (vmar_ml_trace_append_attempt(t, &a) != VMAR_ML_OK) goto fail;
        }
        vmar_ml_state_input s = {
            .struct_size=sizeof(s), .k=k,
            .present=VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                     VMAR_ML_HAS_THETA | VMAR_ML_HAS_LEARNING_TIME |
                     VMAR_ML_HAS_INTEGRATOR_STEP,
            .loss=loss[k], .gradient_norm=grad[k], .theta=theta[k],
            .theta_length=2, .learning_time=k*.1,
            .integrator_step=k ? .1 : 0
        };
        if (missing_last_grad && k == 2)
            s.present &= ~VMAR_ML_HAS_GRAD_NORM;
        if (vmar_ml_trace_append_state(t, &s) != VMAR_ML_OK) goto fail;
    }
    if (vmar_ml_trace_seal(t) != VMAR_ML_OK) goto fail;
    return t;
fail:
    vmar_ml_trace_free(t);
    return NULL;
}

static int test_historical_math(void) {
    vmar_ml_trace *t = fixture(VMAR_ML_THETA_FULL, 1.0, 0);
    CHECK(t != NULL);
    const double expected_delta[] = {0, -0.2, -0.1};
    const double expected_step[] = {0, 0.5, 0.1};
    const double expected_energy[] = {1.025, 0.804, 0.701};
    const double expected_relative[] = {0, 0.2, 0.3};
    for (size_t k = 0; k < 3; ++k) {
        vmar_ml_metrics m = { .struct_size=sizeof(m) };
        CHECK(vmar_ml_metrics_compute(t, k, .1, &m) == VMAR_ML_OK);
        CHECK(m.k == k);
        CHECK(m.available & VMAR_ML_METRIC_ENERGY_PROXY);
        CHECK(near(m.energy_proxy, expected_energy[k]));
        CHECK(m.available & VMAR_ML_METRIC_GRAD_NORM);
        CHECK(m.available & VMAR_ML_METRIC_RELATIVE_LOSS_REDUCTION);
        CHECK(near(m.relative_loss_reduction, expected_relative[k]));
        if (k == 0) {
            CHECK(!(m.available & VMAR_ML_METRIC_DELTA_LOSS));
            CHECK(!(m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT));
        } else {
            CHECK(m.available & VMAR_ML_METRIC_DELTA_LOSS);
            CHECK(m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT);
            CHECK(near(m.delta_loss, expected_delta[k]));
            CHECK(near(m.theta_displacement, expected_step[k]));
        }
    }
    vmar_ml_metrics unchanged = { .struct_size=sizeof(unchanged), .k=456 };
    CHECK(vmar_ml_metrics_compute(t, 1, -.1, &unchanged) == VMAR_ML_ERR_ARGUMENT);
    CHECK(unchanged.k == 456);
    CHECK(vmar_ml_metrics_compute(t, 3, .1, &unchanged) == VMAR_ML_ERR_DIMENSION);
    CHECK(unchanged.k == 456);
    vmar_ml_trace_free(t);
    return 0;
}

static int test_missing_and_zero(void) {
    vmar_ml_trace *t = fixture(VMAR_ML_THETA_NONE, 0.0, 1);
    CHECK(t != NULL);
    vmar_ml_metrics m = { .struct_size=sizeof(m) };
    CHECK(vmar_ml_metrics_compute(t, 0, 0, &m) == VMAR_ML_OK);
    CHECK(m.available & VMAR_ML_METRIC_ENERGY_PROXY);
    CHECK(near(m.energy_proxy, 0.0));
    CHECK(!(m.available & VMAR_ML_METRIC_RELATIVE_LOSS_REDUCTION));
    CHECK(vmar_ml_metrics_compute(t, 2, .1, &m) == VMAR_ML_OK);
    CHECK(!(m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT));
    CHECK(!(m.available & VMAR_ML_METRIC_ENERGY_PROXY));
    CHECK(!(m.available & VMAR_ML_METRIC_GRAD_NORM));
    CHECK(m.available & VMAR_ML_METRIC_DELTA_LOSS);
    vmar_ml_trace_free(t);
    return 0;
}

static int test_norm_guards(void) {
    double input[] = {3,4};
    double norm = -9.0;
    CHECK(vmar_ml_norm2(input, 2, &norm) == VMAR_ML_OK);
    CHECK(near(norm, 5));
    input[0] = NAN;
    CHECK(vmar_ml_norm2(input, 2, &norm) == VMAR_ML_ERR_NUMERIC);
    CHECK(norm == 5);
    CHECK(vmar_ml_norm2(input, 0, &norm) == VMAR_ML_ERR_ARGUMENT);
    input[0] = 1.7e308;
    input[1] = 1.7e308;
    CHECK(vmar_ml_norm2(input, 2, &norm) == VMAR_ML_ERR_NUMERIC);
    CHECK(norm == 5);
    return 0;
}

int main(void) {
    if (test_historical_math()) return 1;
    if (test_missing_and_zero()) return 1;
    if (test_norm_guards()) return 1;
    puts("test_metrics PASS");
    return 0;
}
