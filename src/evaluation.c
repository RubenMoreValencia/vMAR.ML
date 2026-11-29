#include "vmar_ml/evaluation.h"

#include <math.h>
#include <string.h>

static int present_name(const char *s) { return s && *s; }

static int different(const char *a, const char *b) {
    return strcmp(a, b) != 0;
}

/* Sum physical attempts (rather than count proposal summaries); a rejected
 * backtracking attempt belongs to its proposal's original budget. */
static vmar_ml_status observe(const vmar_ml_eval_case *c,
                              size_t *observed, size_t *valid,
                              int *has_final, double *final_loss) {
    *observed = 0;
    *valid = 0;
    *has_final = 0;
    *final_loss = 0;
    size_t n = vmar_ml_trace_attempt_count(c->trace);
    for (size_t i = 0; i < n; ++i) {
        vmar_ml_attempt_summary a = { .struct_size = sizeof(a) };
        vmar_ml_status status = vmar_ml_trace_get_attempt(c->trace, i, &a);
        if (status != VMAR_ML_OK) return status;
        if (a.attempts > c->attempt_budget - *observed)
            return VMAR_ML_ERR_ARGUMENT; /* inconsistent stated budget */
        *observed += a.attempts;
    }
    n = vmar_ml_trace_state_count(c->trace);
    for (size_t i = 0; i < n; ++i) {
        vmar_ml_state_view s = { .struct_size = sizeof(s) };
        vmar_ml_status status = vmar_ml_trace_get_state(c->trace, i, &s);
        if (status != VMAR_ML_OK) return status;
        if (s.present & VMAR_ML_HAS_LOSS) {
            ++*valid;
            if (i == n-1) {
                *has_final = 1;
                *final_loss = s.loss;
            }
        }
    }
    return VMAR_ML_OK;
}

