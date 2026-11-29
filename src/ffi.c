#include "vmar_ml/ffi.h"
#include "vmar_ml/base.h"
#include "vmar_ml/evaluation.h"
#include "vmar_ml/frontier.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* F4.1 deliberately exposes no raw C pointers as handles. A stale token
 * cannot address freed memory: both slot index and global generation must
 * match. The registry is single-threaded; F4.2/F4.3 must serialize calls.
 */
enum { FFI_TRACE = 1, FFI_BASE = 2 };
typedef struct ffi_slot {
    void *pointer;
    uint32_t generation;
    uint32_t kind;
} ffi_slot;
static ffi_slot *slots;
static size_t slots_capacity;
static size_t slots_live;
static uint32_t next_generation = 1;

static int valid_record(uint32_t bytes, size_t expected) {
    return (uint64_t)bytes == (uint64_t)expected;
}

static int32_t to_size(uint64_t number, size_t *out) {
    if (number > SIZE_MAX) return VMAR_ML_FFI_ERR_RANGE;
    *out = (size_t)number;
    return VMAR_ML_OK;
}

static void *handle_get(uint64_t token, uint32_t kind) {
    uint32_t slot_id = (uint32_t)token;
    uint32_t generation = (uint32_t)(token >> 32);
    if (!slot_id || !generation || (uint64_t)slot_id > slots_capacity)
        return NULL;
    ffi_slot *slot = &slots[slot_id - 1];
    if (!slot->pointer || slot->generation != generation ||
        slot->kind != kind) return NULL;
    return slot->pointer;
}

static int32_t handle_new(void *pointer, uint32_t kind, uint64_t *out) {
    if (!pointer || !out) return VMAR_ML_ERR_ARGUMENT;
    if (!next_generation) return VMAR_ML_ERR_CAPACITY;
    size_t i = 0;
    while (i < slots_capacity && slots[i].pointer) ++i;
    if (i == slots_capacity) {
        if (slots_capacity >= UINT32_MAX) return VMAR_ML_ERR_CAPACITY;
        size_t next = slots_capacity ? slots_capacity * 2 : 16;
        if (next < slots_capacity || next > UINT32_MAX) next = UINT32_MAX;
        if (next > SIZE_MAX / sizeof(*slots)) return VMAR_ML_ERR_DIMENSION;
        ffi_slot *grown = realloc(slots, next * sizeof(*slots));
        if (!grown) return VMAR_ML_ERR_ALLOC;
        memset(grown + slots_capacity, 0,
               (next - slots_capacity) * sizeof(*slots));
        slots = grown;
        slots_capacity = next;
    }
    ffi_slot *slot = &slots[i];
    slot->pointer = pointer;
    slot->kind = kind;
    slot->generation = next_generation++;
    ++slots_live;
    *out = ((uint64_t)slot->generation << 32) | (uint64_t)(i + 1);
    return VMAR_ML_OK;
}

static int32_t handle_release(uint64_t token, uint32_t kind) {
    void *pointer = handle_get(token, kind);
    if (!pointer) return VMAR_ML_FFI_ERR_HANDLE;
    size_t index = (size_t)(uint32_t)token - 1;
    slots[index].pointer = NULL;
    slots[index].kind = 0;
    if (kind == FFI_TRACE) vmar_ml_trace_free(pointer);
    else vmar_ml_base_free(pointer);
    if (--slots_live == 0) {
        free(slots);
        slots = NULL;
        slots_capacity = 0;
        /* Deliberately do not reset next_generation: old tokens stay stale. */
    }
    return VMAR_ML_OK;
}

/* Strings are copied (NUL included), never returned as native pointers. */
static int32_t copy_string(const char *value, char *buffer, uint64_t capacity,
                           uint64_t *required) {
    if (!required) return VMAR_ML_ERR_ARGUMENT;
    if (!value) return VMAR_ML_ERR_NOT_FOUND;
    size_t len = strlen(value);
    if (len == SIZE_MAX) return VMAR_ML_FFI_ERR_RANGE;
    uint64_t bytes = (uint64_t)len + 1;
    if ((!buffer && capacity != 0) || (buffer && capacity == 0))
        return VMAR_ML_ERR_ARGUMENT;
    if (!buffer) {
        *required = bytes;
        return VMAR_ML_OK;
    }
    if (capacity < bytes) {
        *required = bytes;
        return VMAR_ML_FFI_ERR_BUFFER;
    }
    memcpy(buffer, value, len + 1);
    *required = bytes;
    return VMAR_ML_OK;
}

