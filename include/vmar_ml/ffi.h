#ifndef VMAR_ML_FFI_H
#define VMAR_ML_FFI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* F4.1 compatibility façade, ABI 1.0. Development-only until its platform
 * matrix is independently verified. Handles are opaque generation-tagged
 * tokens, NOT memory addresses. All records are caller allocated and use
 * the exact struct_size returned by vmar_ml_ffi_record_size().
 */
#define VMAR_ML_FFI_ABI_MAJOR 1u
#define VMAR_ML_FFI_ABI_MINOR 0u
#define VMAR_ML_FFI_ABI_VERSION ((1u << 16) | 0u)

#define VMAR_ML_FFI_M01 (UINT64_C(1) << 0)
#define VMAR_ML_FFI_M02 (UINT64_C(1) << 1)
#define VMAR_ML_FFI_M03 (UINT64_C(1) << 2)
#define VMAR_ML_FFI_M04 (UINT64_C(1) << 3)
#define VMAR_ML_FFI_M05 (UINT64_C(1) << 4)

enum {
    VMAR_ML_FFI_ERR_HANDLE = 1001,
    VMAR_ML_FFI_ERR_BUFFER = 1002,
    VMAR_ML_FFI_ERR_RANGE = 1003
};

enum vmar_ml_ffi_record_kind {
    VMAR_ML_FFI_REC_TRACE_CONFIG = 1,
    VMAR_ML_FFI_REC_STATE = 2,
    VMAR_ML_FFI_REC_ATTEMPT = 3,
    VMAR_ML_FFI_REC_METRICS = 4,
    VMAR_ML_FFI_REC_REGIME_CONFIG = 5,
    VMAR_ML_FFI_REC_REGIME_REPORT = 6,
    VMAR_ML_FFI_REC_FRONTIER_CONFIG = 7,
    VMAR_ML_FFI_REC_FRONTIER_REPORT = 8,
    VMAR_ML_FFI_REC_BASE_CONFIG = 9,
    VMAR_ML_FFI_REC_BASE_ENTRY = 10,
    VMAR_ML_FFI_REC_BASE_INFO = 11,
    VMAR_ML_FFI_REC_EVAL_CASE = 12,
    VMAR_ML_FFI_REC_EVAL_REPORT = 13
};

/* Call BEFORE mapping any struct in Python/R: the compiler-local record
 * sizes and pointer width are part of the handshake, not assumed. */
uint32_t vmar_ml_ffi_abi_version(void);
uint32_t vmar_ml_ffi_kernel_api_version(void);
uint64_t vmar_ml_ffi_features(void);
uint32_t vmar_ml_ffi_pointer_width(void);
uint64_t vmar_ml_ffi_record_size(uint32_t kind);
/* Returns a copied, NUL-terminated English message. Query with
 * buffer=NULL, capacity=0. required includes the terminator. */
int32_t vmar_ml_ffi_status_message(int32_t status, char *buffer,
                                    uint64_t capacity, uint64_t *required);

typedef struct vmar_ml_ffi_trace_config {
    uint32_t struct_size;
    uint32_t api_version;
    uint32_t theta_capture;
    uint32_t reserved;
    uint64_t parameter_count;
    uint64_t state_capacity;
    uint64_t attempt_capacity;
    uint64_t theta_stride;
    const char *run_id;
    const char *variable_id;
    const char *dataset_id;
    const char *source_engine;
    const char *source_revision;
    const char *loss_definition;
} vmar_ml_ffi_trace_config;

typedef struct vmar_ml_ffi_state {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t k;
    uint64_t present;
    uint64_t decision_tick;
    uint64_t theta_length;
    double learning_time;
    double observed_time;
    double loss;
    double gradient_norm;
    double eta;
    double integrator_step;
    double memory_norm;
} vmar_ml_ffi_state;

typedef struct vmar_ml_ffi_attempt {
    uint32_t struct_size;
    int32_t accepted;
    uint64_t proposal_id;
    uint64_t base_k;
    uint64_t attempts;
    uint64_t rejected;
    uint64_t field_evaluations;
    double requested_step;
    double effective_step;
} vmar_ml_ffi_attempt;

