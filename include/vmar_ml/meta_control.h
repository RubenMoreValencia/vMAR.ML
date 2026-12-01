#ifndef VMAR_ML_META_CONTROL_H
#define VMAR_ML_META_CONTROL_H

/* ML-MC-F2: deterministic decision and observational evaluation only.
 * This API NEVER updates engine parameters, consumes a trace, or attests
 * that a proposed learning rate has actually been applied.
 * All structs have caller-owned memory, exact struct_size, and atomic outputs.
 */
#include <stddef.h>
#include "vmar_ml/status.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_ML_MC_CONTRACT_VERSION 1u
#define VMAR_ML_MC_EVENT_COUNT 8u

typedef enum vmar_ml_mc_policy {
    VMAR_ML_MC_CONSERVATIVE = 0,
    VMAR_ML_MC_REACTIVE = 1,
    VMAR_ML_MC_AGGRESSIVE = 2
} vmar_ml_mc_policy;

typedef enum vmar_ml_mc_eta_mode {
    VMAR_ML_MC_LOCAL = 0,
    VMAR_ML_MC_RECURSIVE = 1
} vmar_ml_mc_eta_mode;

/* Event IDs intentionally differ from the observational M03 rule IDs. */
typedef enum vmar_ml_mc_event {
    VMAR_ML_MC_HIGH_GRADIENT = 0,
    VMAR_ML_MC_PLATEAU_PRESSURE = 1,
    VMAR_ML_MC_REGRESSION = 2,
    VMAR_ML_MC_OSCILLATION = 3,
    VMAR_ML_MC_NO_FRONTIER = 4,
    VMAR_ML_MC_PARAMETER_STABILIZATION = 5,
    VMAR_ML_MC_HIGH_ENERGY = 6,
    VMAR_ML_MC_NOT_DIAGNOSABLE = 7,
    VMAR_ML_MC_UNKNOWN_EVENT = 8 /* explicit legacy-R fallback */
} vmar_ml_mc_event;

typedef enum vmar_ml_mc_regime {
    VMAR_ML_MC_REGIME_START = 0,
    VMAR_ML_MC_REGIME_DESCENT = 1,
    VMAR_ML_MC_REGIME_PLATEAU = 2,
    VMAR_ML_MC_REGIME_REGRESSION = 3,
    VMAR_ML_MC_REGIME_STABILIZATION = 4
} vmar_ml_mc_regime;

typedef enum vmar_ml_mc_severity {
    VMAR_ML_MC_SEVERITY_LOW = 0,
    VMAR_ML_MC_SEVERITY_MEDIUM = 1,
    VMAR_ML_MC_SEVERITY_HIGH = 2
} vmar_ml_mc_severity;

typedef struct vmar_ml_mc_policy_config {
    size_t struct_size;
    unsigned int contract_version;
    vmar_ml_mc_policy policy;
    vmar_ml_mc_eta_mode mode;
    double eta_base;
    double eta_min;
    double eta_max;
    double tol_delta;
    double tol_grad_high;
    double tol_grad_low;
    double tol_velocity_low;
    double factor[VMAR_ML_MC_EVENT_COUNT];
} vmar_ml_mc_policy_config;

typedef struct vmar_ml_mc_observation {
    size_t struct_size;
    double loss;
    double previous_loss;
    double gradient_norm;
    double parameter_velocity;
    int has_previous_loss;
} vmar_ml_mc_observation;

typedef struct vmar_ml_mc_classification {
    size_t struct_size;
    vmar_ml_mc_event event;
    vmar_ml_mc_regime regime;
    vmar_ml_mc_severity severity;
    int has_delta_loss;
    double delta_loss;
} vmar_ml_mc_classification;

typedef struct vmar_ml_mc_decision {
    size_t struct_size;
    vmar_ml_mc_event event;
    const char *event_id;  /* stable static string: never free */
    const char *action_id; /* stable static string: never free */
    double eta_reference;
    double factor;
    double eta_proposed;
} vmar_ml_mc_decision;

/* Immutable 18-row legacy grid: 3 policies x 2 modes x 3 thresholds.
 * query with out=NULL, capacity=0 to retrieve required count. */
typedef struct vmar_ml_mc_grid_item {
    size_t struct_size;
    size_t row_index; /* one-based R row index */
    vmar_ml_mc_policy_config config;
} vmar_ml_mc_grid_item;

/* All supplied arms must have verified provenance and comparability at the
 * caller. Here 'comparable' must be 1; this function cannot establish it. */
typedef struct vmar_ml_mc_rank_arm {
    size_t struct_size;
    const char *arm_id;
    int comparable;
    double loss_final;
    double reduction_rel;
    double grad_final;
    double prop_eta_min;
    double prop_eta_low;
    double eta_range;
} vmar_ml_mc_rank_arm;

typedef struct vmar_ml_mc_rank_result {
    size_t struct_size;
    double improvement_vs_base;
    double score_meta;
    size_t rank_meta;
    double score_opt;
    size_t rank_opt;
    int pareto;
} vmar_ml_mc_rank_result;

const char *vmar_ml_mc_policy_id(vmar_ml_mc_policy policy);
const char *vmar_ml_mc_mode_id(vmar_ml_mc_eta_mode mode);
const char *vmar_ml_mc_event_id(vmar_ml_mc_event event);
const char *vmar_ml_mc_regime_id(vmar_ml_mc_regime regime);
const char *vmar_ml_mc_severity_id(vmar_ml_mc_severity severity);
vmar_ml_status vmar_ml_mc_policy_legacy(vmar_ml_mc_policy policy,
                                       vmar_ml_mc_eta_mode mode,
                                       vmar_ml_mc_policy_config *out);
vmar_ml_status vmar_ml_mc_validate_policy(const vmar_ml_mc_policy_config *cfg);
vmar_ml_status vmar_ml_mc_classify_online(const vmar_ml_mc_policy_config *cfg,
                                        const vmar_ml_mc_observation *obs,
                                        vmar_ml_mc_classification *out);
vmar_ml_status vmar_ml_mc_decide(const vmar_ml_mc_policy_config *cfg,
                                 vmar_ml_mc_event event, double eta_previous,
                                 vmar_ml_mc_decision *out);
vmar_ml_status vmar_ml_mc_grid_legacy(vmar_ml_mc_grid_item *out,
                                     size_t capacity, size_t *required);
vmar_ml_status vmar_ml_mc_rank(const vmar_ml_mc_rank_arm *arms, size_t count,
                              double baseline_final_loss,
                              vmar_ml_mc_rank_result *out, size_t out_capacity);

#ifdef __cplusplus
}
#endif
#endif
