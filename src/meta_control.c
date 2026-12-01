#include "vmar_ml/meta_control.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char *const policy_names[] = {
    "conservadora", "reactiva", "agresiva"
};
static const char *const mode_names[] = {"local", "recursivo"};
static const char *const event_names[] = {
    "frontera_gradiente_alto", "frontera_meseta_presion",
    "frontera_retroceso", "frontera_oscilacion", "sin_frontera",
    "frontera_estabilizacion_parametrica", "frontera_energia_alta",
    "inicio_no_diagnosticable", "evento_desconocido"
};
static const char *const action_names[] = {
    "reducir_eta_por_gradiente", "control_fino_eta",
    "reducir_eta_por_retroceso", "amortiguar_eta", "mantener_o_liberar_eta",
    "evaluar_parada", "reducir_tension_aprendizaje", "observar",
    "mantener_eta"
};
static const char *const regime_names[] = {
    "inicio_no_diagnosticable", "descenso_dirigido", "meseta_con_presion",
    "retroceso_local", "estabilizacion_parametrica"
};
static const char *const severity_names[] = {"baja", "media", "alta"};

static int valid_policy(vmar_ml_mc_policy p) {
    return p >= VMAR_ML_MC_CONSERVATIVE && p <= VMAR_ML_MC_AGGRESSIVE;
}
static int valid_mode(vmar_ml_mc_eta_mode m) {
    return m == VMAR_ML_MC_LOCAL || m == VMAR_ML_MC_RECURSIVE;
}
static int valid_event(vmar_ml_mc_event e) {
    return e >= VMAR_ML_MC_HIGH_GRADIENT && e <= VMAR_ML_MC_UNKNOWN_EVENT;
}

const char *vmar_ml_mc_policy_id(vmar_ml_mc_policy p) {
    return valid_policy(p) ? policy_names[p] : NULL;
}
const char *vmar_ml_mc_mode_id(vmar_ml_mc_eta_mode m) {
    return valid_mode(m) ? mode_names[m] : NULL;
}
const char *vmar_ml_mc_event_id(vmar_ml_mc_event e) {
    return valid_event(e) ? event_names[e] : NULL;
}
const char *vmar_ml_mc_regime_id(vmar_ml_mc_regime r) {
    return r >= VMAR_ML_MC_REGIME_START && r <= VMAR_ML_MC_REGIME_STABILIZATION
        ? regime_names[r] : NULL;
}
const char *vmar_ml_mc_severity_id(vmar_ml_mc_severity s) {
    return s >= VMAR_ML_MC_SEVERITY_LOW && s <= VMAR_ML_MC_SEVERITY_HIGH
        ? severity_names[s] : NULL;
}

