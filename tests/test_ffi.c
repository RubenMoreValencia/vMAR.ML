#include "vmar_ml/ffi.h"
#include "vmar_ml/version.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: FFI CHECK failed: %s\n", __FILE__, __LINE__, #x); \
    return 1; \
} } while (0)

static int32_t frozen(const char *id, const char *dataset,
                      double last_loss, uint64_t *out) {
    vmar_ml_ffi_trace_config c = {
        .struct_size = sizeof(c), .api_version = VMAR_ML_API_VERSION,
        .theta_capture = 1, .parameter_count = 2,
        .state_capacity = 2, .attempt_capacity = 1,
        .run_id = id, .variable_id = "variable-y", .dataset_id = dataset,
        .source_engine = "fixture", .source_revision = "F4.1",
        .loss_definition = "mse"
    };
    uint64_t h = 0;
    int32_t s = vmar_ml_ffi_trace_create(&c, &h);
    if (s != 0) return s;
    const double initial_theta[2] = {0, 0};
    const double final_theta[2] = {.3, .4};
    vmar_ml_ffi_state state = {
        .struct_size = sizeof(state), .present = 1 | 2 | 32 | 256,
        .theta_length = 2, .gradient_norm = .5, .loss = 1.0
    };
    s = vmar_ml_ffi_trace_append_state(h, &state, initial_theta);
    vmar_ml_ffi_attempt attempt = {
        .struct_size = sizeof(attempt), .proposal_id = 1,
        .attempts = 1, .accepted = 1,
        .requested_step = .1, .effective_step = .1
    };
    if (s == 0) s = vmar_ml_ffi_trace_append_attempt(h, &attempt);
    state.k = 1;
    state.learning_time = .1;
    state.gradient_norm = .1;
    state.loss = last_loss;
    if (s == 0) s = vmar_ml_ffi_trace_append_state(h, &state, final_theta);
    if (s == 0) s = vmar_ml_ffi_trace_seal(h);
    if (s != 0) vmar_ml_ffi_trace_release(h);
    else *out = h;
    return s;
}

static vmar_ml_ffi_eval_case case_for(uint64_t handle) {
    return (vmar_ml_ffi_eval_case) {
        .struct_size = sizeof(vmar_ml_ffi_eval_case),
        .trace_handle = handle, .seed = 41, .attempt_budget = 2,
        .architecture_id = "mlp-2", .cohort_id = "cohort-a",
        .split_id = "test", .dynamics_mode = "local",
        .integrator_id = "fixed", .policy_id = "fixed",
        .metric_source_id = "observed-loss"
    };
}

