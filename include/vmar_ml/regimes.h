#ifndef VMAR_ML_REGIMES_H
#define VMAR_ML_REGIMES_H

#include <stddef.h>
#include <stdint.h>
#include "vmar_ml/metrics.h"

#ifdef __cplusplus
extern "C" {
#endif

/* This namespace describes the historical loss/gradient/parameter profile.
 * It is NOT convertible to vMAR's memory-gradient VMAR_REGIME_* namespace.
 */
#define VMAR_ML_LEGACY_R_PROFILE "legacy_r_0_1_0"

typedef enum vmar_ml_regime_label {
    VMAR_ML_REGIME_UNDETERMINED = 0,
    VMAR_ML_REGIME_START_NOT_DIAGNOSABLE = 1,
    VMAR_ML_REGIME_DIRECTED_DESCENT = 2,
    VMAR_ML_REGIME_PLATEAU = 3,
    VMAR_ML_REGIME_PLATEAU_PRESSURE = 4,
    VMAR_ML_REGIME_LOCAL_REGRESSION = 5,
    VMAR_ML_REGIME_PARAMETER_STABILIZATION = 6,
    VMAR_ML_REGIME_OSCILLATION = 7
} vmar_ml_regime_label;

typedef enum vmar_ml_diagnostic_quality {
    VMAR_ML_DIAGNOSTIC_UNOBSERVED = 0,
    VMAR_ML_DIAGNOSTIC_PARTIAL = 1,
    VMAR_ML_DIAGNOSTIC_COMPLETE = 2
} vmar_ml_diagnostic_quality;

/* `profile_id` is borrowed during each call. The legacy algorithm and its
 * sequential overwrite precedence are frozen; thresholds are explicit and
 * may be customized, with their values retained by the caller in provenance.
 */
typedef struct vmar_ml_regime_config {
    size_t struct_size;
    const char *profile_id;
    double tol_delta;
    double tol_grad_low;
    double tol_displacement_low;
    size_t oscillation_window;
    double energy_alpha;
} vmar_ml_regime_config;

typedef struct vmar_ml_regime_report {
    size_t struct_size;
    size_t k;
    const char *profile_id; /* static constant, not owned */
    vmar_ml_regime_label label;
    const char *rule_id; /* static string, never free */
    vmar_ml_diagnostic_quality quality;
    uint64_t metric_available;
    size_t oscillation_sign_changes;
} vmar_ml_regime_report;

vmar_ml_status vmar_ml_regime_config_legacy(vmar_ml_regime_config *out);
vmar_ml_status vmar_ml_regimes_classify(const vmar_ml_trace *trace, size_t index,
                                        const vmar_ml_regime_config *config,
                                        vmar_ml_regime_report *out);
const char *vmar_ml_regime_label_name(vmar_ml_regime_label label);

#ifdef __cplusplus
}
#endif
#endif