typedef struct vmar_ml_ffi_metrics {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t k;
    uint64_t available;
    double delta_loss;
    double theta_displacement;
    double energy_proxy;
    double relative_loss_reduction;
    double gradient_norm;
} vmar_ml_ffi_metrics;

typedef struct vmar_ml_ffi_regime_config {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t oscillation_window;
    double tol_delta;
    double tol_grad_low;
    double tol_displacement_low;
    double energy_alpha;
} vmar_ml_ffi_regime_config;

typedef struct vmar_ml_ffi_regime_report {
    uint32_t struct_size;
    int32_t label;
    int32_t quality;
    uint32_t reserved;
    uint64_t k;
    uint64_t metric_available;
    uint64_t oscillation_sign_changes;
    char profile_id[32];
    char rule_id[96];
} vmar_ml_ffi_regime_report;

typedef struct vmar_ml_ffi_frontier_config {
    uint32_t struct_size;
    int32_t energy_mode;
    double tol_delta;
    double tol_grad_low;
    double tol_grad_high;
    double tol_displacement_low;
    double energy_alpha;
    double energy_threshold;
    double energy_quantile;
} vmar_ml_ffi_frontier_config;

typedef struct vmar_ml_ffi_frontier_report {
    uint32_t struct_size;
    int32_t event;
    int32_t severity;
    int32_t energy_threshold_available;
    uint64_t k;
    uint64_t metric_available;
    double effective_energy_threshold;
    char rule_id[96];
} vmar_ml_ffi_frontier_report;

typedef struct vmar_ml_ffi_base_config {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t variable_capacity;
    const char *system_id;
    const char *description; /* NULL allowed */
} vmar_ml_ffi_base_config;

typedef struct vmar_ml_ffi_base_entry {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t trace_handle;
    const char *observed_base_id;
    const char *observed_source_id;
    const char *observed_units;
    const char *observed_clock_id;
    const char *learning_clock_id;
    const char *diagnostic_reference; /* NULL allowed */
} vmar_ml_ffi_base_entry;

typedef struct vmar_ml_ffi_base_info {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t parameter_count;
    uint64_t state_count;
    uint64_t attempt_count;
    uint64_t present_any;
    uint64_t present_all;
} vmar_ml_ffi_base_info;

typedef struct vmar_ml_ffi_eval_case {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t trace_handle;
    uint64_t seed;
    uint64_t attempt_budget;
    const char *architecture_id;
    const char *cohort_id;
    const char *split_id;
    const char *dynamics_mode;
    const char *integrator_id;
    const char *policy_id;
    const char *metric_source_id;
} vmar_ml_ffi_eval_case;

typedef struct vmar_ml_ffi_eval_report {
    uint32_t struct_size;
    int32_t comparability;
    int32_t equivalence;
    uint32_t reserved;
    uint64_t mismatch_reasons;
    uint64_t available;
    uint64_t baseline_n_valid;
    uint64_t candidate_n_valid;
    uint64_t baseline_observed_attempts;
    uint64_t candidate_observed_attempts;
    double baseline_final_loss;
    double candidate_final_loss;
    double descriptive_difference;
    double relative_difference;
} vmar_ml_ffi_eval_report;

/* All functions return a stable numeric status. 0 means successful API
 * execution, including NO_COMPARABLE outcomes. An error leaves the primary
 * output untouched. Handles use zero as invalid; no ownership transfer.
 * This v1 registry is single-threaded (no concurrent calls).
 */
int32_t vmar_ml_ffi_trace_create(const vmar_ml_ffi_trace_config *config,
                                 uint64_t *out_handle);
int32_t vmar_ml_ffi_trace_clone(uint64_t handle, uint64_t *out_handle);
int32_t vmar_ml_ffi_trace_release(uint64_t handle);
int32_t vmar_ml_ffi_trace_is_sealed(uint64_t handle, int32_t *out);
int32_t vmar_ml_ffi_trace_append_state(uint64_t handle,
                                       const vmar_ml_ffi_state *state,
                                       const double *theta);