static int32_t copy_fixed(char *out, size_t cap, const char *value) {
    if (!value) return VMAR_ML_ERR_STATE;
    size_t n = strlen(value);
    if (n >= cap) return VMAR_ML_FFI_ERR_BUFFER;
    memcpy(out, value, n + 1);
    return VMAR_ML_OK;
}

uint32_t vmar_ml_ffi_abi_version(void) { return VMAR_ML_FFI_ABI_VERSION; }
uint32_t vmar_ml_ffi_kernel_api_version(void) { return VMAR_ML_API_VERSION; }
uint64_t vmar_ml_ffi_features(void) {
    return VMAR_ML_FFI_M01 | VMAR_ML_FFI_M02 | VMAR_ML_FFI_M03 |
           VMAR_ML_FFI_M04 | VMAR_ML_FFI_M05;
}
uint32_t vmar_ml_ffi_pointer_width(void) { return (uint32_t)sizeof(void *); }

uint64_t vmar_ml_ffi_record_size(uint32_t kind) {
    switch (kind) {
    case VMAR_ML_FFI_REC_TRACE_CONFIG: return sizeof(vmar_ml_ffi_trace_config);
    case VMAR_ML_FFI_REC_STATE: return sizeof(vmar_ml_ffi_state);
    case VMAR_ML_FFI_REC_ATTEMPT: return sizeof(vmar_ml_ffi_attempt);
    case VMAR_ML_FFI_REC_METRICS: return sizeof(vmar_ml_ffi_metrics);
    case VMAR_ML_FFI_REC_REGIME_CONFIG: return sizeof(vmar_ml_ffi_regime_config);
    case VMAR_ML_FFI_REC_REGIME_REPORT: return sizeof(vmar_ml_ffi_regime_report);
    case VMAR_ML_FFI_REC_FRONTIER_CONFIG: return sizeof(vmar_ml_ffi_frontier_config);
    case VMAR_ML_FFI_REC_FRONTIER_REPORT: return sizeof(vmar_ml_ffi_frontier_report);
    case VMAR_ML_FFI_REC_BASE_CONFIG: return sizeof(vmar_ml_ffi_base_config);
    case VMAR_ML_FFI_REC_BASE_ENTRY: return sizeof(vmar_ml_ffi_base_entry);
    case VMAR_ML_FFI_REC_BASE_INFO: return sizeof(vmar_ml_ffi_base_info);
    case VMAR_ML_FFI_REC_EVAL_CASE: return sizeof(vmar_ml_ffi_eval_case);
    case VMAR_ML_FFI_REC_EVAL_REPORT: return sizeof(vmar_ml_ffi_eval_report);
    default: return 0;
    }
}

int32_t vmar_ml_ffi_status_message(int32_t status, char *buffer,
                                    uint64_t capacity, uint64_t *required) {
    const char *message = NULL;
    switch (status) {
    case VMAR_ML_FFI_ERR_HANDLE: message = "invalid or stale FFI handle"; break;
    case VMAR_ML_FFI_ERR_BUFFER: message = "insufficient output buffer"; break;
    case VMAR_ML_FFI_ERR_RANGE: message = "value exceeds platform size"; break;
    default: message = vmar_ml_status_string((vmar_ml_status)status); break;
    }
    return copy_string(message, buffer, capacity, required);
}

