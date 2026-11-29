#include "m03_fixture.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
    return 1; \
} } while (0)

static int test_historical_regime_precedence(void) {
    vmar_ml_trace *t = m03_fixture(VMAR_ML_THETA_FULL, SIZE_MAX);
    CHECK(t != NULL);
    vmar_ml_regime_config c = { .struct_size = sizeof(c) };
    CHECK(vmar_ml_regime_config_legacy(&c) == VMAR_ML_OK);
    CHECK(!strcmp(c.profile_id, VMAR_ML_LEGACY_R_PROFILE));
    CHECK(c.tol_delta == 1e-4);
    CHECK(c.tol_grad_low == 1e-2);
    CHECK(c.tol_displacement_low == 1e-4);
    CHECK(c.oscillation_window == 5);
    const vmar_ml_regime_label expected[] = {
        VMAR_ML_REGIME_START_NOT_DIAGNOSABLE,
        VMAR_ML_REGIME_DIRECTED_DESCENT,
        VMAR_ML_REGIME_PLATEAU,
        VMAR_ML_REGIME_PLATEAU_PRESSURE,
        VMAR_ML_REGIME_LOCAL_REGRESSION,
        VMAR_ML_REGIME_PARAMETER_STABILIZATION,
        VMAR_ML_REGIME_DIRECTED_DESCENT,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION,
        VMAR_ML_REGIME_OSCILLATION
    };
    for (size_t k = 0; k < M03_COUNT; ++k) {
        vmar_ml_regime_report r = { .struct_size = sizeof(r) };
        CHECK(vmar_ml_regimes_classify(t, k, &c, &r) == VMAR_ML_OK);
        CHECK(r.label == expected[k]);
        CHECK(r.k == k);
        CHECK(!strcmp(r.rule_id, vmar_ml_regime_label_name(expected[k])));
        CHECK(!strcmp(r.profile_id, VMAR_ML_LEGACY_R_PROFILE));
        CHECK(r.quality == (k ? VMAR_ML_DIAGNOSTIC_COMPLETE :
                               VMAR_ML_DIAGNOSTIC_UNOBSERVED));
        if (k == 7) CHECK(r.oscillation_sign_changes >= 2);
    }
    CHECK(vmar_ml_regime_label_name((vmar_ml_regime_label)-1) == NULL);
    vmar_ml_trace_free(t);
    return 0;
}

