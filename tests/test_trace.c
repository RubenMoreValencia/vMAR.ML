#include "vmar_ml/trace.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
    return 1; \
} } while (0)

static vmar_ml_trace_config config(vmar_ml_theta_capture capture, size_t stride,
                                   size_t state_capacity, size_t attempt_capacity) {
    return (vmar_ml_trace_config) {
        .struct_size = sizeof(vmar_ml_trace_config),
        .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 2,
        .state_capacity = state_capacity,
        .attempt_capacity = attempt_capacity,
        .theta_capture = capture,
        .theta_stride = stride,
        .run_id = "run-f3-001",
        .variable_id = "x_1",
        .dataset_id = "synthetic-fixture",
        .source_engine = "vMAR.MLP",
        .source_revision = "2636e71df9573c61cf59a1dbd0abc5b014b04c3d",
        .loss_definition = "full-batch MSE"
    };
}

static vmar_ml_state_input state(size_t k, double time, double step,
                                 double loss, double grad, const double *theta) {
    return (vmar_ml_state_input) {
        .struct_size = sizeof(vmar_ml_state_input),
        .k = k,
        .present = VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                   VMAR_ML_HAS_LEARNING_TIME | VMAR_ML_HAS_INTEGRATOR_STEP |
                   VMAR_ML_HAS_THETA,
        .learning_time = time, .integrator_step = step,
        .loss = loss, .gradient_norm = grad,
        .theta = theta, .theta_length = 2
    };
}

static vmar_ml_attempt_summary attempt(size_t id, size_t base_k,
                                       size_t count, size_t rejected, int accepted,
                                       double requested, double effective) {
    return (vmar_ml_attempt_summary) {
        .struct_size = sizeof(vmar_ml_attempt_summary),
        .proposal_id = id, .base_k = base_k,
        .attempts = count, .rejected = rejected,
        .field_evaluations = count * 4, .accepted = accepted,
        .requested_step = requested, .effective_step = effective
    };
}

static int test_confirmed_and_rejected(void) {
    vmar_ml_trace_config cfg = config(VMAR_ML_THETA_FULL, 0, 4, 4);
    vmar_ml_trace *trace = NULL;
    CHECK(vmar_ml_trace_create(&cfg, &trace) == VMAR_ML_OK);
    CHECK(trace != NULL);
    CHECK(vmar_ml_trace_parameter_count(trace) == 2);
    CHECK(!strcmp(vmar_ml_trace_metadata(trace, "variable_id"), "x_1"));
    CHECK(vmar_ml_trace_metadata(trace, "does_not_exist") == NULL);

    double theta0[] = {0.0, 0.0};
    vmar_ml_state_input s0 = state(0, 0.0, 0.0, 1.0, 0.5, theta0);
    s0.loss = NAN;
    CHECK(vmar_ml_trace_append_state(trace, &s0) == VMAR_ML_ERR_NUMERIC);
    CHECK(vmar_ml_trace_state_count(trace) == 0);
    s0.loss = 1.0;
    CHECK(vmar_ml_trace_append_state(trace, &s0) == VMAR_ML_OK);

    double theta1[] = {0.3, 0.4};
    vmar_ml_state_input s1 = state(1, 0.2, 0.2, 0.8, 0.2, theta1);
    CHECK(vmar_ml_trace_append_state(trace, &s1) == VMAR_ML_ERR_ORDER);
    vmar_ml_attempt_summary a1 = attempt(1, 0, 2, 2, 1, 0.4, 0.2);
    CHECK(vmar_ml_trace_append_attempt(trace, &a1) == VMAR_ML_ERR_ARGUMENT);
    CHECK(vmar_ml_trace_attempt_count(trace) == 0);
    a1.rejected = 1;
    CHECK(vmar_ml_trace_append_attempt(trace, &a1) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_ERR_STATE);
    CHECK(vmar_ml_trace_append_attempt(trace, &a1) == VMAR_ML_ERR_STATE);

    s1.learning_time = 0.3; /* elapsed time disagrees with effective step */
    CHECK(vmar_ml_trace_append_state(trace, &s1) == VMAR_ML_ERR_ORDER);
    CHECK(vmar_ml_trace_state_count(trace) == 1);
    s1.learning_time = 0.2;
    CHECK(vmar_ml_trace_append_state(trace, &s1) == VMAR_ML_OK);
    theta1[0] = 100.0; /* caller mutates input; stored copy stays unchanged */
    vmar_ml_state_view view = { .struct_size = sizeof(view) };
    CHECK(vmar_ml_trace_get_state(trace, 1, &view) == VMAR_ML_OK);
    CHECK(view.theta && view.theta[0] == 0.3 && view.theta[1] == 0.4);

    vmar_ml_attempt_summary a2 = attempt(2, 1, 3, 3, 0, 0.2, 0.05);
    CHECK(vmar_ml_trace_append_attempt(trace, &a2) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_state_count(trace) == 2);
    CHECK(vmar_ml_trace_attempt_count(trace) == 2);
    double theta2[] = {0.3, 0.5};
    vmar_ml_state_input s2 = state(2, 0.3, 0.1, 0.7, 0.1, theta2);
    CHECK(vmar_ml_trace_append_state(trace, &s2) == VMAR_ML_ERR_ORDER);
    vmar_ml_attempt_summary a3 = attempt(3, 1, 1, 0, 1, 0.1, 0.1);
    CHECK(vmar_ml_trace_append_attempt(trace, &a3) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_append_state(trace, &s2) == VMAR_ML_OK);

    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_is_sealed(trace));
    CHECK(vmar_ml_trace_state_count(trace) == 3);
    CHECK(vmar_ml_trace_attempt_count(trace) == 3);
    CHECK(vmar_ml_trace_append_attempt(trace, &a3) == VMAR_ML_ERR_SEALED);
    CHECK(vmar_ml_trace_get_state(trace, 40, &view) == VMAR_ML_ERR_DIMENSION);
    vmar_ml_attempt_summary reread = { .struct_size = sizeof(reread) };
    CHECK(vmar_ml_trace_get_attempt(trace, 1, &reread) == VMAR_ML_OK);
    CHECK(reread.accepted == 0 && reread.rejected == 3 && reread.base_k == 1);
    vmar_ml_trace_free(trace);
    return 0;
}

