#include "vmar_ml/metrics.h"

#include <math.h>

vmar_ml_status vmar_ml_norm2(const double *values, size_t count,
                             double *out_norm) {
    if (!values || !out_norm || !count) return VMAR_ML_ERR_ARGUMENT;
    double norm = 0.0;
    for (size_t i = 0; i < count; ++i) {
        if (!isfinite(values[i])) return VMAR_ML_ERR_NUMERIC;
        norm = hypot(norm, values[i]);
        if (!isfinite(norm)) return VMAR_ML_ERR_NUMERIC;
    }
    *out_norm = norm;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_metrics_compute(const vmar_ml_trace *t, size_t index,
                                       double alpha, vmar_ml_metrics *out) {
    if (!t || !out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    if (!isfinite(alpha) || alpha < 0) return VMAR_ML_ERR_ARGUMENT;
    if (!vmar_ml_trace_is_sealed(t)) return VMAR_ML_ERR_STATE;
    if (index >= vmar_ml_trace_state_count(t)) return VMAR_ML_ERR_DIMENSION;

    vmar_ml_state_view current = { .struct_size = sizeof(current) };
    vmar_ml_state_view previous = { .struct_size = sizeof(previous) };
    vmar_ml_state_view first = { .struct_size = sizeof(first) };
    vmar_ml_status status = vmar_ml_trace_get_state(t, index, &current);
    if (status != VMAR_ML_OK) return status;
    if (index > 0) {
        status = vmar_ml_trace_get_state(t, index-1, &previous);
        if (status != VMAR_ML_OK) return status;
    }
    status = vmar_ml_trace_get_state(t, 0, &first);
    if (status != VMAR_ML_OK) return status;

    vmar_ml_metrics result = { .struct_size = sizeof(result), .k = current.k };
    if (current.present & VMAR_ML_HAS_GRAD_NORM) {
        result.gradient_norm = current.gradient_norm;
        result.available |= VMAR_ML_METRIC_GRAD_NORM;
    }
    if (index > 0 && (current.present & VMAR_ML_HAS_LOSS) &&
        (previous.present & VMAR_ML_HAS_LOSS)) {
        result.delta_loss = current.loss - previous.loss;
        if (!isfinite(result.delta_loss)) return VMAR_ML_ERR_NUMERIC;
        result.available |= VMAR_ML_METRIC_DELTA_LOSS;
    }
    if (index > 0 && (current.present & VMAR_ML_HAS_THETA) &&
        (previous.present & VMAR_ML_HAS_THETA)) {
        double displacement = 0.0;
        size_t p = vmar_ml_trace_parameter_count(t);
        for (size_t j = 0; j < p; ++j) {
            double diff = current.theta[j] - previous.theta[j];
            if (!isfinite(diff)) return VMAR_ML_ERR_NUMERIC;
            displacement = hypot(displacement, diff);
            if (!isfinite(displacement)) return VMAR_ML_ERR_NUMERIC;
        }
        result.theta_displacement = displacement;
        result.available |= VMAR_ML_METRIC_THETA_DISPLACEMENT;
    }
    if ((current.present & VMAR_ML_HAS_LOSS) &&
        (current.present & VMAR_ML_HAS_GRAD_NORM)) {
        result.energy_proxy = current.loss +
            alpha*(current.gradient_norm*current.gradient_norm);
        if (!isfinite(result.energy_proxy)) return VMAR_ML_ERR_NUMERIC;
        result.available |= VMAR_ML_METRIC_ENERGY_PROXY;
    }
    if ((current.present & VMAR_ML_HAS_LOSS) &&
        (first.present & VMAR_ML_HAS_LOSS) && first.loss != 0.0) {
        result.relative_loss_reduction = (first.loss-current.loss)/first.loss;
        if (!isfinite(result.relative_loss_reduction))
            return VMAR_ML_ERR_NUMERIC;
        result.available |= VMAR_ML_METRIC_RELATIVE_LOSS_REDUCTION;
    }
    *out = result;
    return VMAR_ML_OK;
}
