#include "vmar_ml/meta_execution.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int valid_measurement(const double *p, size_t n, double loss, double grad) {
    if (!isfinite(loss) || !isfinite(grad) || grad < 0.0) return 0;
    for (size_t i = 0; i < n; ++i) if (!isfinite(p[i])) return 0;
    return 1;
}

vmar_ml_status vmar_ml_mc_execute(
    const vmar_ml_mc_engine_adapter *adapter,
    const vmar_ml_mc_decision *decision, size_t confirmed_step_candidate,
    double *theta_before_out, double *theta_after_out,
    size_t theta_capacity, vmar_ml_mc_application_receipt *receipt) {
    if (!adapter || !decision || !receipt || !theta_before_out || !theta_after_out
        || adapter->struct_size != sizeof(*adapter)
        || decision->struct_size != sizeof(*decision)
        || receipt->struct_size != sizeof(*receipt)
        || !adapter->engine_context || !adapter->observe || !adapter->apply
        || !adapter->parameter_count || theta_capacity < adapter->parameter_count
        || theta_before_out == theta_after_out || !confirmed_step_candidate
        || !decision->action_id || !decision->action_id[0]
        || !decision->event_id || !decision->event_id[0]
        || !vmar_ml_mc_event_id(decision->event))
        return VMAR_ML_ERR_ARGUMENT;
    if (!isfinite(decision->eta_proposed) || decision->eta_proposed <= 0.0
        || !isfinite(decision->eta_reference) || decision->eta_reference <= 0.0
        || !isfinite(decision->factor) || decision->factor <= 0.0)
        return VMAR_ML_ERR_NUMERIC;
    const size_t n = adapter->parameter_count;
    if (n > SIZE_MAX / (2*sizeof(double))) return VMAR_ML_ERR_CAPACITY;
    const size_t action_length = strlen(decision->action_id);
    if (action_length >= sizeof(receipt->action_id)) return VMAR_ML_ERR_ARGUMENT;
    double *both = malloc(2*n*sizeof(double));
    if (!both) return VMAR_ML_ERR_ALLOC;
    double *before = both, *after = both + n;
    double loss_before = 0.0, grad_before = 0.0;
    vmar_ml_status status = adapter->observe(adapter->engine_context, before, n,
                                             &loss_before, &grad_before);
    if (status != VMAR_ML_OK) goto done;
    if (!valid_measurement(before, n, loss_before, grad_before)) {
        status = VMAR_ML_ERR_NUMERIC;
        goto done;
    }
    vmar_ml_mc_engine_reply reply = {.struct_size = sizeof(reply)};
    status = adapter->apply(adapter->engine_context, decision->eta_proposed, &reply);
    if (status != VMAR_ML_OK) goto done;
    if (reply.struct_size != sizeof(reply) || (reply.accepted != 0 && reply.accepted != 1)
        || (reply.accepted && (!isfinite(reply.eta_applied)
             || reply.eta_applied <= 0.0 || !isfinite(reply.effective_step)
             || reply.effective_step <= 0.0))) {
        status = VMAR_ML_ERR_STATE;
        goto done;
    }
    double loss_after = 0.0, grad_after = 0.0;
    status = adapter->observe(adapter->engine_context, after, n,
                              &loss_after, &grad_after);
    if (status != VMAR_ML_OK) goto done;
    if (!valid_measurement(after, n, loss_after, grad_after)) {
        status = VMAR_ML_ERR_NUMERIC;
        goto done;
    }
    vmar_ml_mc_application_receipt temp = {0};
    temp.struct_size = sizeof(temp);
    temp.confirmed_step_candidate = confirmed_step_candidate;
    temp.event = decision->event;
    memcpy(temp.action_id, decision->action_id, action_length+1);
    temp.accepted = reply.accepted;
    temp.eta_applied_available = reply.accepted;
    temp.eta_proposed = decision->eta_proposed;
    temp.eta_applied = reply.accepted ? reply.eta_applied : 0.0;
    temp.effective_step = reply.accepted ? reply.effective_step : 0.0;
    temp.field_evaluations = reply.field_evaluations;
    temp.rejected_attempts = reply.rejected_attempts;
    temp.loss_before = loss_before; temp.loss_after = loss_after;
    temp.gradient_norm_before = grad_before; temp.gradient_norm_after = grad_after;
    for (size_t i = 0; i < n; ++i) {
        temp.theta_norm_before = hypot(temp.theta_norm_before, before[i]);
        temp.theta_norm_after = hypot(temp.theta_norm_after, after[i]);
        temp.theta_displacement = hypot(temp.theta_displacement, after[i]-before[i]);
        if (!reply.accepted && after[i] != before[i]) {
            status = VMAR_ML_ERR_STATE;
            goto done;
        }
    }
    if (!isfinite(temp.theta_norm_before) || !isfinite(temp.theta_norm_after)
        || !isfinite(temp.theta_displacement)
        || (!reply.accepted && (loss_before != loss_after || grad_before != grad_after))) {
        status = VMAR_ML_ERR_STATE;
        goto done;
    }
    memcpy(theta_before_out, before, n*sizeof(double));
    memcpy(theta_after_out, after, n*sizeof(double));
    *receipt = temp;
done:
    free(both);
    return status;
}
