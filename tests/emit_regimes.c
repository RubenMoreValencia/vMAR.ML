#include "m03_fixture.h"

#include <stdio.h>

int main(void) {
    vmar_ml_trace *t = m03_fixture(VMAR_ML_THETA_FULL, SIZE_MAX);
    if (!t) return 1;
    vmar_ml_regime_config r = { .struct_size = sizeof(r) };
    vmar_ml_frontier_config f = { .struct_size = sizeof(f) };
    if (vmar_ml_regime_config_legacy(&r) != VMAR_ML_OK ||
        vmar_ml_frontier_config_legacy(&f) != VMAR_ML_OK) {
        vmar_ml_trace_free(t);
        return 1;
    }
    puts("k,regime,quality,regime_rule,frontier,severity,frontier_rule,energy_threshold");
    for (size_t k = 0; k < M03_COUNT; ++k) {
        vmar_ml_regime_report rr = { .struct_size = sizeof(rr) };
        vmar_ml_frontier_report fr = { .struct_size = sizeof(fr) };
        if (vmar_ml_regimes_classify(t, k, &r, &rr) != VMAR_ML_OK ||
            vmar_ml_frontiers_detect(t, k, &r, &f, &fr) != VMAR_ML_OK ||
            !fr.energy_threshold_available) {
            vmar_ml_trace_free(t);
            return 1;
        }
        printf("%zu,%s,%d,%s,%s,%s,%s,%.17g\n", k,
               vmar_ml_regime_label_name(rr.label), (int)rr.quality,
               rr.rule_id, vmar_ml_frontier_label_name(fr.event),
               vmar_ml_severity_name(fr.severity), fr.rule_id,
               fr.effective_energy_threshold);
    }
    vmar_ml_trace_free(t);
    return 0;
}