int32_t vmar_ml_ffi_trace_append_attempt(uint64_t handle,
                                         const vmar_ml_ffi_attempt *attempt);
int32_t vmar_ml_ffi_trace_seal(uint64_t handle);
int32_t vmar_ml_ffi_trace_counts(uint64_t handle, uint64_t *states,
                                 uint64_t *attempts, uint64_t *parameters);
/* out_state is unchanged on error; required_theta may be written to indicate
 * the necessary caller buffer capacity. Missing theta requires 0 elements.
 * No borrowed native pointer survives this call.
 */
int32_t vmar_ml_ffi_trace_copy_state(uint64_t handle, uint64_t index,
                                     vmar_ml_ffi_state *out_state,
                                     double *theta, uint64_t theta_capacity,
                                     uint64_t *required_theta);
int32_t vmar_ml_ffi_trace_copy_attempt(uint64_t handle, uint64_t index,
                                       vmar_ml_ffi_attempt *out_attempt);

/* Query mode: buffer=NULL, capacity=0 writes required bytes INCLUDING NUL.
 * Copy mode: requires capacity>=required; on short buffer only required is
 * written. Key names follow trace_metadata() / M04 base view fields.
 */
int32_t vmar_ml_ffi_trace_copy_metadata(uint64_t handle, const char *key,
                                        char *buffer, uint64_t capacity,
                                        uint64_t *required);

int32_t vmar_ml_ffi_metrics_compute(uint64_t handle, uint64_t index,
                                    double alpha, vmar_ml_ffi_metrics *out);
int32_t vmar_ml_ffi_norm2(const double *values, uint64_t count,
                          double *out_norm);
int32_t vmar_ml_ffi_regime_config_legacy(vmar_ml_ffi_regime_config *out);
int32_t vmar_ml_ffi_regimes_classify(uint64_t handle, uint64_t index,
                                     const vmar_ml_ffi_regime_config *config,
                                     vmar_ml_ffi_regime_report *out);
int32_t vmar_ml_ffi_frontier_config_legacy(vmar_ml_ffi_frontier_config *out);
int32_t vmar_ml_ffi_frontiers_detect(uint64_t handle, uint64_t index,
                                     const vmar_ml_ffi_regime_config *regimes,
                                     const vmar_ml_ffi_frontier_config *config,
                                     vmar_ml_ffi_frontier_report *out);

int32_t vmar_ml_ffi_base_create(const vmar_ml_ffi_base_config *config,
                                uint64_t *out_handle);
int32_t vmar_ml_ffi_base_release(uint64_t handle);
int32_t vmar_ml_ffi_base_is_sealed(uint64_t handle, int32_t *out);
int32_t vmar_ml_ffi_base_add(uint64_t handle,
                             const vmar_ml_ffi_base_entry *entry);
int32_t vmar_ml_ffi_base_seal(uint64_t handle);
int32_t vmar_ml_ffi_base_count(uint64_t handle, uint64_t *out_count);
int32_t vmar_ml_ffi_base_find(uint64_t handle, const char *variable_id,
                              uint64_t *out_index);
int32_t vmar_ml_ffi_base_info_get(uint64_t handle, uint64_t index,
                                  vmar_ml_ffi_base_info *out);
int32_t vmar_ml_ffi_base_copy_field(uint64_t handle, uint64_t index,
                                    const char *key, char *buffer,
                                    uint64_t capacity, uint64_t *required);
int32_t vmar_ml_ffi_base_copy_metadata(uint64_t handle, const char *key,
                                       char *buffer, uint64_t capacity,
                                       uint64_t *required);

int32_t vmar_ml_ffi_evaluate_offline(const vmar_ml_ffi_eval_case *baseline,
                                     const vmar_ml_ffi_eval_case *candidate,
                                     vmar_ml_ffi_eval_report *out);

#ifdef __cplusplus
}
#endif
#endif