int32_t vmar_ml_ffi_trace_create(const vmar_ml_ffi_trace_config *c,
                                 uint64_t *out) {
    if (!c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(c->struct_size, sizeof(*c)) ||
        c->api_version != VMAR_ML_API_VERSION)
        return VMAR_ML_ERR_ABI;
    if (c->reserved) return VMAR_ML_ERR_ARGUMENT;
    size_t p, states, attempts, stride;
    int32_t s = to_size(c->parameter_count, &p);
    if (s != VMAR_ML_OK) return s;
    s = to_size(c->state_capacity, &states);
    if (s != VMAR_ML_OK) return s;
    s = to_size(c->attempt_capacity, &attempts);
    if (s != VMAR_ML_OK) return s;
    s = to_size(c->theta_stride, &stride);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_trace_config internal = {
        .struct_size = sizeof(internal), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = p, .state_capacity = states,
        .attempt_capacity = attempts,
        .theta_capture = (vmar_ml_theta_capture)c->theta_capture,
        .theta_stride = stride, .run_id = c->run_id,
        .variable_id = c->variable_id, .dataset_id = c->dataset_id,
        .source_engine = c->source_engine, .source_revision = c->source_revision,
        .loss_definition = c->loss_definition
    };
    vmar_ml_trace *trace = NULL;
    s = vmar_ml_trace_create(&internal, &trace);
    if (s != VMAR_ML_OK) return s;
    s = handle_new(trace, FFI_TRACE, out);
    if (s != VMAR_ML_OK) vmar_ml_trace_free(trace);
    return s;
}

int32_t vmar_ml_ffi_trace_release(uint64_t handle) {
    return handle_release(handle, FFI_TRACE);
}

int32_t vmar_ml_ffi_trace_clone(uint64_t handle, uint64_t *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    vmar_ml_trace *copy = NULL;
    int32_t s = vmar_ml_trace_clone(trace, &copy);
    if (s != VMAR_ML_OK) return s;
    s = handle_new(copy, FFI_TRACE, out);
    if (s != VMAR_ML_OK) vmar_ml_trace_free(copy);
    return s;
}

int32_t vmar_ml_ffi_trace_is_sealed(uint64_t handle, int32_t *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    *out = vmar_ml_trace_is_sealed(trace);
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_trace_append_state(uint64_t handle,
                                       const vmar_ml_ffi_state *in,
                                       const double *theta) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!in) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(in->struct_size, sizeof(*in))) return VMAR_ML_ERR_ABI;
    if (in->reserved) return VMAR_ML_ERR_ARGUMENT;
    size_t index, theta_len;
    int32_t s = to_size(in->k, &index);
    if (s != VMAR_ML_OK) return s;
    s = to_size(in->theta_length, &theta_len);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_state_input state = {
        .struct_size = sizeof(state), .k = index, .present = in->present,
        .decision_tick = in->decision_tick,
        .learning_time = in->learning_time, .observed_time = in->observed_time,
        .loss = in->loss, .gradient_norm = in->gradient_norm,
        .eta = in->eta, .integrator_step = in->integrator_step,
        .memory_norm = in->memory_norm,
        .theta = theta, .theta_length = theta_len
    };
    return vmar_ml_trace_append_state(trace, &state);
}

int32_t vmar_ml_ffi_trace_append_attempt(uint64_t handle,
                                         const vmar_ml_ffi_attempt *in) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!in) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(in->struct_size, sizeof(*in))) return VMAR_ML_ERR_ABI;
    size_t proposal, base, attempts, rejected, evaluations;
    int32_t s = to_size(in->proposal_id, &proposal);
    if (s != VMAR_ML_OK) return s;
    s = to_size(in->base_k, &base);
    if (s != VMAR_ML_OK) return s;
    s = to_size(in->attempts, &attempts);
    if (s != VMAR_ML_OK) return s;
    s = to_size(in->rejected, &rejected);
    if (s != VMAR_ML_OK) return s;
    s = to_size(in->field_evaluations, &evaluations);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_attempt_summary attempt = {
        .struct_size = sizeof(attempt), .proposal_id = proposal,
        .base_k = base, .attempts = attempts, .rejected = rejected,
        .field_evaluations = evaluations, .accepted = in->accepted,
        .requested_step = in->requested_step,
        .effective_step = in->effective_step
    };
    return vmar_ml_trace_append_attempt(trace, &attempt);
}

int32_t vmar_ml_ffi_trace_seal(uint64_t handle) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    return trace ? vmar_ml_trace_seal(trace) : VMAR_ML_FFI_ERR_HANDLE;
}