static vmar_ml_status validate_case(const vmar_ml_eval_case *c) {
    if (c->struct_size != sizeof(*c)) return VMAR_ML_ERR_ABI;
    if (!c->trace || !present_name(c->architecture_id) ||
        !present_name(c->cohort_id) || !present_name(c->split_id) ||
        !present_name(c->dynamics_mode) || !present_name(c->integrator_id) ||
        !present_name(c->policy_id) || !present_name(c->metric_source_id) ||
        !c->attempt_budget) return VMAR_ML_ERR_ARGUMENT;
    if (!vmar_ml_trace_is_sealed(c->trace)) return VMAR_ML_ERR_STATE;
    if (!present_name(vmar_ml_trace_metadata(c->trace, "run_id")) ||
        !present_name(vmar_ml_trace_metadata(c->trace, "dataset_id")) ||
        !present_name(vmar_ml_trace_metadata(c->trace, "loss_definition")))
        return VMAR_ML_ERR_STATE;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_evaluate_offline(const vmar_ml_eval_case *baseline,
                                       const vmar_ml_eval_case *candidate,
                                       vmar_ml_eval_report *out) {
    if (!baseline || !candidate || !out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    vmar_ml_status status = validate_case(baseline);
    if (status != VMAR_ML_OK) return status;
    status = validate_case(candidate);
    if (status != VMAR_ML_OK) return status;

    /* First establish comparability, independently of final loss values. */
    uint64_t why = 0;
#define MISMATCH(test, bit) do { if (test) why |= (bit); } while (0)
    MISMATCH(different(vmar_ml_trace_metadata(baseline->trace, "dataset_id"),
                       vmar_ml_trace_metadata(candidate->trace, "dataset_id")),
             VMAR_ML_EVAL_DIFFERENT_DATASET);
    MISMATCH(different(vmar_ml_trace_metadata(baseline->trace, "variable_id"),
                       vmar_ml_trace_metadata(candidate->trace, "variable_id")),
             VMAR_ML_EVAL_DIFFERENT_VARIABLE);
    MISMATCH(vmar_ml_trace_parameter_count(baseline->trace) !=
             vmar_ml_trace_parameter_count(candidate->trace),
             VMAR_ML_EVAL_DIFFERENT_DIMENSION);
    MISMATCH(different(baseline->architecture_id, candidate->architecture_id),
             VMAR_ML_EVAL_DIFFERENT_ARCHITECTURE);
    MISMATCH(different(vmar_ml_trace_metadata(baseline->trace, "loss_definition"),
                       vmar_ml_trace_metadata(candidate->trace, "loss_definition")),
             VMAR_ML_EVAL_DIFFERENT_LOSS);
    MISMATCH(different(baseline->cohort_id, candidate->cohort_id),
             VMAR_ML_EVAL_DIFFERENT_COHORT);
    MISMATCH(different(baseline->split_id, candidate->split_id),
             VMAR_ML_EVAL_DIFFERENT_SPLIT);
    MISMATCH(different(baseline->dynamics_mode, candidate->dynamics_mode),
             VMAR_ML_EVAL_DIFFERENT_DYNAMICS);
    MISMATCH(different(baseline->integrator_id, candidate->integrator_id),
             VMAR_ML_EVAL_DIFFERENT_INTEGRATOR);
    MISMATCH(baseline->attempt_budget != candidate->attempt_budget,
             VMAR_ML_EVAL_DIFFERENT_BUDGET);
    MISMATCH(different(baseline->metric_source_id, candidate->metric_source_id),
             VMAR_ML_EVAL_DIFFERENT_METRIC_SOURCE);
    MISMATCH(baseline->seed != candidate->seed,
             VMAR_ML_EVAL_DIFFERENT_SEED);
    MISMATCH(baseline->trace == candidate->trace ||
             !different(vmar_ml_trace_metadata(baseline->trace, "run_id"),
                        vmar_ml_trace_metadata(candidate->trace, "run_id")),
             VMAR_ML_EVAL_SAME_RUN);
#undef MISMATCH

    vmar_ml_eval_report next = { .struct_size = sizeof(next) };
    next.baseline_id = vmar_ml_trace_metadata(baseline->trace, "run_id");
    next.candidate_id = vmar_ml_trace_metadata(candidate->trace, "run_id");
    next.cohort_id = baseline->cohort_id;
    next.split_id = baseline->split_id;
    next.score_config = "strict_paired_final_loss_v1";
    next.mismatch_reasons = why;
    next.comparability = why ? VMAR_ML_EVAL_NO_COMPARABLE :
                                VMAR_ML_EVAL_COMPARABLE;
    int has_baseline = 0, has_candidate = 0;
    status = observe(baseline, &next.baseline_observed_attempts,
                     &next.baseline_n_valid, &has_baseline,
                     &next.baseline_final_loss);
    if (status != VMAR_ML_OK) return status;
    status = observe(candidate, &next.candidate_observed_attempts,
                     &next.candidate_n_valid, &has_candidate,
                     &next.candidate_final_loss);
    if (status != VMAR_ML_OK) return status;
    if (has_baseline) next.available |= VMAR_ML_EVAL_HAS_BASELINE_FINAL;
    if (has_candidate) next.available |= VMAR_ML_EVAL_HAS_CANDIDATE_FINAL;

    if (!why) {
        if (!has_baseline || !has_candidate)
            next.comparability = VMAR_ML_EVAL_INSUFFICIENT_DATA;
        else {
            double diff = next.baseline_final_loss - next.candidate_final_loss;
            if (!isfinite(diff)) return VMAR_ML_ERR_NUMERIC;
            next.descriptive_difference = diff;
            next.available |= VMAR_ML_EVAL_HAS_DESCRIPTIVE_DIFFERENCE;
            if (next.baseline_final_loss != 0) {
                double relative = diff / fabs(next.baseline_final_loss);
                if (!isfinite(relative)) return VMAR_ML_ERR_NUMERIC;
                next.relative_difference = relative;
                next.available |= VMAR_ML_EVAL_HAS_RELATIVE_DIFFERENCE;
            }
        }
    }
    *out = next;
    return VMAR_ML_OK;
}
