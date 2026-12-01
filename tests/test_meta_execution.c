#include "vmar_ml/meta_execution.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct mock_engine {
    double theta[2];
    int reject, fail, calls;
} mock_engine;

static vmar_ml_status mock_observe(void *context, double *theta, size_t n,
                                   double *loss, double *grad) {
    mock_engine *m = context;
    if (n != 2) return VMAR_ML_ERR_DIMENSION;
    theta[0] = m->theta[0]; theta[1] = m->theta[1];
    *loss = (theta[0]-.8)*(theta[0]-.8)+(theta[1]-.2)*(theta[1]-.2);
    *grad = hypot(2*(theta[0]-.8), 2*(theta[1]-.2));
    return VMAR_ML_OK;
}

static vmar_ml_status mock_apply(void *context, double eta,
                                 vmar_ml_mc_engine_reply *reply) {
    mock_engine *m = context;
    ++m->calls;
    if (m->fail) return VMAR_ML_ERR_STATE;
    reply->accepted = !m->reject;
    if (reply->accepted) {
        m->theta[0] -= eta * 2.0*(m->theta[0]-.8);
        m->theta[1] -= eta * 2.0*(m->theta[1]-.2);
        reply->eta_applied = eta;
        reply->effective_step = 1.0;
        reply->field_evaluations = 1;
    } else reply->rejected_attempts = 1;
    return VMAR_ML_OK;
}

int main(void) {
    vmar_ml_mc_policy_config policy = {.struct_size = sizeof(policy)};
    assert(vmar_ml_mc_policy_legacy(VMAR_ML_MC_REACTIVE, VMAR_ML_MC_RECURSIVE,
                                   &policy) == VMAR_ML_OK);
    vmar_ml_mc_decision decision = {.struct_size = sizeof(decision)};
    assert(vmar_ml_mc_decide(&policy, VMAR_ML_MC_NO_FRONTIER, .03, &decision)
           == VMAR_ML_OK);
    mock_engine model = {.theta = {-.35, .4}};
    vmar_ml_mc_engine_adapter adapter = {
        .struct_size = sizeof(adapter), .engine_context = &model,
        .parameter_count = 2, .observe = mock_observe, .apply = mock_apply
    };
    double before[2] = {-999, -999}, after[2] = {-999, -999};
    vmar_ml_mc_application_receipt receipt = {.struct_size = sizeof(receipt)};
    assert(vmar_ml_mc_execute(&adapter, &decision, 1, before, after, 2, &receipt)
           == VMAR_ML_OK);
    assert(model.calls == 1 && receipt.accepted && receipt.eta_applied_available);
    assert(receipt.confirmed_step_candidate == 1);
    assert(fabs(receipt.eta_applied - .0306) < 1e-13);
    assert(fabs(receipt.theta_displacement-hypot(after[0]-before[0],
                                               after[1]-before[1])) < 1e-14);
    assert(receipt.loss_after < receipt.loss_before);
    const double last_0 = model.theta[0], last_1 = model.theta[1];
    model.reject = 1;
    assert(vmar_ml_mc_execute(&adapter, &decision, 2, before, after, 2, &receipt)
           == VMAR_ML_OK);
    assert(!receipt.accepted && !receipt.eta_applied_available);
    assert(receipt.rejected_attempts == 1 && receipt.theta_displacement == 0.0);
    assert(model.theta[0] == last_0 && model.theta[1] == last_1);
    model.reject = 0;
    model.fail = 1;
    vmar_ml_mc_application_receipt old = receipt;
    double old_before[2] = {before[0], before[1]};
    assert(vmar_ml_mc_execute(&adapter, &decision, 3, before, after, 2, &receipt)
           == VMAR_ML_ERR_STATE);
    assert(memcmp(&receipt, &old, sizeof(receipt)) == 0);
    assert(memcmp(before, old_before, sizeof(before)) == 0);
    model.fail = 0;
    assert(vmar_ml_mc_execute(&adapter, &decision, 0, before, after, 2, &receipt)
           == VMAR_ML_ERR_ARGUMENT);
    assert(vmar_ml_mc_execute(&adapter, &decision, 3, before, before, 2, &receipt)
           == VMAR_ML_ERR_ARGUMENT);
    assert(vmar_ml_mc_execute(&adapter, &decision, 3, before, after, 1, &receipt)
           == VMAR_ML_ERR_ARGUMENT);
    assert(model.calls == 3);
    puts("test_meta_execution PASS");
    return 0;
}