int32_t vmar_ml_ffi_trace_counts(uint64_t handle, uint64_t *states,
                                 uint64_t *attempts, uint64_t *parameters) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!states || !attempts || !parameters) return VMAR_ML_ERR_ARGUMENT;
    *states = vmar_ml_trace_state_count(trace);
    *attempts = vmar_ml_trace_attempt_count(trace);
    *parameters = vmar_ml_trace_parameter_count(trace);
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_trace_copy_state(uint64_t handle, uint64_t index,
                                     vmar_ml_ffi_state *out,
                                     double *theta, uint64_t capacity,
                                     uint64_t *required) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out || !required) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    if (!theta && capacity) return VMAR_ML_ERR_ARGUMENT;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_state_view src = { .struct_size = sizeof(src) };
    s = vmar_ml_trace_get_state(trace, k, &src);
    if (s != VMAR_ML_OK) return s;
    uint64_t need = (src.present & VMAR_ML_HAS_THETA) ?
                     (uint64_t)src.theta_length : 0;
    *required = need;
    if (need > capacity) return VMAR_ML_FFI_ERR_BUFFER;
    if (need && !theta) return VMAR_ML_ERR_ARGUMENT;
    vmar_ml_ffi_state next = {
        .struct_size = sizeof(next), .k = src.k, .present = src.present,
        .decision_tick = src.decision_tick, .theta_length = need,
        .learning_time = src.learning_time, .observed_time = src.observed_time,
        .loss = src.loss, .gradient_norm = src.gradient_norm,
        .eta = src.eta, .integrator_step = src.integrator_step,
        .memory_norm = src.memory_norm
    };
    if (need) memcpy(theta, src.theta, (size_t)need * sizeof(double));
    *out = next;
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_trace_copy_attempt(uint64_t handle, uint64_t index,
                                       vmar_ml_ffi_attempt *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_attempt_summary a = { .struct_size = sizeof(a) };
    s = vmar_ml_trace_get_attempt(trace, k, &a);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_attempt) {
        .struct_size = sizeof(*out), .proposal_id = a.proposal_id,
        .base_k = a.base_k, .attempts = a.attempts,
        .rejected = a.rejected, .field_evaluations = a.field_evaluations,
        .accepted = a.accepted, .requested_step = a.requested_step,
        .effective_step = a.effective_step
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_trace_copy_metadata(uint64_t handle, const char *key,
                                        char *buffer, uint64_t capacity,
                                        uint64_t *required) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!key) return VMAR_ML_ERR_ARGUMENT;
    return copy_string(vmar_ml_trace_metadata(trace, key),
                       buffer, capacity, required);
}

