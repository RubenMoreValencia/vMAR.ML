/* ML-MC-F2: observation -> classification -> proposed control, NO execution. */
#include "vmar_ml/meta_control.h"

#include <stdio.h>

int main(void) {
    vmar_ml_mc_policy_config policy = {.struct_size = sizeof(policy)};
    vmar_ml_mc_observation observed = {
        .struct_size = sizeof(observed), .has_previous_loss = 1,
        .loss = .91, .previous_loss = .9,
        .gradient_norm = .6, .parameter_velocity = .004
    };
    vmar_ml_mc_classification cls = {.struct_size = sizeof(cls)};
    vmar_ml_mc_decision proposed = {.struct_size = sizeof(proposed)};
    if (vmar_ml_mc_policy_legacy(VMAR_ML_MC_REACTIVE, VMAR_ML_MC_RECURSIVE,
                                 &policy) != VMAR_ML_OK ||
        vmar_ml_mc_classify_online(&policy, &observed, &cls) != VMAR_ML_OK ||
        vmar_ml_mc_decide(&policy, cls.event, .03, &proposed) != VMAR_ML_OK)
        return 1;
    printf("observed_event=%s regime=%s\n", vmar_ml_mc_event_id(cls.event),
           vmar_ml_mc_regime_id(cls.regime));
    printf("policy=%s mode=%s action=%s eta_proposed=%.8f\n",
           vmar_ml_mc_policy_id(policy.policy), vmar_ml_mc_mode_id(policy.mode),
           proposed.action_id, proposed.eta_proposed);
    puts("engine_application=NOT_PERFORMED receipt=NOT_AVAILABLE");
    return 0;
}
