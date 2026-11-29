/* An executable consumer example for the existing F3 public C23 API.
 * This is an observational comparison, NOT a policy optimizer.
 * Build from the vMAR.ML root using `make build/example_evaluate_frozen`.
 */
#include "vmar_ml/evaluation.h"

#include <stdio.h>

static vmar_ml_status make_run(const char *run_id, double initial_loss,
                               double final_loss, vmar_ml_trace **out) {
    vmar_ml_trace_config c = {
        .struct_size = sizeof(c), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 2, .attempt_capacity = 1,
        .theta_capture = VMAR_ML_THETA_NONE,
        .run_id = run_id, .variable_id = "y",
        .dataset_id = "demo-frozen-v1", .source_engine = "offline-demo",
        .source_revision = "F3-closure-demo-v1", .loss_definition = "mse"
    };
    vmar_ml_trace *t = NULL;
    vmar_ml_status s = vmar_ml_trace_create(&c, &t);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_state_input first = {
        .struct_size = sizeof(first), .k = 0,
        .present = VMAR_ML_HAS_LOSS, .loss = initial_loss
    };
    vmar_ml_attempt_summary attempt = {
        .struct_size = sizeof(attempt), .proposal_id = 1, .base_k = 0,
        .attempts = 1, .accepted = 1,
        .requested_step = .1, .effective_step = .1
    };
    vmar_ml_state_input last = {
        .struct_size = sizeof(last), .k = 1,
        .present = VMAR_ML_HAS_LOSS, .loss = final_loss
    };
    s = vmar_ml_trace_append_state(t, &first);
    if (s == VMAR_ML_OK) s = vmar_ml_trace_append_attempt(t, &attempt);
    if (s == VMAR_ML_OK) s = vmar_ml_trace_append_state(t, &last);
    if (s == VMAR_ML_OK) s = vmar_ml_trace_seal(t);
    if (s != VMAR_ML_OK) {
        vmar_ml_trace_free(t);
        return s;
    }
    *out = t;
    return VMAR_ML_OK;
}

static vmar_ml_eval_case describe(const vmar_ml_trace *trace,
                                   const char *policy) {
    return (vmar_ml_eval_case) {
        .struct_size = sizeof(vmar_ml_eval_case), .trace = trace,
        .architecture_id = "demo-1", .cohort_id = "cohort-demo",
        .split_id = "test", .dynamics_mode = "frozen",
        .integrator_id = "fixed", .policy_id = policy,
        .metric_source_id = "recorded-loss", .seed = 41,
        .attempt_budget = 2
    };
}

int main(void) {
    vmar_ml_trace *baseline_trace = NULL;
    vmar_ml_trace *candidate_trace = NULL;
    vmar_ml_status s = make_run("baseline-fixed", 1.0, .8, &baseline_trace);
    if (s == VMAR_ML_OK)
        s = make_run("candidate-frozen", 1.0, .6, &candidate_trace);
    if (s != VMAR_ML_OK) goto cleanup;

    vmar_ml_eval_case baseline = describe(baseline_trace, "fixed");
    vmar_ml_eval_case candidate = describe(candidate_trace, "observed");
    vmar_ml_eval_report report = { .struct_size = sizeof(report) };
    s = vmar_ml_evaluate_offline(&baseline, &candidate, &report);
    if (s != VMAR_ML_OK) goto cleanup;
    if (report.comparability != VMAR_ML_EVAL_COMPARABLE ||
        (report.available & (VMAR_ML_EVAL_HAS_DESCRIPTIVE_DIFFERENCE |
                             VMAR_ML_EVAL_HAS_RELATIVE_DIFFERENCE)) !=
                            (VMAR_ML_EVAL_HAS_DESCRIPTIVE_DIFFERENCE |
                             VMAR_ML_EVAL_HAS_RELATIVE_DIFFERENCE)) {
        s = VMAR_ML_ERR_STATE;
        goto cleanup;
    }
    /* Report pointers are borrowed. Read them before freeing either trace. */
    printf("baseline=%s candidate=%s comparable=%d "
           "difference=%.2f relative=%.2f equivalence_tested=%d\n",
           report.baseline_id, report.candidate_id,
           (int)report.comparability, report.descriptive_difference,
           report.relative_difference,
           (int)report.equivalence);

cleanup:
    if (s != VMAR_ML_OK)
        fprintf(stderr, "vMAR.ML example error: %s\n",
                vmar_ml_status_string(s));
    vmar_ml_trace_free(candidate_trace);
    vmar_ml_trace_free(baseline_trace);
    return s == VMAR_ML_OK ? 0 : 1;
}
