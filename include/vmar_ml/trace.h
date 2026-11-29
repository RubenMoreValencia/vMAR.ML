#ifndef VMAR_ML_TRACE_H
#define VMAR_ML_TRACE_H

#include <stddef.h>
#include <stdint.h>

#include "vmar_ml/status.h"
#include "vmar_ml/version.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Presence bits are meaningful independently of numeric zero. */
typedef enum vmar_ml_channel {
    VMAR_ML_HAS_LOSS = UINT64_C(1) << 0,
    VMAR_ML_HAS_GRAD_NORM = UINT64_C(1) << 1,
    VMAR_ML_HAS_ETA = UINT64_C(1) << 2,
    VMAR_ML_HAS_INTEGRATOR_STEP = UINT64_C(1) << 3,
    VMAR_ML_HAS_MEMORY_NORM = UINT64_C(1) << 4,
    VMAR_ML_HAS_LEARNING_TIME = UINT64_C(1) << 5,
    VMAR_ML_HAS_OBSERVED_TIME = UINT64_C(1) << 6,
    VMAR_ML_HAS_DECISION_TICK = UINT64_C(1) << 7,
    VMAR_ML_HAS_THETA = UINT64_C(1) << 8
} vmar_ml_channel;

#define VMAR_ML_ALL_CHANNELS ((UINT64_C(1) << 9) - 1)

typedef enum vmar_ml_theta_capture {
    VMAR_ML_THETA_NONE = 0,
    VMAR_ML_THETA_FULL = 1,
    VMAR_ML_THETA_STRIDED = 2
} vmar_ml_theta_capture;

/* Input strings are borrowed and copied by trace_create. */
typedef struct vmar_ml_trace_config {
    size_t struct_size;
    uint32_t api_version;
    size_t parameter_count;
    size_t state_capacity;
    size_t attempt_capacity;
    vmar_ml_theta_capture theta_capture;
    size_t theta_stride; /* only STRIDED; capture k=0, stride, 2*stride ... */
    const char *run_id;
    const char *variable_id;
    const char *dataset_id;
    const char *source_engine;
    const char *source_revision;
    const char *loss_definition;
} vmar_ml_trace_config;

/* A confirmed state. The k=0 state must be appended before any proposals.
 * Fields not declared in `present` are ignored. `theta` is borrowed for the
 * duration of append and must be parameter_count doubles when declared.
 * learning_time is optimizer/integration time, never observed physical time.
 */
typedef struct vmar_ml_state_input {
    size_t struct_size;
    size_t k;
    uint64_t present;
    double learning_time;
    double observed_time;
    uint64_t decision_tick;
    double loss;
    double gradient_norm;
    double eta;
    double integrator_step;
    double memory_norm;
    const double *theta;
    size_t theta_length;
} vmar_ml_state_input;

/* The returned theta pointer is a borrowed read-only view. It remains valid
 * until trace mutation or destruction; no caller may release or write it.
 * Missing theta is indicated by present, never by interpreting a zero value.
 */
typedef vmar_ml_state_input vmar_ml_state_view;

/* One observation is the summary of ONE proposal, which may itself have
 * multiple backtracking attempts. It is not a per-attempt candidate log.
 * The accepted flag is 0 or 1, and attempts = rejected + accepted.
 */
typedef struct vmar_ml_attempt_summary {
    size_t struct_size;
    size_t proposal_id; /* starts at 1 and increases consecutively */
    size_t base_k;
    size_t attempts;
    size_t rejected;
    size_t field_evaluations;
    int accepted;
    double requested_step;
    double effective_step;
} vmar_ml_attempt_summary;

typedef struct vmar_ml_trace vmar_ml_trace;

/* Library-owned opaque handle. All errors preserve *out_trace. */
vmar_ml_status vmar_ml_trace_create(const vmar_ml_trace_config *config,
                                    vmar_ml_trace **out_trace);
void vmar_ml_trace_free(vmar_ml_trace *trace);

/* Deep-clone a sealed trace with its original theta capture policy, states,
 * proposal order, metadata, missingness and parameter ownership. The caller
 * owns the returned trace and must free it. Does not modify *out on failure.
 */
vmar_ml_status vmar_ml_trace_clone(const vmar_ml_trace *source,
                                   vmar_ml_trace **out_trace);

/* Initial state k=0, then an accepted proposal, then confirmed k+1.
 * Rejections are recorded only in append_attempt. Every append is atomic.
 * The trace is single-writer and must not be mutated concurrently.
 */
vmar_ml_status vmar_ml_trace_append_state(vmar_ml_trace *trace,
                                          const vmar_ml_state_input *state);
vmar_ml_status vmar_ml_trace_append_attempt(vmar_ml_trace *trace,
                                            const vmar_ml_attempt_summary *attempt);
vmar_ml_status vmar_ml_trace_seal(vmar_ml_trace *trace);

size_t vmar_ml_trace_state_count(const vmar_ml_trace *trace);
size_t vmar_ml_trace_attempt_count(const vmar_ml_trace *trace);
size_t vmar_ml_trace_parameter_count(const vmar_ml_trace *trace);
int vmar_ml_trace_is_sealed(const vmar_ml_trace *trace);

vmar_ml_status vmar_ml_trace_get_state(const vmar_ml_trace *trace, size_t index,
                                       vmar_ml_state_view *out_state);
vmar_ml_status vmar_ml_trace_get_attempt(const vmar_ml_trace *trace,
                                         size_t index,
                                         vmar_ml_attempt_summary *out_attempt);

/* Borrowed strings valid until free; NULL indicates an invalid key. */
const char *vmar_ml_trace_metadata(const vmar_ml_trace *trace,
                                   const char *key);

#ifdef __cplusplus
}
#endif
#endif
