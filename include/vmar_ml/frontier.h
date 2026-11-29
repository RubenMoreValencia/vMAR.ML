#ifndef VMAR_ML_FRONTIER_H
#define VMAR_ML_FRONTIER_H

#include <stddef.h>
#include <stdint.h>
#include "vmar_ml/regimes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum vmar_ml_frontier_label {
    VMAR_ML_FRONTIER_NONE = 0,
    VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE = 1,
    VMAR_ML_FRONTIER_REGRESSION = 2,
    VMAR_ML_FRONTIER_OSCILLATION = 3,
    VMAR_ML_FRONTIER_PLATEAU_PRESSURE = 4,
    VMAR_ML_FRONTIER_PARAMETER_STABILIZATION = 5,
    VMAR_ML_FRONTIER_HIGH_GRADIENT = 6,
    VMAR_ML_FRONTIER_HIGH_ENERGY = 7
} vmar_ml_frontier_label;

typedef enum vmar_ml_severity {
    VMAR_ML_SEVERITY_LOW = 0,
    VMAR_ML_SEVERITY_MEDIUM = 1,
    VMAR_ML_SEVERITY_HIGH = 2
} vmar_ml_severity;

typedef enum vmar_ml_energy_threshold_mode {
    VMAR_ML_ENERGY_THRESHOLD_FIXED = 0,
    VMAR_ML_ENERGY_THRESHOLD_QUANTILE_R7 = 1
} vmar_ml_energy_threshold_mode;

/* Mirrors historical R `ml_definir_reglas_frontera`: energy can be fixed or
 * computed from the full sealed trace with the R type-7 quantile convention.
 * Does not contain the historical textual intervention recommendations.
 */
typedef struct vmar_ml_frontier_config {
    size_t struct_size;
    double tol_delta;
    double tol_grad_low;
    double tol_grad_high;
    double tol_displacement_low;
    double energy_alpha;
    vmar_ml_energy_threshold_mode energy_mode;
    double energy_threshold; /* used only for FIXED */
    double energy_quantile; /* used only for QUANTILE_R7, in [0,1] */
} vmar_ml_frontier_config;

typedef struct vmar_ml_frontier_report {
    size_t struct_size;
    size_t k;
    vmar_ml_frontier_label event;
    vmar_ml_severity severity;
    const char *rule_id; /* static string, never free */
    uint64_t metric_available;
    int energy_threshold_available;
    double effective_energy_threshold;
} vmar_ml_frontier_report;

vmar_ml_status vmar_ml_frontier_config_legacy(vmar_ml_frontier_config *out);
vmar_ml_status vmar_ml_frontiers_detect(const vmar_ml_trace *trace, size_t index,
                                        const vmar_ml_regime_config *regimes,
                                        const vmar_ml_frontier_config *frontier,
                                        vmar_ml_frontier_report *out);
const char *vmar_ml_frontier_label_name(vmar_ml_frontier_label event);
const char *vmar_ml_severity_name(vmar_ml_severity severity);

#ifdef __cplusplus
}
#endif
#endif
