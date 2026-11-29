#include "vmar_ml/regimes.h"

#include <math.h>
#include <string.h>

static int valid_config(const vmar_ml_regime_config *c) {
    return c && c->profile_id &&
        strcmp(c->profile_id, VMAR_ML_LEGACY_R_PROFILE) == 0 &&
        isfinite(c->tol_delta) && c->tol_delta >= 0 &&
        isfinite(c->tol_grad_low) && c->tol_grad_low >= 0 &&
        isfinite(c->tol_displacement_low) && c->tol_displacement_low >= 0 &&
        isfinite(c->energy_alpha) && c->energy_alpha >= 0 &&
        c->oscillation_window >= 2;
}

vmar_ml_status vmar_ml_regime_config_legacy(vmar_ml_regime_config *out) {
    if (!out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    *out = (vmar_ml_regime_config) {
        .struct_size = sizeof(*out), .profile_id = VMAR_ML_LEGACY_R_PROFILE,
        .tol_delta = 1e-4, .tol_grad_low = 1e-2,
        .tol_displacement_low = 1e-4, .oscillation_window = 5,
        .energy_alpha = 0.1
    };
    return VMAR_ML_OK;
}

const char *vmar_ml_regime_label_name(vmar_ml_regime_label label) {
    switch (label) {
        case VMAR_ML_REGIME_UNDETERMINED: return "indeterminado";
        case VMAR_ML_REGIME_START_NOT_DIAGNOSABLE:
            return "inicio_no_diagnosticable";
        case VMAR_ML_REGIME_DIRECTED_DESCENT: return "descenso_dirigido";
        case VMAR_ML_REGIME_PLATEAU: return "estabilizacion_meseta";
        case VMAR_ML_REGIME_PLATEAU_PRESSURE: return "meseta_con_presion";
        case VMAR_ML_REGIME_LOCAL_REGRESSION: return "retroceso_local";
        case VMAR_ML_REGIME_PARAMETER_STABILIZATION:
            return "estabilizacion_parametrica";
        case VMAR_ML_REGIME_OSCILLATION: return "oscilacion";
        default: return NULL;
    }
}

/* Signs: NA/nonfinite from R are mapped to zero. Missing C23 metrics are
 * mapped to zero only for this historical oscillation test, not in data.
 */
static vmar_ml_status delta_sign(const vmar_ml_trace *t, size_t index,
                                  int *out_sign) {
    *out_sign = 0;
    if (!index) return VMAR_ML_OK;
    vmar_ml_state_view a = { .struct_size = sizeof(a) };
    vmar_ml_state_view b = { .struct_size = sizeof(b) };
    vmar_ml_status s = vmar_ml_trace_get_state(t, index-1, &a);
    if (s != VMAR_ML_OK) return s;
    s = vmar_ml_trace_get_state(t, index, &b);
    if (s != VMAR_ML_OK) return s;
    if ((a.present & VMAR_ML_HAS_LOSS) && (b.present & VMAR_ML_HAS_LOSS)) {
        double d = b.loss - a.loss;
        if (!isfinite(d)) return VMAR_ML_ERR_NUMERIC;
        *out_sign = (d > 0) - (d < 0);
    }
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_regimes_classify(const vmar_ml_trace *t, size_t index,
                                        const vmar_ml_regime_config *c,
                                        vmar_ml_regime_report *out) {
    if (!t || !c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (c->struct_size != sizeof(*c) || out->struct_size != sizeof(*out))
        return VMAR_ML_ERR_ABI;
    if (!valid_config(c)) return VMAR_ML_ERR_ARGUMENT;
    if (!vmar_ml_trace_is_sealed(t)) return VMAR_ML_ERR_STATE;
    if (index >= vmar_ml_trace_state_count(t)) return VMAR_ML_ERR_DIMENSION;

    vmar_ml_metrics m = { .struct_size = sizeof(m) };
    vmar_ml_status s = vmar_ml_metrics_compute(t, index, c->energy_alpha, &m);
    if (s != VMAR_ML_OK) return s;

    vmar_ml_regime_report r = {
        .struct_size = sizeof(r), .k = index,
        .profile_id = VMAR_ML_LEGACY_R_PROFILE,
        .label = VMAR_ML_REGIME_UNDETERMINED,
        .quality = VMAR_ML_DIAGNOSTIC_PARTIAL,
        .metric_available = m.available
    };
    if (!(m.available & VMAR_ML_METRIC_DELTA_LOSS)) {
        r.label = VMAR_ML_REGIME_START_NOT_DIAGNOSABLE;
        r.quality = VMAR_ML_DIAGNOSTIC_UNOBSERVED;
    } else {
        double d = m.delta_loss;
        if (m.available & VMAR_ML_METRIC_GRAD_NORM) {
            double g = m.gradient_norm;
            if (d < -c->tol_delta && g > c->tol_grad_low)
                r.label = VMAR_ML_REGIME_DIRECTED_DESCENT;
            if (fabs(d) <= c->tol_delta && g <= c->tol_grad_low)
                r.label = VMAR_ML_REGIME_PLATEAU;
            if (fabs(d) <= c->tol_delta && g > c->tol_grad_low)
                r.label = VMAR_ML_REGIME_PLATEAU_PRESSURE;
        }
        if (d > c->tol_delta)
            r.label = VMAR_ML_REGIME_LOCAL_REGRESSION;
        if ((m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT) &&
            m.theta_displacement <= c->tol_displacement_low &&
            fabs(d) <= c->tol_delta)
            r.label = VMAR_ML_REGIME_PARAMETER_STABILIZATION;
        if ((m.available & VMAR_ML_METRIC_GRAD_NORM) &&
            (m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT))
            r.quality = VMAR_ML_DIAGNOSTIC_COMPLETE;
    }

    /* Historical R computes oscillation after all per-point rules and may
     * overwrite any previously assigned label, including an unavailable one.
     */
    if (index + 1 >= c->oscillation_window) {
        size_t first = index + 1 - c->oscillation_window;
        int prev = 0;
        for (size_t j = first; j <= index; ++j) {
            int current = 0;
            s = delta_sign(t, j, &current);
            if (s != VMAR_ML_OK) return s;
            if (j > first && prev && current && prev != current)
                ++r.oscillation_sign_changes;
            prev = current;
        }
        if (r.oscillation_sign_changes >= c->oscillation_window/2)
            r.label = VMAR_ML_REGIME_OSCILLATION;
    }
    r.rule_id = vmar_ml_regime_label_name(r.label);
    *out = r;
    return VMAR_ML_OK;
}
