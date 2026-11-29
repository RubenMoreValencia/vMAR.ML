#include "m05_fixture.h"

#include <stdio.h>

static int emit(const char *label, const vmar_ml_eval_case *b,
                const vmar_ml_eval_case *c) {
    vmar_ml_eval_report r = { .struct_size = sizeof(r) };
    if (vmar_ml_evaluate_offline(b, c, &r) != VMAR_ML_OK) return 0;
    printf("%s,%s,%s,%s,%s,%s,%d,%d,%llu,%llu,%zu,%zu,%zu,%zu,%.17g,%.17g,%.17g,%.17g\n",
           label, r.baseline_id, r.candidate_id, r.cohort_id, r.split_id,
           r.score_config, (int)r.comparability, (int)r.equivalence,
           (unsigned long long)r.mismatch_reasons,
           (unsigned long long)r.available,
           r.baseline_n_valid, r.candidate_n_valid,
           r.baseline_observed_attempts, r.candidate_observed_attempts,
           r.baseline_final_loss, r.candidate_final_loss,
           r.descriptive_difference, r.relative_difference);
    return 1;
}

int main(void) {
    const double bl[3] = {1.0, .85, .75};
    const double ca[3] = {.95, .72, .60};
    const double zero[3] = {1.0, .1, 0};
    const double neg[3] = {.8, .2, -.2};
    vmar_ml_trace *traces[7] = {
        m05_make_trace("baseline-fixed", "data_A", "mse", 2, bl, 0),
        m05_make_trace("candidate-observed", "data_A", "mse", 2, ca, 0),
        m05_make_trace("candidate-other", "data_B", "mse", 2, ca, 0),
        m05_make_trace("candidate-missing", "data_A", "mse", 2, ca, 1),
        m05_make_trace("candidate-loss", "data_A", "mae", 2, ca, 0),
        m05_make_trace("baseline-zero", "data_A", "mse", 2, zero, 0),
        m05_make_trace("candidate-negative", "data_A", "mse", 2, neg, 0)
    };
    for (size_t i = 0; i < 7; ++i) if (!traces[i]) {
        for (size_t j = 0; j < 7; ++j) vmar_ml_trace_free(traces[j]);
        return 1;
    }
    vmar_ml_eval_case b = m05_case(traces[0]);
    vmar_ml_eval_case c = m05_case(traces[1]);
    puts("case,baseline_id,candidate_id,cohort_id,split_id,score_config,comparability,equivalence,reasons,available,baseline_n_valid,candidate_n_valid,baseline_observed_attempts,candidate_observed_attempts,baseline_final_loss,candidate_final_loss,difference,relative_difference");
    if (!emit("comparable", &b, &c)) goto fail;
    c = m05_case(traces[2]);
    c.attempt_budget = 4;
    if (!emit("dataset_budget", &b, &c)) goto fail;
    c = m05_case(traces[1]);
    c.split_id = "validation";
    c.seed = 42;
    if (!emit("split_seed", &b, &c)) goto fail;
    c = m05_case(traces[3]);
    if (!emit("missing_final", &b, &c)) goto fail;
    c = m05_case(traces[0]);
    if (!emit("same_run", &b, &c)) goto fail;
    c = m05_case(traces[4]);
    c.architecture_id = "cnn";
    if (!emit("architecture_loss", &b, &c)) goto fail;
    b = m05_case(traces[5]);
    c = m05_case(traces[6]);
    if (!emit("zero_baseline", &b, &c)) goto fail;
    for (size_t i = 0; i < 7; ++i) vmar_ml_trace_free(traces[i]);
    return 0;
fail:
    for (size_t i = 0; i < 7; ++i) vmar_ml_trace_free(traces[i]);
    return 1;
}