int32_t vmar_ml_ffi_metrics_compute(uint64_t handle, uint64_t index,
                                    double alpha, vmar_ml_ffi_metrics *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_metrics m = { .struct_size = sizeof(m) };
    s = vmar_ml_metrics_compute(trace, k, alpha, &m);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_metrics) {
        .struct_size = sizeof(*out), .k = m.k, .available = m.available,
        .delta_loss = m.delta_loss,
        .theta_displacement = m.theta_displacement,
        .energy_proxy = m.energy_proxy,
        .relative_loss_reduction = m.relative_loss_reduction,
        .gradient_norm = m.gradient_norm
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_norm2(const double *values, uint64_t count,
                          double *out) {
    size_t n;
    int32_t s = to_size(count, &n);
    if (s != VMAR_ML_OK) return s;
    return vmar_ml_norm2(values, n, out);
}

static int32_t regime_config_internal(const vmar_ml_ffi_regime_config *in,
                                       vmar_ml_regime_config *out) {
    if (!in) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(in->struct_size, sizeof(*in))) return VMAR_ML_ERR_ABI;
    if (in->reserved) return VMAR_ML_ERR_ARGUMENT;
    size_t window;
    int32_t s = to_size(in->oscillation_window, &window);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_regime_config) {
        .struct_size = sizeof(*out),
        .profile_id = VMAR_ML_LEGACY_R_PROFILE,
        .tol_delta = in->tol_delta,
        .tol_grad_low = in->tol_grad_low,
        .tol_displacement_low = in->tol_displacement_low,
        .oscillation_window = window,
        .energy_alpha = in->energy_alpha
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_regime_config_legacy(vmar_ml_ffi_regime_config *out) {
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    vmar_ml_regime_config r = { .struct_size = sizeof(r) };
    int32_t s = vmar_ml_regime_config_legacy(&r);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_regime_config) {
        .struct_size = sizeof(*out), .oscillation_window = r.oscillation_window,
        .tol_delta = r.tol_delta, .tol_grad_low = r.tol_grad_low,
        .tol_displacement_low = r.tol_displacement_low,
        .energy_alpha = r.energy_alpha
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_regimes_classify(uint64_t handle, uint64_t index,
                                     const vmar_ml_ffi_regime_config *config,
                                     vmar_ml_ffi_regime_report *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_regime_config cfg;
    s = regime_config_internal(config, &cfg);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_regime_report report = { .struct_size = sizeof(report) };
    s = vmar_ml_regimes_classify(trace, k, &cfg, &report);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_ffi_regime_report next = {
        .struct_size = sizeof(next), .label = report.label,
        .quality = report.quality, .k = report.k,
        .metric_available = report.metric_available,
        .oscillation_sign_changes = report.oscillation_sign_changes
    };
    s = copy_fixed(next.profile_id, sizeof(next.profile_id), report.profile_id);
    if (s != VMAR_ML_OK) return s;
    s = copy_fixed(next.rule_id, sizeof(next.rule_id), report.rule_id);
    if (s != VMAR_ML_OK) return s;
    *out = next;
    return VMAR_ML_OK;
}

static int32_t frontier_config_internal(const vmar_ml_ffi_frontier_config *in,
                                        vmar_ml_frontier_config *out) {
    if (!in) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(in->struct_size, sizeof(*in))) return VMAR_ML_ERR_ABI;
    *out = (vmar_ml_frontier_config) {
        .struct_size = sizeof(*out), .tol_delta = in->tol_delta,
        .tol_grad_low = in->tol_grad_low,
        .tol_grad_high = in->tol_grad_high,
        .tol_displacement_low = in->tol_displacement_low,
        .energy_alpha = in->energy_alpha,
        .energy_mode = (vmar_ml_energy_threshold_mode)in->energy_mode,
        .energy_threshold = in->energy_threshold,
        .energy_quantile = in->energy_quantile
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_frontier_config_legacy(vmar_ml_ffi_frontier_config *out) {
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    vmar_ml_frontier_config f = { .struct_size = sizeof(f) };
    int32_t s = vmar_ml_frontier_config_legacy(&f);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_frontier_config) {
        .struct_size = sizeof(*out), .energy_mode = f.energy_mode,
        .tol_delta = f.tol_delta, .tol_grad_low = f.tol_grad_low,
        .tol_grad_high = f.tol_grad_high,
        .tol_displacement_low = f.tol_displacement_low,
        .energy_alpha = f.energy_alpha,
        .energy_threshold = f.energy_threshold,
        .energy_quantile = f.energy_quantile
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_frontiers_detect(uint64_t handle, uint64_t index,
                                     const vmar_ml_ffi_regime_config *regimes,
                                     const vmar_ml_ffi_frontier_config *config,
                                     vmar_ml_ffi_frontier_report *out) {
    vmar_ml_trace *trace = handle_get(handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_regime_config rc;
    vmar_ml_frontier_config fc;
    s = regime_config_internal(regimes, &rc);
    if (s != VMAR_ML_OK) return s;
    s = frontier_config_internal(config, &fc);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_frontier_report report = { .struct_size = sizeof(report) };
    s = vmar_ml_frontiers_detect(trace, k, &rc, &fc, &report);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_ffi_frontier_report next = {
        .struct_size = sizeof(next), .event = report.event,
        .severity = report.severity, .k = report.k,
        .metric_available = report.metric_available,
        .energy_threshold_available = report.energy_threshold_available,
        .effective_energy_threshold = report.effective_energy_threshold
    };
    s = copy_fixed(next.rule_id, sizeof(next.rule_id), report.rule_id);
    if (s != VMAR_ML_OK) return s;
    *out = next;
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_base_create(const vmar_ml_ffi_base_config *c,
                                uint64_t *out) {
    if (!c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(c->struct_size, sizeof(*c))) return VMAR_ML_ERR_ABI;
    if (c->reserved) return VMAR_ML_ERR_ARGUMENT;
    size_t capacity;
    int32_t s = to_size(c->variable_capacity, &capacity);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_base_config cfg = {
        .struct_size = sizeof(cfg), .variable_capacity = capacity,
        .system_id = c->system_id, .description = c->description
    };
    vmar_ml_base *base = NULL;
    s = vmar_ml_base_create(&cfg, &base);
    if (s != VMAR_ML_OK) return s;
    s = handle_new(base, FFI_BASE, out);
    if (s != VMAR_ML_OK) vmar_ml_base_free(base);
    return s;
}

int32_t vmar_ml_ffi_base_release(uint64_t handle) {
    return handle_release(handle, FFI_BASE);
}

int32_t vmar_ml_ffi_base_is_sealed(uint64_t handle, int32_t *out) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    *out = vmar_ml_base_is_sealed(base);
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_base_add(uint64_t handle,
                             const vmar_ml_ffi_base_entry *entry) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!entry) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(entry->struct_size, sizeof(*entry)))
        return VMAR_ML_ERR_ABI;
    if (entry->reserved) return VMAR_ML_ERR_ARGUMENT;
    vmar_ml_trace *trace = handle_get(entry->trace_handle, FFI_TRACE);
    if (!trace) return VMAR_ML_FFI_ERR_HANDLE;
    vmar_ml_base_variable_input v = {
        .struct_size = sizeof(v), .trace = trace,
        .observed_base_id = entry->observed_base_id,
        .observed_source_id = entry->observed_source_id,
        .observed_units = entry->observed_units,
        .observed_clock_id = entry->observed_clock_id,
        .learning_clock_id = entry->learning_clock_id,
        .diagnostic_reference = entry->diagnostic_reference
    };
    return vmar_ml_base_add(base, &v);
}

int32_t vmar_ml_ffi_base_seal(uint64_t handle) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    return base ? vmar_ml_base_seal(base) : VMAR_ML_FFI_ERR_HANDLE;
}

int32_t vmar_ml_ffi_base_count(uint64_t handle, uint64_t *out) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    *out = vmar_ml_base_count(base);
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_base_find(uint64_t handle, const char *variable_id,
                              uint64_t *out) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!variable_id || !out) return VMAR_ML_ERR_ARGUMENT;
    size_t index = 0;
    int32_t s = vmar_ml_base_find(base, variable_id, &index);
    if (s == VMAR_ML_OK) *out = index;
    return s;
}

