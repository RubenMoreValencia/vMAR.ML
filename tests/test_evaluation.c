#include "m05_fixture.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #x); \
    return 1; \
} } while (0)

static int main_gates(void) {
    const double bl[3] = {1.0, .85, .75};
    const double ca[3] = {.95, .72, .60};
    vmar_ml_trace *b = m05_make_trace("baseline-fixed", "data_A", "mse", 2, bl, 0);
    vmar_ml_trace *c = m05_make_trace("candidate-observed", "data_A", "mse", 2, ca, 0);
    vmar_ml_trace *other = m05_make_trace("candidate-other", "data_B", "mse", 2, ca, 0);
    vmar_ml_trace *missing = m05_make_trace("candidate-missing", "data_A", "mse", 2, ca, 1);
    vmar_ml_trace *different_loss = m05_make_trace("candidate-loss", "data_A", "mae", 2, ca, 0);
    vmar_ml_trace *different_dim = m05_make_trace("candidate-p3", "data_A", "mse", 3, ca, 0);
    const double zero[3] = {1.0, .1, 0};
    const double neg[3] = {.8, .2, -.2};
    vmar_ml_trace *zero_baseline = m05_make_trace("baseline-zero", "data_A", "mse", 2, zero, 0);
    vmar_ml_trace *negative = m05_make_trace("candidate-negative", "data_A", "mse", 2, neg, 0);
    CHECK(b && c && other && missing && different_loss && different_dim);
    CHECK(zero_baseline && negative);

    vmar_ml_eval_case base = m05_case(b);
    vmar_ml_eval_case candidate = m05_case(c);
    candidate.policy_id = "observed";
    vmar_ml_eval_report r = { .struct_size = sizeof(r) };
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.comparability == VMAR_ML_EVAL_COMPARABLE);
    CHECK(r.equivalence == VMAR_ML_EVAL_EQUIVALENCE_NOT_TESTED);
    CHECK(r.mismatch_reasons == 0);
    CHECK(r.available == 15);
    CHECK(!strcmp(r.baseline_id, "baseline-fixed"));
    CHECK(!strcmp(r.candidate_id, "candidate-observed"));
    CHECK(!strcmp(r.score_config, "strict_paired_final_loss_v1"));
    CHECK(!strcmp(r.cohort_id, "cohort-a"));
    CHECK(!strcmp(r.split_id, "test"));
    CHECK(r.baseline_n_valid == 3 && r.candidate_n_valid == 3);
    CHECK(r.baseline_observed_attempts == 2 && r.candidate_observed_attempts == 2);
    CHECK(fabs(r.baseline_final_loss-.75) < 1e-14);
    CHECK(fabs(r.candidate_final_loss-.6) < 1e-14);
    CHECK(fabs(r.descriptive_difference-.15) < 1e-14);
    CHECK(fabs(r.relative_difference-.2) < 1e-14);

    candidate.trace = other;
    candidate.attempt_budget = 4;
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.comparability == VMAR_ML_EVAL_NO_COMPARABLE);
    CHECK(r.mismatch_reasons == (VMAR_ML_EVAL_DIFFERENT_DATASET |
                                 VMAR_ML_EVAL_DIFFERENT_BUDGET));
    CHECK(r.available == 3 && r.descriptive_difference == 0);

    candidate = m05_case(c);
    candidate.split_id = "validation";
    candidate.seed = 42;
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.mismatch_reasons == (VMAR_ML_EVAL_DIFFERENT_SPLIT |
                                 VMAR_ML_EVAL_DIFFERENT_SEED));
    CHECK(r.available == 3);

    candidate = m05_case(missing);
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.comparability == VMAR_ML_EVAL_INSUFFICIENT_DATA);
    CHECK(r.mismatch_reasons == 0 && r.available == 1);
    CHECK(r.baseline_n_valid == 3 && r.candidate_n_valid == 2);
    CHECK(r.candidate_final_loss == 0 && r.descriptive_difference == 0);

    candidate = m05_case(b);
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.comparability == VMAR_ML_EVAL_NO_COMPARABLE);
    CHECK(r.mismatch_reasons == VMAR_ML_EVAL_SAME_RUN && r.available == 3);

    candidate = m05_case(different_loss);
    candidate.architecture_id = "cnn";
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.mismatch_reasons == (VMAR_ML_EVAL_DIFFERENT_LOSS |
                                 VMAR_ML_EVAL_DIFFERENT_ARCHITECTURE));

    candidate = m05_case(different_dim);
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.mismatch_reasons == VMAR_ML_EVAL_DIFFERENT_DIMENSION);

    /* Audit all remaining metadata gates independently of numeric scores. */
    candidate = m05_case(c);
    candidate.cohort_id = "cohort-b";
    candidate.dynamics_mode = "recursive";
    candidate.integrator_id = "rk-adaptive";
    candidate.metric_source_id = "estimated-loss";
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.mismatch_reasons == (VMAR_ML_EVAL_DIFFERENT_COHORT |
                                 VMAR_ML_EVAL_DIFFERENT_DYNAMICS |
                                 VMAR_ML_EVAL_DIFFERENT_INTEGRATOR |
                                 VMAR_ML_EVAL_DIFFERENT_METRIC_SOURCE));
    CHECK(r.comparability == VMAR_ML_EVAL_NO_COMPARABLE);
    CHECK(r.available == 3);

    base = m05_case(zero_baseline);
    candidate = m05_case(negative);
    CHECK(vmar_ml_evaluate_offline(&base, &candidate, &r) == VMAR_ML_OK);
    CHECK(r.comparability == VMAR_ML_EVAL_COMPARABLE);
    CHECK(r.available == 7); /* relative comparison unavailable at Lb=0 */
    CHECK(fabs(r.descriptive_difference-.2) < 1e-14);
    CHECK(r.relative_difference == 0);

    vmar_ml_trace_free(b);
    vmar_ml_trace_free(c);
    vmar_ml_trace_free(other);
    vmar_ml_trace_free(missing);
    vmar_ml_trace_free(different_loss);
    vmar_ml_trace_free(different_dim);
    vmar_ml_trace_free(zero_baseline);
    vmar_ml_trace_free(negative);
    return 0;
}

