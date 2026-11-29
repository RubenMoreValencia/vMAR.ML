#ifndef VMAR_ML_METRICS_H
#define VMAR_ML_METRICS_H

#include <stddef.h>
#include <stdint.h>
#include "vmar_ml/trace.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum vmar_ml_metric_field {
    VMAR_ML_METRIC_DELTA_LOSS = UINT64_C(1) << 0,
    VMAR_ML_METRIC_THETA_DISPLACEMENT = UINT64_C(1) << 1,
    VMAR_ML_METRIC_ENERGY_PROXY = UINT64_C(1) << 2,
    VMAR_ML_METRIC_RELATIVE_LOSS_REDUCTION = UINT64_C(1) << 3,
    VMAR_ML_METRIC_GRAD_NORM = UINT64_C(1) << 4
} vmar_ml_metric_field;

/* A missing metric has its bit unset and the corresponding output set to 0.
 * The zero is never used to infer presence; only `available` is authoritative.
 * alpha >= 0; energy_proxy = loss + alpha * gradient_norm^2 (descriptive).
 * theta_displacement is ||theta[k]-theta[k-1]||, NOT divided by elapsed time.
 */
typedef struct vmar_ml_metrics {
    size_t struct_size;
    size_t k;
    uint64_t available;
    double delta_loss;
    double theta_displacement;
    double energy_proxy;
    double relative_loss_reduction;
    double gradient_norm;
} vmar_ml_metrics;

/* Inputs are immutable; output is unchanged on errors. A sealed trace is
 * required to prevent evaluation against an evolving observation history.
 */
vmar_ml_status vmar_ml_metrics_compute(const vmar_ml_trace *trace,
                                       size_t index, double alpha,
                                       vmar_ml_metrics *out_metrics);

/* Independent pure utility for Euclidean norm, using stable hypot summation. */
vmar_ml_status vmar_ml_norm2(const double *values, size_t count,
                             double *out_norm);

#ifdef __cplusplus
}
#endif
#endif