int32_t vmar_ml_ffi_base_info_get(uint64_t handle, uint64_t index,
                                  vmar_ml_ffi_base_info *out) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_base_variable_view v = { .struct_size = sizeof(v) };
    s = vmar_ml_base_get(base, k, &v);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_base_info) {
        .struct_size = sizeof(*out), .parameter_count = v.parameter_count,
        .state_count = v.state_count, .attempt_count = v.attempt_count,
        .present_any = v.present_any, .present_all = v.present_all
    };
    return VMAR_ML_OK;
}

int32_t vmar_ml_ffi_base_copy_field(uint64_t handle, uint64_t index,
                                    const char *key, char *buffer,
                                    uint64_t capacity, uint64_t *required) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!key || !required) return VMAR_ML_ERR_ARGUMENT;
    size_t k;
    int32_t s = to_size(index, &k);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_base_variable_view v = { .struct_size = sizeof(v) };
    s = vmar_ml_base_get(base, k, &v);
    if (s != VMAR_ML_OK) return s;
    const char *text = NULL;
    if (!strcmp(key, "variable_id")) text = v.variable_id;
    else if (!strcmp(key, "observed_base_id")) text = v.observed_base_id;
    else if (!strcmp(key, "observed_source_id")) text = v.observed_source_id;
    else if (!strcmp(key, "observed_units")) text = v.observed_units;
    else if (!strcmp(key, "observed_clock_id")) text = v.observed_clock_id;
    else if (!strcmp(key, "learning_clock_id")) text = v.learning_clock_id;
    else if (!strcmp(key, "diagnostic_reference")) text = v.diagnostic_reference;
    else if (!strcmp(key, "run_id") || !strcmp(key, "dataset_id") ||
             !strcmp(key, "source_engine") || !strcmp(key, "source_revision") ||
             !strcmp(key, "loss_definition"))
        text = vmar_ml_trace_metadata(v.trace, key);
    return copy_string(text, buffer, capacity, required);
}

