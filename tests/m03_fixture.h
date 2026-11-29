#ifndef VMAR_ML_TEST_M03_FIXTURE_H
#define VMAR_ML_TEST_M03_FIXTURE_H

#include "vmar_ml/frontier.h"

#define M03_COUNT 14

/* Independently reproduced in reference/oracle_regimes.R (do not source C).
 * Cases include directed descent, plateau, pressure, regression, parameter
 * stabilization, oscillation and high gradient/energy precedence.
 */
static const double m03_loss[M03_COUNT] = {
    1.00, .80, .79999, .79998, .83, .83, .80,
    .82, .79, .81, .78, .77, .80, .80
};
static const double m03_grad[M03_COUNT] = {
    .1, .1, .005, .05, .1, .004, .2,
    .1, .1, .1, .1, .6, .7, .05
};
static const double m03_theta[M03_COUNT] = {
    0, .2, .21, .22, .24, .24, .34,
    .44, .54, .64, .74, .84, .94, .94
};

static vmar_ml_trace *m03_fixture(vmar_ml_theta_capture capture,
                                  size_t missing_grad_index) {
    vmar_ml_trace_config c = {
        .struct_size = sizeof(c), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = M03_COUNT,
        .attempt_capacity = M03_COUNT-1, .theta_capture = capture,
        .run_id = "m03-fixture", .variable_id = "x",
        .dataset_id = "independent-r-c23-m03",
        .source_engine = "frozen synthetic observations",
        .source_revision = "F2:legacy_r_0_1_0",
        .loss_definition = "illustrative finite trajectory"
    };
    vmar_ml_trace *t = NULL;
    if (vmar_ml_trace_create(&c, &t) != VMAR_ML_OK) return NULL;
    for (size_t k = 0; k < M03_COUNT; ++k) {
        if (k) {
            vmar_ml_attempt_summary a = {
                .struct_size = sizeof(a), .proposal_id = k, .base_k = k-1,
                .attempts = 1, .accepted = 1, .effective_step = .1,
                .requested_step = .1, .field_evaluations = 2
            };
            if (vmar_ml_trace_append_attempt(t, &a) != VMAR_ML_OK) goto fail;
        }
        vmar_ml_state_input s = {
            .struct_size = sizeof(s), .k = k,
            .present = VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                       VMAR_ML_HAS_THETA | VMAR_ML_HAS_LEARNING_TIME |
                       VMAR_ML_HAS_INTEGRATOR_STEP,
            .loss = m03_loss[k], .gradient_norm = m03_grad[k],
            .theta = &m03_theta[k], .theta_length = 1,
            .learning_time = .1 * (double)k,
            .integrator_step = k ? .1 : 0
        };
        if (k == missing_grad_index) s.present &= ~VMAR_ML_HAS_GRAD_NORM;
        if (vmar_ml_trace_append_state(t, &s) != VMAR_ML_OK) goto fail;
    }
    if (vmar_ml_trace_seal(t) != VMAR_ML_OK) goto fail;
    return t;
fail:
    vmar_ml_trace_free(t);
    return NULL;
}

#endif
