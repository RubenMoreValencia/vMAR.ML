#ifndef VMAR_ML_TEST_M04_FIXTURE_H
#define VMAR_ML_TEST_M04_FIXTURE_H

#include "vmar_ml/base.h"

/* A pair of genuinely heterogeneous frozen observational trajectories.
 * The independent R oracle reconstructs the registry from its own literals.
 */
static vmar_ml_trace *m04_make_trace(size_t which) {
    size_t p = which == 0 ? 1 : 2;
    size_t n = which == 0 ? 3 : 2;
    vmar_ml_trace_config c = {
        .struct_size = sizeof(c), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = p, .state_capacity = n,
        .attempt_capacity = which == 0 ? 3 : 1,
        .theta_capture = which == 0 ? VMAR_ML_THETA_FULL :
                                     VMAR_ML_THETA_STRIDED,
        .theta_stride = which == 0 ? 0 : 2,
        .run_id = which == 0 ? "run-temp" : "run-demand",
        .variable_id = which == 0 ? "temperatura" : "demanda",
        .dataset_id = "BO_PIURA",
        .source_engine = "frozen synthetic observations",
        .source_revision = "F2:M04", .loss_definition = "illustrative"
    };
    vmar_ml_trace *t = NULL;
    if (vmar_ml_trace_create(&c, &t) != VMAR_ML_OK) return NULL;
    for (size_t k = 0; k < n; ++k) {
        if (k) {
            if (which == 0 && k == 1) {
                vmar_ml_attempt_summary reject = {
                    .struct_size = sizeof(reject), .proposal_id = 1,
                    .base_k = 0, .attempts = 1, .rejected = 1,
                    .accepted = 0, .requested_step = .1,
                    .effective_step = .1
                };
                if (vmar_ml_trace_append_attempt(t, &reject) != VMAR_ML_OK)
                    goto fail;
            }
            vmar_ml_attempt_summary accept = {
                .struct_size = sizeof(accept), .proposal_id = which == 0 ?
                                              k+1 : k,
                .base_k = k-1, .attempts = 1, .accepted = 1,
                .requested_step = .1, .effective_step = .1
            };
            if (vmar_ml_trace_append_attempt(t, &accept) != VMAR_ML_OK)
                goto fail;
        }
        double theta[2] = { .5 + .1*(double)k, 1.0 + .2*(double)k };
        vmar_ml_state_input s = {
            .struct_size = sizeof(s), .k = k,
            .present = VMAR_ML_HAS_LOSS | VMAR_ML_HAS_GRAD_NORM |
                       VMAR_ML_HAS_THETA | VMAR_ML_HAS_LEARNING_TIME,
            .loss = 1.0 - .1*(double)k,
            .gradient_norm = .5 - .1*(double)k,
            .theta = theta, .theta_length = p,
            .learning_time = .1*(double)k
        };
        if (which == 0) {
            s.present |= VMAR_ML_HAS_OBSERVED_TIME |
                         VMAR_ML_HAS_INTEGRATOR_STEP;
            s.observed_time = 12 + (double)k;
            s.integrator_step = k ? .1 : 0;
        } else if (k == 0) {
            s.present |= VMAR_ML_HAS_OBSERVED_TIME;
            s.observed_time = 365;
        } else {
            s.present &= ~VMAR_ML_HAS_GRAD_NORM;
        }
        if (vmar_ml_trace_append_state(t, &s) != VMAR_ML_OK) goto fail;
    }
    if (vmar_ml_trace_seal(t) != VMAR_ML_OK) goto fail;
    return t;
fail:
    vmar_ml_trace_free(t);
    return NULL;
}

static vmar_ml_base_variable_input m04_entry(const vmar_ml_trace *t,
                                              size_t which) {
    return (vmar_ml_base_variable_input) {
        .struct_size = sizeof(vmar_ml_base_variable_input), .trace = t,
        .observed_base_id = "BO_PIURA",
        .observed_source_id = which == 0 ? "sensor_temperatura" :
                                           "transacciones",
        .observed_units = which == 0 ? "C" : "operaciones",
        .observed_clock_id = which == 0 ? "segundos" : "dias",
        .learning_clock_id = which == 0 ? "k_iter" : "tiempo_optimizer",
        .diagnostic_reference = which == 0 ? "M03:legacy_r_0_1_0:run-temp" : NULL
    };
}

#endif
