#ifndef VMAR_ML_META_EXECUTION_H
#define VMAR_ML_META_EXECUTION_H

#include "vmar_ml/meta_control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The engine is owned by the consumer, never by vMAR.ML. `observe` must
 * read actual engine parameters and its true loss/gradient, and MUST NOT
 * perform learning. `apply` must call the actual engine's update and report
 * its accepted flag, effective integrator step and eta used by that call.
 * No simulated acceptance and no global engine state are permitted.
 */
typedef struct vmar_ml_mc_engine_reply {
    size_t struct_size;
    int accepted;
    double eta_applied;     /* valid only if accepted == 1 */
    double effective_step;  /* integration step, NOT learning rate */
    size_t field_evaluations;
    size_t rejected_attempts;
} vmar_ml_mc_engine_reply;

typedef vmar_ml_status (*vmar_ml_mc_observe_fn)(
    void *engine_context, double *theta_out, size_t parameter_count,
    double *loss_out, double *gradient_norm_out);

typedef vmar_ml_status (*vmar_ml_mc_apply_fn)(
    void *engine_context, double eta_proposed,
    vmar_ml_mc_engine_reply *out_reply);

typedef struct vmar_ml_mc_engine_adapter {
    size_t struct_size;
    void *engine_context;
    size_t parameter_count;
    vmar_ml_mc_observe_fn observe;
    vmar_ml_mc_apply_fn apply;
} vmar_ml_mc_engine_adapter;

/* Receipt is evidence about a real adapter call and two engine observations.
 * A rejection returns VMAR_ML_OK with accepted=0 if the parameters remain
 * unchanged; in that case eta_applied_available is 0. An API failure
 * leaves the receipt and caller snapshot buffers untouched, but any engine
 * side effect after an ill-behaved callback CANNOT be rolled back by vMAR.ML.
 * No causal or optimization superiority is inferred from this record.
 */
typedef struct vmar_ml_mc_application_receipt {
    size_t struct_size;
    size_t confirmed_step_candidate;
    vmar_ml_mc_event event;
    char action_id[64];
    int accepted;
    int eta_applied_available;
    double eta_proposed;
    double eta_applied;
    double effective_step;
    size_t field_evaluations;
    size_t rejected_attempts;
    double loss_before;
    double loss_after;
    double gradient_norm_before;
    double gradient_norm_after;
    double theta_norm_before;
    double theta_norm_after;
    double theta_displacement;
} vmar_ml_mc_application_receipt;

/* before and after arrays are caller-owned; each has `parameter_count`
 * doubles. The buffers must not alias. The decision is immutable. This
 * function does not choose a policy: observation/classification/decision
 * remain separate operations in the public API.
 */
vmar_ml_status vmar_ml_mc_execute(
    const vmar_ml_mc_engine_adapter *adapter,
    const vmar_ml_mc_decision *decision,
    size_t confirmed_step_candidate,
    double *theta_before_out, double *theta_after_out,
    size_t theta_capacity,
    vmar_ml_mc_application_receipt *receipt);

#ifdef __cplusplus
}
#endif
#endif