static int invalid_and_atomic(void) {
    const double losses[3] = {1.0, .75, .5};
    vmar_ml_trace *a = m05_make_trace("a", "data", "mse", 1, losses, 0);
    vmar_ml_trace *b = m05_make_trace("b", "data", "mse", 1, losses, 0);
    CHECK(a && b);
    vmar_ml_eval_case ca = m05_case(a), cb = m05_case(b);
    vmar_ml_eval_report report = { .struct_size = sizeof(report) };
    report.baseline_n_valid = 777;
    CHECK(vmar_ml_evaluate_offline(NULL, &cb, &report) == VMAR_ML_ERR_ARGUMENT);
    CHECK(report.baseline_n_valid == 777);
    ca.struct_size = 0;
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ABI);
    CHECK(report.baseline_n_valid == 777);
    ca.struct_size = sizeof(ca);
    report.struct_size = 0;
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ABI);
    CHECK(report.baseline_n_valid == 777);
    report.struct_size = sizeof(report);
    ca.architecture_id = NULL;
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ARGUMENT);
    CHECK(report.baseline_n_valid == 777);
    ca = m05_case(a);
    cb = m05_case(b);
    const char *missing_fields[] = { NULL, "" };
    for (size_t i = 0; i < 2; ++i) {
        ca.policy_id = missing_fields[i];
        CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ARGUMENT);
        CHECK(report.baseline_n_valid == 777);
    }
    ca = m05_case(a);
    ca.attempt_budget = 1; /* 2 physically recorded attempts */
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ARGUMENT);
    CHECK(report.baseline_n_valid == 777);
    ca = m05_case(a);
    cb.attempt_budget = 0;
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_ARGUMENT);
    CHECK(report.baseline_n_valid == 777);
    cb = m05_case(b);
    vmar_ml_trace_config cfg = {
        .struct_size = sizeof(cfg), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 1,
        .theta_capture = VMAR_ML_THETA_NONE,
        .run_id = "unsealed", .variable_id = "temperatura",
        .dataset_id = "data", .source_engine = "test",
        .source_revision = "F3.4", .loss_definition = "mse"
    };
    vmar_ml_trace *unsealed = NULL;
    CHECK(vmar_ml_trace_create(&cfg, &unsealed) == VMAR_ML_OK);
    cb.trace = unsealed;
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_STATE);
    CHECK(report.baseline_n_valid == 777);
    vmar_ml_trace_free(unsealed);

    /* No destructive update even when loss differences overflow double. */
    const double huge[3] = {1.0, .8, 1e308};
    const double low[3] = {1.0, .5, -1e308};
    vmar_ml_trace *h = m05_make_trace("huge", "data", "mse", 1, huge, 0);
    vmar_ml_trace *l = m05_make_trace("low", "data", "mse", 1, low, 0);
    CHECK(h && l);
    ca = m05_case(h); cb = m05_case(l);
    CHECK(vmar_ml_evaluate_offline(&ca, &cb, &report) == VMAR_ML_ERR_NUMERIC);
    CHECK(report.baseline_n_valid == 777);
    vmar_ml_trace_free(h);
    vmar_ml_trace_free(l);
    vmar_ml_trace_free(a);
    vmar_ml_trace_free(b);
    return 0;
}

int main(void) {
    if (main_gates() || invalid_and_atomic()) return 1;
    puts("test_evaluation PASS");
    return 0;
}
