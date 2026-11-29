#ifndef VMAR_ML_EVALUATION_H
#define VMAR_ML_EVALUATION_H

#include <stddef.h>
#include <stdint.h>
#include "vmar_ml/trace.h"

#ifdef __cplusplus
extern "C" {
#endif

/* M05 compares two already-frozen observational runs. It neither generates
 * policies nor changes the input traces. The first argument is the fixed
 * reference selected by the caller, NOT an inferred optimal policy.
 * Metadata strings are borrowed during the call; they must be nonempty.
 * seed and attempt_budget identify the actual experimental design. The
 * trace's dataset/loss identity must agree with the declared provenance.
 */
typedef struct vmar_ml_eval_case {
    size_t struct_size;
    const vmar_ml_trace *trace;
    const char *architecture_id;
    const char *cohort_id;
    const char *split_id;
    const char *dynamics_mode;
    const char *integrator_id;
    const char *policy_id;
    const char *metric_source_id;
    uint64_t seed;
    size_t attempt_budget;
} vmar_ml_eval_case;

typedef enum vmar_ml_eval_comparability {
    VMAR_ML_EVAL_COMPARABLE = 0,
    VMAR_ML_EVAL_NO_COMPARABLE = 1,
    VMAR_ML_EVAL_INSUFFICIENT_DATA = 2
} vmar_ml_eval_comparability;

/* Reserved for a future separately validated inferential protocol. Never
 * conflate matching experimental metadata with statistical equivalence. */
typedef enum vmar_ml_eval_equivalence {
    VMAR_ML_EVAL_EQUIVALENCE_NOT_TESTED = 0
} vmar_ml_eval_equivalence;

/* Reasons can be combined. No reason bit means the metadata gates passed.
 * Different policy IDs are expected and do not constitute a mismatch.
 * Equal seeds are required by the initial STRICT_PAIRED_V1 protocol.
 */
typedef enum vmar_ml_eval_mismatch {
    VMAR_ML_EVAL_DIFFERENT_DATASET = UINT64_C(1) << 0,
    VMAR_ML_EVAL_DIFFERENT_VARIABLE = UINT64_C(1) << 1,
    VMAR_ML_EVAL_DIFFERENT_DIMENSION = UINT64_C(1) << 2,
    VMAR_ML_EVAL_DIFFERENT_ARCHITECTURE = UINT64_C(1) << 3,
    VMAR_ML_EVAL_DIFFERENT_LOSS = UINT64_C(1) << 4,
    VMAR_ML_EVAL_DIFFERENT_COHORT = UINT64_C(1) << 5,
    VMAR_ML_EVAL_DIFFERENT_SPLIT = UINT64_C(1) << 6,
    VMAR_ML_EVAL_DIFFERENT_DYNAMICS = UINT64_C(1) << 7,
    VMAR_ML_EVAL_DIFFERENT_INTEGRATOR = UINT64_C(1) << 8,
    VMAR_ML_EVAL_DIFFERENT_BUDGET = UINT64_C(1) << 9,
    VMAR_ML_EVAL_DIFFERENT_METRIC_SOURCE = UINT64_C(1) << 10,
    VMAR_ML_EVAL_DIFFERENT_SEED = UINT64_C(1) << 11,
    VMAR_ML_EVAL_SAME_RUN = UINT64_C(1) << 12
} vmar_ml_eval_mismatch;

typedef enum vmar_ml_eval_field {
    VMAR_ML_EVAL_HAS_BASELINE_FINAL = UINT64_C(1) << 0,
    VMAR_ML_EVAL_HAS_CANDIDATE_FINAL = UINT64_C(1) << 1,
    VMAR_ML_EVAL_HAS_DESCRIPTIVE_DIFFERENCE = UINT64_C(1) << 2,
    VMAR_ML_EVAL_HAS_RELATIVE_DIFFERENCE = UINT64_C(1) << 3
} vmar_ml_eval_field;

/* All pointers are borrowed from the caller's traces or case metadata.
 * Keep them alive while reading the report; scalar fields are by value.
 * Zero-valued fields with absent 'available' bits MUST NOT be interpreted.
 * 'difference' = baseline final loss - candidate final loss; positive means
 * lower observed loss in the candidate, NEVER a causal improvement claim.
 * Relative difference divides by fabs(baseline final), if nonzero.
 * No equivalence test, rank, statistical significance, or causal score is
 * inferred from a single trajectory pair.
 */
typedef struct vmar_ml_eval_report {
    size_t struct_size;
    const char *baseline_id;
    const char *candidate_id;
    const char *cohort_id;
    const char *split_id;
    const char *score_config; /* fixed 'strict_paired_final_loss_v1' */
    vmar_ml_eval_comparability comparability;
    vmar_ml_eval_equivalence equivalence;
    uint64_t mismatch_reasons;
    uint64_t available;
    size_t baseline_n_valid;
    size_t candidate_n_valid;
    size_t baseline_observed_attempts;
    size_t candidate_observed_attempts;
    double baseline_final_loss;
    double candidate_final_loss;
    double descriptive_difference;
    double relative_difference;
} vmar_ml_eval_report;

/* Requires sealed input traces and a correctly sized result; on API error
 * the result is unchanged. A NO_COMPARABLE report is a successful and
 * auditable result, not an API failure. No normalization is performed.
 */
vmar_ml_status vmar_ml_evaluate_offline(const vmar_ml_eval_case *baseline,
                                       const vmar_ml_eval_case *candidate,
                                       vmar_ml_eval_report *out_report);

#ifdef __cplusplus
}
#endif
#endif