static int test_strided_and_absent(void) {
    vmar_ml_trace_config cfg = config(VMAR_ML_THETA_STRIDED, 2, 3, 2);
    vmar_ml_trace *trace = NULL;
    CHECK(vmar_ml_trace_create(&cfg, &trace) == VMAR_ML_OK);
    double theta0[] = {0.0, 0.0}, theta1[] = {0.3, 0.4}, theta2[] = {0.3, 0.5};
    vmar_ml_state_input s = state(0, 0, 0, 1, .5, theta0);
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_OK);
    vmar_ml_attempt_summary a = attempt(1, 0, 1, 0, 1, 1, 1);
    CHECK(vmar_ml_trace_append_attempt(trace, &a) == VMAR_ML_OK);
    s = state(1, 1, 1, .8, .2, theta1);
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_OK);
    a = attempt(2, 1, 1, 0, 1, 1, 1);
    CHECK(vmar_ml_trace_append_attempt(trace, &a) == VMAR_ML_OK);
    s = state(2, 2, 1, .7, .1, theta2);
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_OK);
    vmar_ml_state_view view = { .struct_size = sizeof(view) };
    CHECK(vmar_ml_trace_get_state(trace, 0, &view) == VMAR_ML_OK);
    CHECK(view.present & VMAR_ML_HAS_THETA);
    CHECK(vmar_ml_trace_get_state(trace, 1, &view) == VMAR_ML_OK);
    CHECK(!(view.present & VMAR_ML_HAS_THETA) && view.theta == NULL);
    CHECK(vmar_ml_trace_get_state(trace, 2, &view) == VMAR_ML_OK);
    CHECK(view.present & VMAR_ML_HAS_THETA);
    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_OK);
    vmar_ml_trace_free(trace);

    cfg = config(VMAR_ML_THETA_NONE, 0, 1, 0);
    CHECK(vmar_ml_trace_create(&cfg, &trace) == VMAR_ML_OK);
    s = state(0, 0, 0, 0, 0, theta0); /* zero is present, theta is intentionally dropped */
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_get_state(trace, 0, &view) == VMAR_ML_OK);
    CHECK((view.present & VMAR_ML_HAS_LOSS) && view.loss == 0.0);
    CHECK(!(view.present & VMAR_ML_HAS_THETA));
    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_OK);
    vmar_ml_trace_free(trace);
    return 0;
}

static int test_guards_and_abi(void) {
    vmar_ml_trace *trace = NULL;
    vmar_ml_trace_config cfg = config(VMAR_ML_THETA_FULL, 0, 1, 0);
    cfg.api_version = 0;
    CHECK(vmar_ml_trace_create(&cfg, &trace) == VMAR_ML_ERR_ABI && trace == NULL);
    cfg.api_version = VMAR_ML_API_VERSION;
    CHECK(vmar_ml_trace_create(&cfg, &trace) == VMAR_ML_OK);
    double theta[] = {0.0, 0.0};
    vmar_ml_state_input s = state(0, 0, 0, 1, .1, theta);
    s.theta_length = 1;
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_ERR_DIMENSION);
    CHECK(vmar_ml_trace_state_count(trace) == 0);
    s.theta_length = 2;
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_OK);
    vmar_ml_attempt_summary impossible = attempt(1, 0, 1, 0, 1, .1, .1);
    CHECK(vmar_ml_trace_append_attempt(trace, &impossible) == VMAR_ML_ERR_CAPACITY);
    CHECK(vmar_ml_trace_attempt_count(trace) == 0);
    CHECK(vmar_ml_trace_append_state(trace, &s) == VMAR_ML_ERR_CAPACITY);
    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_seal(trace) == VMAR_ML_ERR_SEALED);
    vmar_ml_trace_free(trace);
    CHECK(vmar_ml_trace_state_count(NULL) == 0);
    vmar_ml_trace_free(NULL);
    return 0;
}

int main(void) {
    if (test_confirmed_and_rejected()) return 1;
    if (test_strided_and_absent()) return 1;
    if (test_guards_and_abi()) return 1;
    puts("test_trace PASS");
    return 0;
}
