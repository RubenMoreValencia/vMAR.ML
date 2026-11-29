#include "vmar_ml/frontier.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

vmar_ml_status vmar_ml_frontier_config_legacy(vmar_ml_frontier_config *out) {
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    *out = (vmar_ml_frontier_config) {
        .struct_size = sizeof(*out), .tol_delta = 1e-4,
        .tol_grad_low = 1e-2, .tol_grad_high = .5,
        .tol_displacement_low = 1e-4, .energy_alpha = .1,
        .energy_mode = VMAR_ML_ENERGY_THRESHOLD_QUANTILE_R7,
        .energy_quantile = .90
    };
    return VMAR_ML_OK;
}

const char *vmar_ml_frontier_label_name(vmar_ml_frontier_label label) {
    switch (label) {
        case VMAR_ML_FRONTIER_NONE: return "sin_frontera";
        case VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE:
            return "inicio_no_diagnosticable";
        case VMAR_ML_FRONTIER_REGRESSION: return "frontera_retroceso";
        case VMAR_ML_FRONTIER_OSCILLATION: return "frontera_oscilacion";
        case VMAR_ML_FRONTIER_PLATEAU_PRESSURE:
            return "frontera_meseta_presion";
        case VMAR_ML_FRONTIER_PARAMETER_STABILIZATION:
            return "frontera_estabilizacion_parametrica";
        case VMAR_ML_FRONTIER_HIGH_GRADIENT:
            return "frontera_gradiente_alto";
        case VMAR_ML_FRONTIER_HIGH_ENERGY:
            return "frontera_energia_alta";
        default: return NULL;
    }
}

const char *vmar_ml_severity_name(vmar_ml_severity severity) {
    switch (severity) {
        case VMAR_ML_SEVERITY_LOW: return "baja";
        case VMAR_ML_SEVERITY_MEDIUM: return "media";
        case VMAR_ML_SEVERITY_HIGH: return "alta";
        default: return NULL;
    }
}

static int valid_config(const vmar_ml_frontier_config *c) {
    return isfinite(c->tol_delta) && c->tol_delta >= 0 &&
        isfinite(c->tol_grad_low) && c->tol_grad_low >= 0 &&
        isfinite(c->tol_grad_high) && c->tol_grad_high >= 0 &&
        isfinite(c->tol_displacement_low) && c->tol_displacement_low >= 0 &&
        isfinite(c->energy_alpha) && c->energy_alpha >= 0 &&
        ((c->energy_mode == VMAR_ML_ENERGY_THRESHOLD_FIXED &&
          isfinite(c->energy_threshold) && c->energy_threshold >= 0) ||
         (c->energy_mode == VMAR_ML_ENERGY_THRESHOLD_QUANTILE_R7 &&
          isfinite(c->energy_quantile) && c->energy_quantile >= 0 &&
          c->energy_quantile <= 1));
}

static int compare_doubles(const void *ap, const void *bp) {
    double a = *(const double *)ap, b = *(const double *)bp;
    return (a > b) - (a < b);
}

/* The historical `stats::quantile(..., probs=q, type=7, na.rm=TRUE)` uses
 * position (n-1)*q and linear interpolation between sorted finite samples.
 * Missing energy remains missing; it is never treated as numeric zero.
 */
static vmar_ml_status energy_threshold(const vmar_ml_trace *t,
                                       const vmar_ml_frontier_config *c,
                                       int *available, double *value) {
    *available = 0;
    *value = 0;
    if (c->energy_mode == VMAR_ML_ENERGY_THRESHOLD_FIXED) {
        *available = 1;
        *value = c->energy_threshold;
        return VMAR_ML_OK;
    }
    size_t n = vmar_ml_trace_state_count(t);
    if (n > SIZE_MAX/sizeof(double)) return VMAR_ML_ERR_DIMENSION;
    double *energies = malloc(n * sizeof(double));
    if (!energies) return VMAR_ML_ERR_ALLOC;
    size_t count = 0;
    vmar_ml_status result = VMAR_ML_OK;
    for (size_t i = 0; i < n; ++i) {
        vmar_ml_metrics m = { .struct_size = sizeof(m) };
        result = vmar_ml_metrics_compute(t, i, c->energy_alpha, &m);
        if (result != VMAR_ML_OK) break;
        if (m.available & VMAR_ML_METRIC_ENERGY_PROXY)
            energies[count++] = m.energy_proxy;
    }
    if (result == VMAR_ML_OK && count) {
        qsort(energies, count, sizeof(double), compare_doubles);
        double rank = c->energy_quantile * (double)(count-1);
        size_t lo = (size_t)floor(rank);
        size_t hi = lo < count-1 ? lo+1 : lo;
        double fraction = rank - (double)lo;
        double threshold = energies[lo] +
            fraction*(energies[hi]-energies[lo]);
        if (!isfinite(threshold)) result = VMAR_ML_ERR_NUMERIC;
        else {
            *available = 1;
            *value = threshold;
        }
    }
    free(energies);
    return result;
}

