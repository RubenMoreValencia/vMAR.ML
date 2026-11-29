"""Run after installing ./python and setting VMAR_ML_LIBRARY_PATH."""

from vmar_ml import Trace, compute_metrics, classify_regime, detect_frontier


with Trace.create(
    run_id="python-frozen-01", variable_id="variable-y", dataset_id="synthetic",
    source_engine="python-example", source_revision="F4.2", loss_definition="mse",
    parameter_count=2, state_capacity=2, attempt_capacity=1,
    theta_capture="full",
) as trace:
    trace.append_state(k=0, loss=1.0, gradient_norm=0.5,
                       theta=[0.0, 0.0], learning_time=0.0)
    trace.append_attempt(proposal_id=1, base_k=0, attempts=1, rejected=0,
                         accepted=True, requested_step=0.1, effective_step=0.1)
    trace.append_state(k=1, loss=0.8, gradient_norm=0.1,
                       theta=[0.3, 0.4], learning_time=0.1)
    trace.seal()

    m = compute_metrics(trace, 1)
    regime = classify_regime(trace, 1)
    frontier = detect_frontier(trace, 1)
    print(f"states={trace.counts()[0]} delta_loss={m.delta_loss:.2f} "
          f"theta_displacement={m.theta_displacement:.2f}")
    print(f"regime={regime.rule_id} frontier={frontier.rule_id}")