vmar_ml_status vmar_ml_mc_policy_legacy(vmar_ml_mc_policy policy,
                                       vmar_ml_mc_eta_mode mode,
                                       vmar_ml_mc_policy_config *out) {
    static const double legacy_factors[3][VMAR_ML_MC_EVENT_COUNT] = {
        {0.7, 0.9, 0.6, 0.5, 1.0, 0.9, 0.9, 1.0},
        {0.6, 0.8, 0.5, 0.4, 1.02, 0.8, 0.8, 1.0},
        {0.5, 0.65, 0.4, 0.3, 1.05, 0.65, 0.65, 1.0}
    };
    if (!out || out->struct_size != sizeof(*out) || !valid_policy(policy)
        || !valid_mode(mode)) return VMAR_ML_ERR_ARGUMENT;
    vmar_ml_mc_policy_config temp = {0};
    temp.struct_size = sizeof(temp);
    temp.contract_version = VMAR_ML_MC_CONTRACT_VERSION;
    temp.policy = policy;
    temp.mode = mode;
    temp.eta_base = 0.03;
    temp.eta_min = 1e-5;
    temp.eta_max = 0.1;
    temp.tol_delta = 1e-4;
    temp.tol_grad_high = 0.5;
    temp.tol_grad_low = 0.01;
    temp.tol_velocity_low = 1e-4;
    memcpy(temp.factor, legacy_factors[policy], sizeof(temp.factor));
    *out = temp;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_mc_validate_policy(const vmar_ml_mc_policy_config *cfg) {
    if (!cfg || cfg->struct_size != sizeof(*cfg)
        || cfg->contract_version != VMAR_ML_MC_CONTRACT_VERSION
        || !valid_policy(cfg->policy) || !valid_mode(cfg->mode))
        return VMAR_ML_ERR_ARGUMENT;
    if (!isfinite(cfg->eta_base) || cfg->eta_base <= 0.0
        || !isfinite(cfg->eta_min) || cfg->eta_min <= 0.0
        || !isfinite(cfg->eta_max) || cfg->eta_max <= cfg->eta_min
        || cfg->eta_base < cfg->eta_min || cfg->eta_base > cfg->eta_max)
        return VMAR_ML_ERR_NUMERIC;
    if (!isfinite(cfg->tol_delta) || cfg->tol_delta < 0.0
        || !isfinite(cfg->tol_grad_high) || cfg->tol_grad_high < 0.0
        || !isfinite(cfg->tol_grad_low) || cfg->tol_grad_low < 0.0
        || !isfinite(cfg->tol_velocity_low) || cfg->tol_velocity_low < 0.0)
        return VMAR_ML_ERR_NUMERIC;
    for (size_t i = 0; i < VMAR_ML_MC_EVENT_COUNT; ++i)
        if (!isfinite(cfg->factor[i]) || cfg->factor[i] <= 0.0)
            return VMAR_ML_ERR_NUMERIC;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_mc_classify_online(const vmar_ml_mc_policy_config *cfg,
                                        const vmar_ml_mc_observation *obs,
                                        vmar_ml_mc_classification *out) {
    vmar_ml_status status = vmar_ml_mc_validate_policy(cfg);
    if (status != VMAR_ML_OK) return status;
    if (!obs || !out || obs->struct_size != sizeof(*obs)
        || out->struct_size != sizeof(*out)
        || (obs->has_previous_loss != 0 && obs->has_previous_loss != 1))
        return VMAR_ML_ERR_ARGUMENT;
    if (!isfinite(obs->loss) || !isfinite(obs->gradient_norm)
        || obs->gradient_norm < 0.0 || !isfinite(obs->parameter_velocity)
        || obs->parameter_velocity < 0.0 ||
        (obs->has_previous_loss && !isfinite(obs->previous_loss)))
        return VMAR_ML_ERR_NUMERIC;
    vmar_ml_mc_classification result = {0};
    result.struct_size = sizeof(result);
    result.event = VMAR_ML_MC_NOT_DIAGNOSABLE;
    result.regime = VMAR_ML_MC_REGIME_START;
    result.severity = VMAR_ML_MC_SEVERITY_LOW;
    if (obs->has_previous_loss) {
        const double delta = obs->loss - obs->previous_loss;
        if (!isfinite(delta)) return VMAR_ML_ERR_NUMERIC;
        result.has_delta_loss = 1;
        result.delta_loss = delta;
        result.event = VMAR_ML_MC_NO_FRONTIER;
        result.regime = VMAR_ML_MC_REGIME_DESCENT;
        if (obs->gradient_norm >= cfg->tol_grad_high) {
            result.event = VMAR_ML_MC_HIGH_GRADIENT;
            result.severity = VMAR_ML_MC_SEVERITY_HIGH;
        }
        if (fabs(delta) <= cfg->tol_delta && obs->gradient_norm > cfg->tol_grad_low) {
            result.event = VMAR_ML_MC_PLATEAU_PRESSURE;
            result.regime = VMAR_ML_MC_REGIME_PLATEAU;
            result.severity = VMAR_ML_MC_SEVERITY_MEDIUM;
        }
        if (delta > cfg->tol_delta) {
            result.event = VMAR_ML_MC_REGRESSION;
            result.regime = VMAR_ML_MC_REGIME_REGRESSION;
            result.severity = VMAR_ML_MC_SEVERITY_HIGH;
        }
        if (fabs(delta) <= cfg->tol_delta && obs->gradient_norm <= cfg->tol_grad_low
            && obs->parameter_velocity <= cfg->tol_velocity_low) {
            result.event = VMAR_ML_MC_PARAMETER_STABILIZATION;
            result.regime = VMAR_ML_MC_REGIME_STABILIZATION;
            result.severity = VMAR_ML_MC_SEVERITY_MEDIUM;
        }
    }
    *out = result;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_mc_decide(const vmar_ml_mc_policy_config *cfg,
                                vmar_ml_mc_event event, double eta_previous,
                                vmar_ml_mc_decision *out) {
    vmar_ml_status status = vmar_ml_mc_validate_policy(cfg);
    if (status != VMAR_ML_OK) return status;
    if (!out || out->struct_size != sizeof(*out) || !valid_event(event))
        return VMAR_ML_ERR_ARGUMENT;
    if (!isfinite(eta_previous) || eta_previous <= 0.0)
        return VMAR_ML_ERR_NUMERIC;
    double ref = cfg->mode == VMAR_ML_MC_LOCAL ? cfg->eta_base : eta_previous;
    double factor = event == VMAR_ML_MC_UNKNOWN_EVENT ? 1.0 : cfg->factor[event];
    double proposed = ref * factor;
    if (!isfinite(proposed)) return VMAR_ML_ERR_NUMERIC;
    if (proposed < cfg->eta_min) proposed = cfg->eta_min;
    if (proposed > cfg->eta_max) proposed = cfg->eta_max;
    vmar_ml_mc_decision temp = {0};
    temp.struct_size = sizeof(temp);
    temp.event = event;
    temp.event_id = event_names[event];
    temp.action_id = action_names[event];
    temp.eta_reference = ref;
    temp.factor = factor;
    temp.eta_proposed = proposed;
    *out = temp;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_mc_grid_legacy(vmar_ml_mc_grid_item *out,
                                     size_t capacity, size_t *required) {
    if (!required) return VMAR_ML_ERR_ARGUMENT;
    if (out == NULL && capacity == 0) {
        *required = 18;
        return VMAR_ML_OK;
    }
    if (!out || capacity < 18) return VMAR_ML_ERR_CAPACITY;
    size_t n = 0;
    const double thresholds[] = {0.4, 0.5, 0.7};
    for (size_t i = 0; i < 3; ++i) {
        for (int mode = 0; mode < 2; ++mode) {
            for (int policy = 0; policy < 3; ++policy) {
                vmar_ml_mc_grid_item item = {0};
                item.struct_size = sizeof(item);
                item.row_index = n + 1;
                item.config.struct_size = sizeof(item.config);
                vmar_ml_status s = vmar_ml_mc_policy_legacy(
                    (vmar_ml_mc_policy)policy, (vmar_ml_mc_eta_mode)mode,
                    &item.config);
                if (s != VMAR_ML_OK) return s;
                item.config.eta_max = 0.08;
                item.config.tol_grad_high = thresholds[i];
                out[n++] = item;
            }
        }
    }
    *required = n;
    return VMAR_ML_OK;
}

static double metric(const vmar_ml_mc_rank_arm *arm, int column,
                     double improvement) {
    switch (column) {
        case 0: return arm->loss_final;
        case 1: return arm->reduction_rel;
        case 2: return arm->grad_final;
        case 3: return arm->prop_eta_min;
        case 4: return arm->prop_eta_low;
        case 5: return arm->eta_range;
        default: return improvement;
    }
}

static double normalized(double value, double min, double max, int inverse) {
    double n = (max == min) ? 1.0 : (value - min) / (max - min);
    return inverse ? 1.0 - n : n;
}

static int dominates(const vmar_ml_mc_rank_arm *a,
                     const vmar_ml_mc_rank_arm *b) {
    double av[] = {a->loss_final, a->grad_final, a->prop_eta_min,
                   a->prop_eta_low, a->eta_range, -a->reduction_rel};
    double bv[] = {b->loss_final, b->grad_final, b->prop_eta_min,
                   b->prop_eta_low, b->eta_range, -b->reduction_rel};
    int strict = 0;
    for (size_t j = 0; j < 6; ++j) {
        if (av[j] > bv[j]) return 0;
        if (av[j] < bv[j]) strict = 1;
    }
    return strict;
}

vmar_ml_status vmar_ml_mc_rank(const vmar_ml_mc_rank_arm *arms, size_t count,
                              double baseline_final_loss,
                              vmar_ml_mc_rank_result *out, size_t out_capacity) {
    if (!arms || !out || count == 0 || out_capacity < count)
        return VMAR_ML_ERR_ARGUMENT;
    if (!isfinite(baseline_final_loss) || baseline_final_loss <= 0.0)
        return VMAR_ML_ERR_NUMERIC;
    if (count > SIZE_MAX / sizeof(*out)) return VMAR_ML_ERR_CAPACITY;
    double minima[7], maxima[7];
    for (int c = 0; c < 7; ++c) {
        minima[c] = INFINITY;
        maxima[c] = -INFINITY;
    }
    for (size_t i = 0; i < count; ++i) {
        if (arms[i].struct_size != sizeof(arms[i])
            || out[i].struct_size != sizeof(out[i])
            || !arms[i].arm_id || !arms[i].arm_id[0] || arms[i].comparable != 1)
            return VMAR_ML_ERR_ARGUMENT;
        for (int c = 0; c < 7; ++c) {
            const double v = metric(&arms[i], c, 1.0 - arms[i].loss_final / baseline_final_loss);
            if (!isfinite(v)) return VMAR_ML_ERR_NUMERIC;
            if (v < minima[c]) minima[c] = v;
            if (v > maxima[c]) maxima[c] = v;
        }
        if (arms[i].loss_final < 0.0 || arms[i].grad_final < 0.0
            || arms[i].prop_eta_min < 0.0 || arms[i].prop_eta_min > 1.0
            || arms[i].prop_eta_low < 0.0 || arms[i].prop_eta_low > 1.0
            || arms[i].eta_range < 0.0)
            return VMAR_ML_ERR_NUMERIC;
        for (size_t j = 0; j < i; ++j)
            if (strcmp(arms[i].arm_id, arms[j].arm_id) == 0)
                return VMAR_ML_ERR_DUPLICATE;
    }
    for (int c = 0; c < 7; ++c)
        if (!isfinite(maxima[c] - minima[c])) return VMAR_ML_ERR_NUMERIC;
    vmar_ml_mc_rank_result *temp = calloc(count, sizeof(*temp));
    if (!temp) return VMAR_ML_ERR_ALLOC;
    for (size_t i = 0; i < count; ++i) {
        const double improvement = 1.0 - arms[i].loss_final / baseline_final_loss;
        double n[7];
        for (int c = 0; c < 7; ++c)
            n[c] = normalized(metric(&arms[i], c, improvement),
                              minima[c], maxima[c], c != 1 && c != 6);
        temp[i].struct_size = sizeof(*temp);
        temp[i].improvement_vs_base = improvement;
        temp[i].score_meta = 0.35*n[0] + 0.20*n[1] + 0.15*n[2]
                           + 0.15*n[3] + 0.10*n[4] + 0.05*n[5];
        temp[i].score_opt = 0.30*n[0] + 0.20*n[6] + 0.15*n[1]
                          + 0.10*n[2] + 0.10*n[3] + 0.10*n[4] + 0.05*n[5];
        if (!isfinite(temp[i].score_meta) || !isfinite(temp[i].score_opt)) {
            free(temp);
            return VMAR_ML_ERR_NUMERIC;
        }
        temp[i].pareto = 1;
    }
    for (size_t i = 0; i < count; ++i) {
        temp[i].rank_meta = 1;
        temp[i].rank_opt = 1;
        for (size_t j = 0; j < count; ++j) {
            if (temp[j].score_meta > temp[i].score_meta ||
                (temp[j].score_meta == temp[i].score_meta && j < i))
                ++temp[i].rank_meta;
            if (temp[j].score_opt > temp[i].score_opt ||
                (temp[j].score_opt == temp[i].score_opt && j < i))
                ++temp[i].rank_opt;
            if (j != i && dominates(&arms[j], &arms[i])) temp[i].pareto = 0;
        }
    }
    memcpy(out, temp, count * sizeof(*out));
    free(temp);
    return VMAR_ML_OK;
}