vmar_ml_status vmar_ml_frontiers_detect(const vmar_ml_trace *t, size_t index,
                                        const vmar_ml_regime_config *regimes,
                                        const vmar_ml_frontier_config *c,
                                        vmar_ml_frontier_report *out) {
    if (!t || !regimes || !c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (c->struct_size != sizeof(*c) || out->struct_size != sizeof(*out))
        return VMAR_ML_ERR_ABI;
    if (!valid_config(c)) return VMAR_ML_ERR_ARGUMENT;
    if (!vmar_ml_trace_is_sealed(t)) return VMAR_ML_ERR_STATE;
    if (index >= vmar_ml_trace_state_count(t)) return VMAR_ML_ERR_DIMENSION;

    vmar_ml_regime_report r = { .struct_size = sizeof(r) };
    vmar_ml_status s = vmar_ml_regimes_classify(t, index, regimes, &r);
    if (s != VMAR_ML_OK) return s;
    vmar_ml_metrics m = { .struct_size = sizeof(m) };
    s = vmar_ml_metrics_compute(t, index, c->energy_alpha, &m);
    if (s != VMAR_ML_OK) return s;

    vmar_ml_frontier_report result = {
        .struct_size = sizeof(result), .k = index,
        .event = VMAR_ML_FRONTIER_NONE,
        .severity = VMAR_ML_SEVERITY_LOW,
        .metric_available = m.available
    };
    s = energy_threshold(t, c, &result.energy_threshold_available,
                          &result.effective_energy_threshold);
    if (s != VMAR_ML_OK) return s;

    /* Order is intentional: later rules override earlier assignments,
     * exactly as historical R's ml_clasificar_evento_frontera does.
     */
    if (!(m.available & VMAR_ML_METRIC_DELTA_LOSS)) {
        result.event = VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE;
    } else {
        if (r.label == VMAR_ML_REGIME_LOCAL_REGRESSION ||
            m.delta_loss > c->tol_delta) {
            result.event = VMAR_ML_FRONTIER_REGRESSION;
            result.severity = VMAR_ML_SEVERITY_HIGH;
        }
        if (r.label == VMAR_ML_REGIME_OSCILLATION) {
            result.event = VMAR_ML_FRONTIER_OSCILLATION;
            result.severity = VMAR_ML_SEVERITY_HIGH;
        }
        if (r.label == VMAR_ML_REGIME_PLATEAU_PRESSURE) {
            result.event = VMAR_ML_FRONTIER_PLATEAU_PRESSURE;
            result.severity = VMAR_ML_SEVERITY_MEDIUM;
        }
        if (r.label == VMAR_ML_REGIME_PARAMETER_STABILIZATION) {
            result.event = VMAR_ML_FRONTIER_PARAMETER_STABILIZATION;
            result.severity = VMAR_ML_SEVERITY_LOW;
        }
        if ((m.available & VMAR_ML_METRIC_GRAD_NORM) &&
            m.gradient_norm >= c->tol_grad_high) {
            result.event = VMAR_ML_FRONTIER_HIGH_GRADIENT;
            result.severity = VMAR_ML_SEVERITY_HIGH;
        }
        if ((m.available & VMAR_ML_METRIC_ENERGY_PROXY) &&
            result.energy_threshold_available &&
            m.energy_proxy >= result.effective_energy_threshold &&
            r.label != VMAR_ML_REGIME_DIRECTED_DESCENT) {
            result.event = VMAR_ML_FRONTIER_HIGH_ENERGY;
            result.severity = VMAR_ML_SEVERITY_MEDIUM;
        }
    }
    result.rule_id = vmar_ml_frontier_label_name(result.event);
    *out = result;
    return VMAR_ML_OK;
}