static int test_handshake_trace_metrics(void) {
    CHECK(vmar_ml_ffi_abi_version() == VMAR_ML_FFI_ABI_VERSION);
    CHECK(vmar_ml_ffi_kernel_api_version() == VMAR_ML_API_VERSION);
    CHECK(vmar_ml_ffi_pointer_width() == sizeof(void *));
    CHECK(vmar_ml_ffi_features() == 31);
    CHECK(vmar_ml_ffi_record_size(VMAR_ML_FFI_REC_TRACE_CONFIG) ==
          sizeof(vmar_ml_ffi_trace_config));
    CHECK(vmar_ml_ffi_record_size(VMAR_ML_FFI_REC_STATE) ==
          sizeof(vmar_ml_ffi_state));
    CHECK(vmar_ml_ffi_record_size(VMAR_ML_FFI_REC_METRICS) ==
          sizeof(vmar_ml_ffi_metrics));
    CHECK(vmar_ml_ffi_record_size(VMAR_ML_FFI_REC_EVAL_REPORT) ==
          sizeof(vmar_ml_ffi_eval_report));
    CHECK(vmar_ml_ffi_record_size(999) == 0);

    uint64_t msg_bytes = 0;
    char status_message[64] = "untouched";
    CHECK(vmar_ml_ffi_status_message(VMAR_ML_FFI_ERR_HANDLE, NULL, 0,
                                      &msg_bytes) == 0);
    CHECK(msg_bytes == strlen("invalid or stale FFI handle") + 1);
    CHECK(vmar_ml_ffi_status_message(VMAR_ML_FFI_ERR_HANDLE,
                                      status_message, 2, &msg_bytes) ==
          VMAR_ML_FFI_ERR_BUFFER);
    CHECK(!strcmp(status_message, "untouched"));
    CHECK(vmar_ml_ffi_status_message(VMAR_ML_FFI_ERR_HANDLE,
                                      status_message, sizeof(status_message),
                                      &msg_bytes) == 0);
    CHECK(!strcmp(status_message, "invalid or stale FFI handle"));

    vmar_ml_ffi_trace_config invalid = {
        .struct_size = sizeof(invalid), .api_version = VMAR_ML_API_VERSION + 1,
        .parameter_count = 1, .state_capacity = 1,
        .run_id = "bad", .variable_id = "y", .dataset_id = "d",
        .source_engine = "x", .source_revision = "x",
        .loss_definition = "mse"
    };
    uint64_t unchanged = UINT64_C(123456);
    CHECK(vmar_ml_ffi_trace_create(&invalid, &unchanged) == 9);
    CHECK(unchanged == 123456);
    invalid.api_version = VMAR_ML_API_VERSION;
    invalid.struct_size = 0;
    CHECK(vmar_ml_ffi_trace_create(&invalid, &unchanged) == 9);
    CHECK(unchanged == 123456);

    uint64_t handle = 0;
    CHECK(frozen("run-b", "dataset-a", .8, &handle) == 0);
    CHECK(handle != 0);
    uint64_t states = 0, attempts = 0, parameters = 0;
    CHECK(vmar_ml_ffi_trace_counts(handle, &states, &attempts, &parameters) == 0);
    CHECK(states == 2 && attempts == 1 && parameters == 2);

    uint64_t required = 777;
    char name[64] = "sentinel";
    CHECK(vmar_ml_ffi_trace_copy_metadata(handle, "run_id", NULL, 0,
                                          &required) == 0);
    CHECK(required == 6); /* run-b + NUL */
    CHECK(vmar_ml_ffi_trace_copy_metadata(handle, "run_id", name, 3,
                                          &required) == VMAR_ML_FFI_ERR_BUFFER);
    CHECK(!strcmp(name, "sentinel") && required == 6);
    CHECK(vmar_ml_ffi_trace_copy_metadata(handle, "run_id", name,
                                          sizeof(name), &required) == 0);
    CHECK(!strcmp(name, "run-b"));
    CHECK(vmar_ml_ffi_trace_copy_metadata(handle, "unknown", NULL, 0,
                                          &required) == 11);

    vmar_ml_ffi_state state = { .struct_size = sizeof(state), .k = 777 };
    double theta[2] = {-9, -9};
    CHECK(vmar_ml_ffi_trace_copy_state(handle, 1, &state, theta, 1,
                                       &required) == VMAR_ML_FFI_ERR_BUFFER);
    CHECK(required == 2 && state.k == 777 && theta[0] == -9);
    CHECK(vmar_ml_ffi_trace_copy_state(handle, 1, &state, theta, 2,
                                       &required) == 0);
    CHECK(state.k == 1 && state.theta_length == 2);
    CHECK(state.present & 256);
    CHECK(fabs(theta[0]-.3) < 1e-14 && fabs(theta[1]-.4) < 1e-14);
    CHECK(vmar_ml_ffi_trace_copy_state(handle, 99, &state, theta, 2,
                                       &required) == 2);

    vmar_ml_ffi_attempt attempt = { .struct_size = sizeof(attempt) };
    CHECK(vmar_ml_ffi_trace_copy_attempt(handle, 0, &attempt) == 0);
    CHECK(attempt.accepted == 1 && attempt.proposal_id == 1);
    vmar_ml_ffi_metrics m = { .struct_size = sizeof(m) };
    CHECK(vmar_ml_ffi_metrics_compute(handle, 1, .1, &m) == 0);
    CHECK((m.available & 31) == 31);
    CHECK(fabs(m.delta_loss+.2) < 1e-13);
    CHECK(fabs(m.theta_displacement-.5) < 1e-13);
    CHECK(fabs(m.relative_loss_reduction-.2) < 1e-13);
    const double vector[2] = {3, 4};
    double norm = 0;
    CHECK(vmar_ml_ffi_norm2(vector, 2, &norm) == 0);
    CHECK(fabs(norm - 5.0) < 1e-13);

    vmar_ml_ffi_regime_config rc = { .struct_size = sizeof(rc) };
    vmar_ml_ffi_regime_report rr = { .struct_size = sizeof(rr) };
    CHECK(vmar_ml_ffi_regime_config_legacy(&rc) == 0);
    CHECK(vmar_ml_ffi_regimes_classify(handle, 0, &rc, &rr) == 0);
    CHECK(rr.label == 1 && !strcmp(rr.profile_id, "legacy_r_0_1_0"));
    CHECK(!strcmp(rr.rule_id, "inicio_no_diagnosticable"));
    CHECK(vmar_ml_ffi_regimes_classify(handle, 1, &rc, &rr) == 0);
    CHECK(rr.label == 2 && !strcmp(rr.rule_id, "descenso_dirigido"));
    vmar_ml_ffi_frontier_config fc = { .struct_size = sizeof(fc) };
    vmar_ml_ffi_frontier_report fr = { .struct_size = sizeof(fr) };
    CHECK(vmar_ml_ffi_frontier_config_legacy(&fc) == 0);
    CHECK(vmar_ml_ffi_frontiers_detect(handle, 0, &rc, &fc, &fr) == 0);
    CHECK(fr.event == 1 && !strcmp(fr.rule_id, "inicio_no_diagnosticable"));

    uint64_t cloned = 0;
    int32_t sealed = 0;
    CHECK(vmar_ml_ffi_trace_is_sealed(handle, &sealed) == 0 && sealed == 1);
    CHECK(vmar_ml_ffi_trace_clone(handle, &cloned) == 0);
    CHECK(cloned && cloned != handle);

    CHECK(vmar_ml_ffi_trace_release(handle) == 0);
    CHECK(vmar_ml_ffi_trace_release(handle) == VMAR_ML_FFI_ERR_HANDLE);
    CHECK(vmar_ml_ffi_trace_counts(handle, &states, &attempts,
                                   &parameters) == VMAR_ML_FFI_ERR_HANDLE);
    CHECK(vmar_ml_ffi_trace_counts(cloned, &states, &attempts,
                                   &parameters) == 0);
    CHECK(states == 2 && attempts == 1);
    CHECK(vmar_ml_ffi_trace_release(cloned) == 0);
    uint64_t replacement = 0;
    CHECK(frozen("run-c", "dataset-a", .6, &replacement) == 0);
    CHECK(replacement != handle);
    CHECK(vmar_ml_ffi_trace_release(handle) == VMAR_ML_FFI_ERR_HANDLE);
    CHECK(vmar_ml_ffi_trace_release(replacement) == 0);
    return 0;
}