int32_t vmar_ml_ffi_base_copy_metadata(uint64_t handle, const char *key,
                                       char *buffer, uint64_t capacity,
                                       uint64_t *required) {
    vmar_ml_base *base = handle_get(handle, FFI_BASE);
    if (!base) return VMAR_ML_FFI_ERR_HANDLE;
    if (!key) return VMAR_ML_ERR_ARGUMENT;
    const char *value = NULL;
    if (!strcmp(key, "system_id")) value = vmar_ml_base_system_id(base);
    else if (!strcmp(key, "description")) value = vmar_ml_base_description(base);
    return copy_string(value, buffer, capacity, required);
}

int32_t vmar_ml_ffi_evaluate_offline(const vmar_ml_ffi_eval_case *b,
                                     const vmar_ml_ffi_eval_case *c,
                                     vmar_ml_ffi_eval_report *out) {
    if (!b || !c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (!valid_record(b->struct_size, sizeof(*b)) ||
        !valid_record(c->struct_size, sizeof(*c)) ||
        !valid_record(out->struct_size, sizeof(*out))) return VMAR_ML_ERR_ABI;
    if (b->reserved || c->reserved) return VMAR_ML_ERR_ARGUMENT;
    vmar_ml_trace *baseline = handle_get(b->trace_handle, FFI_TRACE);
    vmar_ml_trace *candidate = handle_get(c->trace_handle, FFI_TRACE);
    if (!baseline || !candidate) return VMAR_ML_FFI_ERR_HANDLE;
    size_t budget_b, budget_c;
    int32_t s = to_size(b->attempt_budget, &budget_b);
    if (s != VMAR_ML_OK) return s;
    s = to_size(c->attempt_budget, &budget_c);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_eval_case bc = {
        .struct_size = sizeof(bc), .trace = baseline,
        .architecture_id = b->architecture_id, .cohort_id = b->cohort_id,
        .split_id = b->split_id, .dynamics_mode = b->dynamics_mode,
        .integrator_id = b->integrator_id, .policy_id = b->policy_id,
        .metric_source_id = b->metric_source_id,
        .seed = b->seed, .attempt_budget = budget_b
    };
    vmar_ml_eval_case cc = {
        .struct_size = sizeof(cc), .trace = candidate,
        .architecture_id = c->architecture_id, .cohort_id = c->cohort_id,
        .split_id = c->split_id, .dynamics_mode = c->dynamics_mode,
        .integrator_id = c->integrator_id, .policy_id = c->policy_id,
        .metric_source_id = c->metric_source_id,
        .seed = c->seed, .attempt_budget = budget_c
    };
    vmar_ml_eval_report r = { .struct_size = sizeof(r) };
    s = vmar_ml_evaluate_offline(&bc, &cc, &r);
    if (s != VMAR_ML_OK) return s;
    *out = (vmar_ml_ffi_eval_report) {
        .struct_size = sizeof(*out), .comparability = r.comparability,
        .equivalence = r.equivalence, .mismatch_reasons = r.mismatch_reasons,
        .available = r.available,
        .baseline_n_valid = r.baseline_n_valid,
        .candidate_n_valid = r.candidate_n_valid,
        .baseline_observed_attempts = r.baseline_observed_attempts,
        .candidate_observed_attempts = r.candidate_observed_attempts,
        .baseline_final_loss = r.baseline_final_loss,
        .candidate_final_loss = r.candidate_final_loss,
        .descriptive_difference = r.descriptive_difference,
        .relative_difference = r.relative_difference
    };
    return VMAR_ML_OK;
}