static int test_historical_frontier_precedence(void) {
    vmar_ml_trace *t = m03_fixture(VMAR_ML_THETA_FULL, SIZE_MAX);
    CHECK(t != NULL);
    vmar_ml_regime_config c = { .struct_size = sizeof(c) };
    vmar_ml_frontier_config f = { .struct_size = sizeof(f) };
    CHECK(vmar_ml_regime_config_legacy(&c) == VMAR_ML_OK);
    CHECK(vmar_ml_frontier_config_legacy(&f) == VMAR_ML_OK);
    CHECK(f.energy_mode == VMAR_ML_ENERGY_THRESHOLD_QUANTILE_R7);
    CHECK(f.energy_quantile == .90);

    const size_t ks[] = {0, 1, 3, 4, 5, 7, 11, 12};
    const vmar_ml_frontier_label expected[] = {
        VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE,
        VMAR_ML_FRONTIER_NONE,
        VMAR_ML_FRONTIER_PLATEAU_PRESSURE,
        VMAR_ML_FRONTIER_REGRESSION,
        VMAR_ML_FRONTIER_PARAMETER_STABILIZATION,
        VMAR_ML_FRONTIER_OSCILLATION,
        VMAR_ML_FRONTIER_HIGH_GRADIENT,
        VMAR_ML_FRONTIER_HIGH_ENERGY
    };
    for (size_t j = 0; j < sizeof(ks)/sizeof(ks[0]); ++j) {
        vmar_ml_frontier_report r = { .struct_size = sizeof(r) };
        CHECK(vmar_ml_frontiers_detect(t, ks[j], &c, &f, &r) == VMAR_ML_OK);
        CHECK(r.event == expected[j]);
        CHECK(!strcmp(r.rule_id, vmar_ml_frontier_label_name(r.event)));
        CHECK(r.energy_threshold_available);
        CHECK(r.effective_energy_threshold > .82);
        CHECK(r.effective_energy_threshold < 1.001);
        CHECK(r.severity == (r.event == VMAR_ML_FRONTIER_HIGH_ENERGY ||
            r.event == VMAR_ML_FRONTIER_PLATEAU_PRESSURE ?
            VMAR_ML_SEVERITY_MEDIUM :
            (r.event == VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE ||
             r.event == VMAR_ML_FRONTIER_NONE ||
             r.event == VMAR_ML_FRONTIER_PARAMETER_STABILIZATION ?
                VMAR_ML_SEVERITY_LOW : VMAR_ML_SEVERITY_HIGH)));
    }
    CHECK(!strcmp(vmar_ml_severity_name(VMAR_ML_SEVERITY_HIGH), "alta"));
    CHECK(vmar_ml_severity_name((vmar_ml_severity)123) == NULL);
    CHECK(vmar_ml_frontier_label_name((vmar_ml_frontier_label)123) == NULL);

    /* A fixed threshold of zero has final precedence over gradient alarms
     * except for a directed-descent regime, exactly as historical R.
     */
    f.energy_mode = VMAR_ML_ENERGY_THRESHOLD_FIXED;
    f.energy_threshold = 0;
    vmar_ml_frontier_report r = { .struct_size = sizeof(r) };
    CHECK(vmar_ml_frontiers_detect(t, 4, &c, &f, &r) == VMAR_ML_OK);
    CHECK(r.event == VMAR_ML_FRONTIER_HIGH_ENERGY);
    CHECK(vmar_ml_frontiers_detect(t, 1, &c, &f, &r) == VMAR_ML_OK);
    CHECK(r.event == VMAR_ML_FRONTIER_NONE);
    f.energy_threshold = 10;
    CHECK(vmar_ml_frontiers_detect(t, 12, &c, &f, &r) == VMAR_ML_OK);
    CHECK(r.event == VMAR_ML_FRONTIER_HIGH_GRADIENT);
    vmar_ml_trace_free(t);
    return 0;
}

static int test_missingness_and_atomic_errors(void) {
    vmar_ml_regime_config c = { .struct_size = sizeof(c) };
    vmar_ml_frontier_config f = { .struct_size = sizeof(f) };
    CHECK(vmar_ml_regime_config_legacy(&c) == VMAR_ML_OK);
    CHECK(vmar_ml_frontier_config_legacy(&f) == VMAR_ML_OK);
    vmar_ml_trace *t = m03_fixture(VMAR_ML_THETA_NONE, SIZE_MAX);
    CHECK(t != NULL);
    vmar_ml_regime_report r = { .struct_size = sizeof(r), .k = 999 };
    CHECK(vmar_ml_regimes_classify(t, 5, &c, &r) == VMAR_ML_OK);
    CHECK(r.label == VMAR_ML_REGIME_PLATEAU);
    CHECK(r.quality == VMAR_ML_DIAGNOSTIC_PARTIAL);
    CHECK(!(r.metric_available & VMAR_ML_METRIC_THETA_DISPLACEMENT));
    CHECK(vmar_ml_regimes_classify(t, M03_COUNT, &c, &r) == VMAR_ML_ERR_DIMENSION);
    CHECK(r.k == 5);
    c.tol_delta = -1;
    CHECK(vmar_ml_regimes_classify(t, 3, &c, &r) == VMAR_ML_ERR_ARGUMENT);
    CHECK(r.k == 5);
    c.tol_delta = 1e-4;
    c.oscillation_window = 1;
    CHECK(vmar_ml_regimes_classify(t, 3, &c, &r) == VMAR_ML_ERR_ARGUMENT);
    c.oscillation_window = 5;
    c.profile_id = "vMAR-memory-gradient";
    CHECK(vmar_ml_regimes_classify(t, 3, &c, &r) == VMAR_ML_ERR_ARGUMENT);
    c.profile_id = VMAR_ML_LEGACY_R_PROFILE;
    c.struct_size = 0;
    CHECK(vmar_ml_regimes_classify(t, 3, &c, &r) == VMAR_ML_ERR_ABI);
    c.struct_size = sizeof(c);

    vmar_ml_frontier_report fr = { .struct_size = sizeof(fr), .k = 999 };
    f.energy_quantile = 1.1;
    CHECK(vmar_ml_frontiers_detect(t, 3, &c, &f, &fr) == VMAR_ML_ERR_ARGUMENT);
    CHECK(fr.k == 999);
    f.energy_quantile = .90;
    CHECK(vmar_ml_frontiers_detect(t, 3, &c, &f, &fr) == VMAR_ML_OK);
    CHECK(fr.k == 3);
    CHECK(fr.energy_threshold_available == 1);
    vmar_ml_trace_free(t);

    t = m03_fixture(VMAR_ML_THETA_FULL, 3);
    CHECK(t != NULL);
    CHECK(vmar_ml_regimes_classify(t, 3, &c, &r) == VMAR_ML_OK);
    CHECK(r.label == VMAR_ML_REGIME_UNDETERMINED);
    CHECK(r.quality == VMAR_ML_DIAGNOSTIC_PARTIAL);
    vmar_ml_trace_free(t);
    return 0;
}

