"""Synthetic M05 strict paired evidence; never a causal effect estimate."""

from vmar_ml import Trace, EvaluationCase, evaluate_offline


def frozen(run_id: str, final_loss: float):
    trace = Trace.create(
        run_id=run_id, variable_id="variable-y", dataset_id="synthetic",
        source_engine="python-example", source_revision="F4.2", loss_definition="mse",
        parameter_count=1, state_capacity=2, attempt_capacity=1,
    )
    trace.append_state(k=0, loss=1.0)
    trace.append_attempt(proposal_id=1, base_k=0, attempts=1,
                         rejected=0, accepted=True,
                         requested_step=0.1, effective_step=0.1)
    trace.append_state(k=1, loss=final_loss)
    trace.seal()
    return trace


def case(trace: Trace, policy: str):
    return EvaluationCase(
        trace=trace, architecture_id="mlp-demo", cohort_id="cohort-demo",
        split_id="test", dynamics_mode="local", integrator_id="fixed",
        policy_id=policy, metric_source_id="loss", seed=41, attempt_budget=2,
    )


with frozen("baseline-fixed", .8) as baseline:
    with frozen("candidate-frozen", .6) as candidate:
        result = evaluate_offline(case(baseline, "baseline"),
                                  case(candidate, "candidate"))
        print(f"comparable={int(result.comparable)} "
              f"difference={result.descriptive_difference:.2f} "
              f"relative={result.relative_difference:.2f} "
              f"equivalence_tested={int(result.equivalence_tested)}")