static int test_base_evaluation_and_atomicity(void) {
    uint64_t baseline = 0, candidate = 0;
    CHECK(frozen("baseline", "dataset-a", .8, &baseline) == 0);
    CHECK(frozen("candidate", "dataset-a", .6, &candidate) == 0);
    vmar_ml_ffi_eval_case b = case_for(baseline);
    vmar_ml_ffi_eval_case c = case_for(candidate);
    c.policy_id = "observed";
    vmar_ml_ffi_eval_report result = { .struct_size = sizeof(result) };
    CHECK(vmar_ml_ffi_evaluate_offline(&b, &c, &result) == 0);
    CHECK(result.comparability == 0 && result.equivalence == 0);
    CHECK(result.available == 15 && result.mismatch_reasons == 0);
    CHECK(fabs(result.descriptive_difference-.2) < 1e-14);
    CHECK(fabs(result.relative_difference-.25) < 1e-14);
    c.seed = 42;
    CHECK(vmar_ml_ffi_evaluate_offline(&b, &c, &result) == 0);
    CHECK(result.comparability == 1 && result.mismatch_reasons == 2048);
    CHECK(result.available == 3 && result.descriptive_difference == 0);

    vmar_ml_ffi_base_config bc = {
        .struct_size = sizeof(bc), .variable_capacity = 1,
        .system_id = "BO-PIURA", .description = "frozen"
    };
    uint64_t base = 0;
    CHECK(vmar_ml_ffi_base_create(&bc, &base) == 0);
    int32_t sealed = -1;
    CHECK(vmar_ml_ffi_base_is_sealed(base, &sealed) == 0 && sealed == 0);
    CHECK(vmar_ml_ffi_trace_release(base) == VMAR_ML_FFI_ERR_HANDLE);
    vmar_ml_ffi_base_entry entry = {
        .struct_size = sizeof(entry), .trace_handle = baseline,
        .observed_base_id = "BO-PIURA", .observed_source_id = "sensor",
        .observed_units = "C", .observed_clock_id = "seconds",
        .learning_clock_id = "k"
    };
    CHECK(vmar_ml_ffi_base_add(base, &entry) == 0);
    CHECK(vmar_ml_ffi_base_add(base, &entry) == 10); /* duplicate */
    CHECK(vmar_ml_ffi_trace_release(baseline) == 0);
    uint64_t count = 0;
    CHECK(vmar_ml_ffi_base_count(base, &count) == 0 && count == 1);
    uint64_t index = 999;
    CHECK(vmar_ml_ffi_base_find(base, "variable-y", &index) == 0 && index == 0);
    CHECK(vmar_ml_ffi_base_find(base, "unknown", &index) == 11 && index == 0);
    vmar_ml_ffi_base_info info = { .struct_size = sizeof(info) };
    CHECK(vmar_ml_ffi_base_info_get(base, 0, &info) == 0);
    CHECK(info.parameter_count == 2 && info.state_count == 2);
    CHECK(info.present_all & 256);
    char label[64] = {0};
    uint64_t required = 0;
    CHECK(vmar_ml_ffi_base_copy_field(base, 0, "observed_units", label,
                                      sizeof(label), &required) == 0);
    CHECK(!strcmp(label, "C") && required == 2);
    CHECK(vmar_ml_ffi_base_copy_field(base, 0, "run_id", label,
                                      sizeof(label), &required) == 0);
    CHECK(!strcmp(label, "baseline"));
    CHECK(vmar_ml_ffi_base_copy_metadata(base, "system_id", label,
                                         sizeof(label), &required) == 0);
    CHECK(!strcmp(label, "BO-PIURA"));
    CHECK(vmar_ml_ffi_base_copy_field(base, 0, "diagnostic_reference",
                                      NULL, 0, &required) == 11);
    CHECK(vmar_ml_ffi_base_seal(base) == 0);
    CHECK(vmar_ml_ffi_base_is_sealed(base, &sealed) == 0 && sealed == 1);

    result.baseline_n_valid = 777;
    CHECK(vmar_ml_ffi_evaluate_offline(&b, &c, &result) ==
          VMAR_ML_FFI_ERR_HANDLE);
    CHECK(result.baseline_n_valid == 777);
    CHECK(vmar_ml_ffi_base_release(base) == 0);
    CHECK(vmar_ml_ffi_base_release(base) == VMAR_ML_FFI_ERR_HANDLE);
    CHECK(vmar_ml_ffi_trace_release(candidate) == 0);
    return 0;
}