static int test_no_energy_quantile_is_not_zero(void) {
    vmar_ml_trace_config cfg = {
        .struct_size = sizeof(cfg), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 2, .attempt_capacity = 1,
        .theta_capture = VMAR_ML_THETA_NONE, .run_id = "no-grad",
        .variable_id = "x", .dataset_id = "missingness",
        .source_engine = "synthetic", .source_revision = "F3.2",
        .loss_definition = "illustrative"
    };
    vmar_ml_trace *t = NULL;
    CHECK(vmar_ml_trace_create(&cfg, &t) == VMAR_ML_OK);
    for (size_t k = 0; k < 2; ++k) {
        if (k) {
            vmar_ml_attempt_summary a = {
                .struct_size = sizeof(a), .proposal_id = 1, .base_k = 0,
                .attempts = 1, .accepted = 1, .requested_step = .1,
                .effective_step = .1
            };
            CHECK(vmar_ml_trace_append_attempt(t, &a) == VMAR_ML_OK);
        }
        vmar_ml_state_input s = {
            .struct_size = sizeof(s), .k = k, .present = VMAR_ML_HAS_LOSS,
            .loss = 1.0 + .2*(double)k
        };
        CHECK(vmar_ml_trace_append_state(t, &s) == VMAR_ML_OK);
    }
    vmar_ml_regime_config c = { .struct_size = sizeof(c) };
    vmar_ml_frontier_config f = { .struct_size = sizeof(f) };
    CHECK(vmar_ml_regime_config_legacy(&c) == VMAR_ML_OK);
    CHECK(vmar_ml_frontier_config_legacy(&f) == VMAR_ML_OK);
    vmar_ml_frontier_report r = { .struct_size = sizeof(r), .k = 456 };
    CHECK(vmar_ml_frontiers_detect(t, 1, &c, &f, &r) == VMAR_ML_ERR_STATE);
    CHECK(r.k == 456);
    CHECK(vmar_ml_trace_seal(t) == VMAR_ML_OK);
    CHECK(vmar_ml_frontiers_detect(t, 1, &c, &f, &r) == VMAR_ML_OK);
    CHECK(r.event == VMAR_ML_FRONTIER_REGRESSION);
    CHECK(r.energy_threshold_available == 0);
    CHECK(!(r.metric_available & VMAR_ML_METRIC_ENERGY_PROXY));
    CHECK(r.effective_energy_threshold == 0);
    CHECK(vmar_ml_frontiers_detect(t, 0, &c, &f, &r) == VMAR_ML_OK);
    CHECK(r.event == VMAR_ML_FRONTIER_START_NOT_DIAGNOSABLE);
    vmar_ml_trace_free(t);
    return 0;
}

int main(void) {
    if (test_historical_regime_precedence()) return 1;
    if (test_historical_frontier_precedence()) return 1;
    if (test_missingness_and_atomic_errors()) return 1;
    if (test_no_energy_quantile_is_not_zero()) return 1;
    puts("test_regimes PASS");
    return 0;
}
