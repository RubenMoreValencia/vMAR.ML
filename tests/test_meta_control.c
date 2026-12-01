#include "vmar_ml/meta_control.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int almost(double x, double y) {
    return isfinite(x) && isfinite(y)
        && fabs(x - y) <= 1e-12 + 1e-10 * fmax(fabs(x), fabs(y));
}

int main(void) {
    vmar_ml_mc_policy_config cfg = {.struct_size = sizeof(cfg)};
    assert(vmar_ml_mc_policy_legacy(VMAR_ML_MC_REACTIVE, VMAR_ML_MC_RECURSIVE,
                                   &cfg) == VMAR_ML_OK);
    assert(cfg.contract_version == VMAR_ML_MC_CONTRACT_VERSION);
    assert(vmar_ml_mc_validate_policy(&cfg) == VMAR_ML_OK);

    vmar_ml_mc_decision d = {.struct_size = sizeof(d)};
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_NO_FRONTIER, .03, &d) == VMAR_ML_OK);
    assert(almost(d.eta_proposed, .0306));
    assert(strcmp(d.action_id, "mantener_o_liberar_eta") == 0);
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_HIGH_GRADIENT, d.eta_proposed, &d)
           == VMAR_ML_OK);
    assert(almost(d.eta_proposed, .01836));

    cfg.mode = VMAR_ML_MC_LOCAL;
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_HIGH_GRADIENT, .0306, &d)
           == VMAR_ML_OK);
    assert(almost(d.eta_reference, .03) && almost(d.eta_proposed, .018));
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_UNKNOWN_EVENT, .02, &d) == VMAR_ML_OK);
    assert(strcmp(d.action_id, "mantener_eta") == 0 && almost(d.factor, 1.0));

    vmar_ml_mc_observation obs = {.struct_size = sizeof(obs),
                                  .loss = 1.00005, .previous_loss = 1.0,
                                  .gradient_norm = .7, .parameter_velocity = .02,
                                  .has_previous_loss = 1};
    vmar_ml_mc_classification c = {.struct_size = sizeof(c)};
    assert(vmar_ml_mc_classify_online(&cfg, &obs, &c) == VMAR_ML_OK);
    assert(c.event == VMAR_ML_MC_PLATEAU_PRESSURE); /* overrides high gradient */
    assert(c.regime == VMAR_ML_MC_REGIME_PLATEAU);
    obs.loss = 1.02;
    assert(vmar_ml_mc_classify_online(&cfg, &obs, &c) == VMAR_ML_OK);
    assert(c.event == VMAR_ML_MC_REGRESSION); /* overrides high gradient */
    obs.loss = 1.0; obs.gradient_norm = .005; obs.parameter_velocity = .00005;
    assert(vmar_ml_mc_classify_online(&cfg, &obs, &c) == VMAR_ML_OK);
    assert(c.event == VMAR_ML_MC_PARAMETER_STABILIZATION);
    obs.has_previous_loss = 0;
    assert(vmar_ml_mc_classify_online(&cfg, &obs, &c) == VMAR_ML_OK);
    assert(!c.has_delta_loss && c.event == VMAR_ML_MC_NOT_DIAGNOSABLE);

    vmar_ml_mc_grid_item grid[18] = {{0}};
    size_t count = 0;
    assert(vmar_ml_mc_grid_legacy(NULL, 0, &count) == VMAR_ML_OK && count == 18);
    assert(vmar_ml_mc_grid_legacy(grid, 18, &count) == VMAR_ML_OK);
    assert(grid[0].config.policy == VMAR_ML_MC_CONSERVATIVE);
    assert(grid[1].config.policy == VMAR_ML_MC_REACTIVE);
    assert(grid[3].config.mode == VMAR_ML_MC_RECURSIVE);
    assert(almost(grid[17].config.tol_grad_high, .7));
    assert(almost(grid[17].config.eta_max, .08));

    vmar_ml_mc_rank_arm a[5] = {
        {sizeof(a[0]), "ARM_A", 1, .8, .6, .4, .1, .2, .01},
        {sizeof(a[0]), "ARM_B", 1, .65, .48, .2, .45, .55, .03},
        {sizeof(a[0]), "ARM_C", 1, .95, .8, .55, .05, .12, .04},
        {sizeof(a[0]), "ARM_D", 1, 1.1, .2, .8, .7, .78, .08},
        {sizeof(a[0]), "ARM_E", 1, .75, .65, .3, .15, .14, .02}
    };
    vmar_ml_mc_rank_result rank[5] = {{.struct_size = sizeof(rank[0])},
                                      {.struct_size = sizeof(rank[0])},
                                      {.struct_size = sizeof(rank[0])},
                                      {.struct_size = sizeof(rank[0])},
                                      {.struct_size = sizeof(rank[0])}};
    assert(vmar_ml_mc_rank(a, 5, 1.0, rank, 5) == VMAR_ML_OK);
    assert(almost(rank[0].score_meta, .743006993006993));
    assert(rank[0].rank_meta == 2 && rank[0].rank_opt == 3 && rank[0].pareto);
    assert(almost(rank[4].score_opt, .8091644466644468));
    assert(rank[4].rank_meta == 1 && rank[4].rank_opt == 1 && rank[4].pareto);
    assert(rank[3].rank_meta == 5 && rank[3].rank_opt == 5 && !rank[3].pareto);

    /* Negative cases: no output mutation or implicit application. */
    const vmar_ml_mc_decision last_decision = d;
    assert(vmar_ml_mc_policy_legacy((vmar_ml_mc_policy)77, VMAR_ML_MC_LOCAL,
                                   &cfg) == VMAR_ML_ERR_ARGUMENT);
    cfg.eta_base = 0;
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_NO_FRONTIER, .03, &d)
           == VMAR_ML_ERR_NUMERIC);
    assert(memcmp(&d, &last_decision, sizeof(d)) == 0);
    cfg.eta_base = .03;
    cfg.eta_max = cfg.eta_min;
    assert(vmar_ml_mc_validate_policy(&cfg) == VMAR_ML_ERR_NUMERIC);
    cfg.eta_max = .1;
    assert(vmar_ml_mc_decide(&cfg, VMAR_ML_MC_NO_FRONTIER, -.01, &d)
           == VMAR_ML_ERR_NUMERIC);
    cfg.mode = (vmar_ml_mc_eta_mode)99;
    assert(vmar_ml_mc_validate_policy(&cfg) == VMAR_ML_ERR_ARGUMENT);
    cfg.mode = VMAR_ML_MC_LOCAL;
    assert(vmar_ml_mc_grid_legacy(grid, 0, &count) == VMAR_ML_ERR_CAPACITY);
    assert(vmar_ml_mc_rank(a, 5, 1.0, rank, 0) == VMAR_ML_ERR_ARGUMENT);
    a[1].comparable = 0;
    assert(vmar_ml_mc_rank(a, 5, 1.0, rank, 5) == VMAR_ML_ERR_ARGUMENT);
    assert(rank[0].rank_meta == 2); /* unchanged on failed rank */
    a[1].comparable = 1;
    a[1].loss_final = NAN;
    assert(vmar_ml_mc_rank(a, 5, 1.0, rank, 5) == VMAR_ML_ERR_NUMERIC);
    assert(rank[0].rank_meta == 2);

    puts("test_meta_control PASS");
    return 0;
}