static int test_missingness_is_not_zero(void) {
    vmar_ml_ffi_trace_config cfg = {
        .struct_size = sizeof(cfg), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 1,
        .run_id = "zero-channel", .variable_id = "a", .dataset_id = "d",
        .source_engine = "fixture", .source_revision = "F4.1",
        .loss_definition = "mse"
    };
    vmar_ml_ffi_state in = {
        .struct_size = sizeof(in), .present = 1, .loss = 0.0
    };
    uint64_t zero = 0, missing = 0, need = 999;
    vmar_ml_ffi_state out = { .struct_size = sizeof(out) };
    CHECK(vmar_ml_ffi_trace_create(&cfg, &zero) == 0);
    CHECK(vmar_ml_ffi_trace_append_state(zero, &in, NULL) == 0);
    CHECK(vmar_ml_ffi_trace_seal(zero) == 0);
    CHECK(vmar_ml_ffi_trace_copy_state(zero, 0, &out, NULL, 0, &need) == 0);
    CHECK((out.present & 1) == 1 && out.loss == 0.0 && need == 0);
    CHECK(vmar_ml_ffi_trace_release(zero) == 0);

    cfg.run_id = "missing-channel";
    in.present = 0;
    CHECK(vmar_ml_ffi_trace_create(&cfg, &missing) == 0);
    CHECK(vmar_ml_ffi_trace_append_state(missing, &in, NULL) == 0);
    CHECK(vmar_ml_ffi_trace_seal(missing) == 0);
    CHECK(vmar_ml_ffi_trace_copy_state(missing, 0, &out, NULL, 0, &need) == 0);
    CHECK((out.present & 1) == 0 && need == 0);
    CHECK(vmar_ml_ffi_trace_release(missing) == 0);
    return 0;
}

int main(void) {
    if (test_handshake_trace_metrics() ||
        test_base_evaluation_and_atomicity() ||
        test_missingness_is_not_zero())
        return 1;
    puts("test_ffi PASS");
    return 0;
}
