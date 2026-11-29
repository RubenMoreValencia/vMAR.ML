"""M05 strict paired retrospective descriptions. No policy execution."""

from __future__ import annotations

import ctypes as C
from dataclasses import dataclass

from . import _native as n
from .trace import Trace

COMPARABLE = 0
NO_COMPARABLE = 1
INSUFFICIENT_DATA = 2
EQUIVALENCE_NOT_TESTED = 0


@dataclass(frozen=True)
class EvaluationCase:
    trace: Trace
    architecture_id: str
    cohort_id: str
    split_id: str
    dynamics_mode: str
    integrator_id: str
    policy_id: str
    metric_source_id: str
    seed: int
    attempt_budget: int


@dataclass(frozen=True)
class EvaluationReport:
    baseline_id: str
    candidate_id: str
    comparability: int
    equivalence: int
    mismatch_reasons: int
    available: int
    baseline_n_valid: int
    candidate_n_valid: int
    baseline_observed_attempts: int
    candidate_observed_attempts: int
    baseline_final_loss: float | None
    candidate_final_loss: float | None
    descriptive_difference: float | None
    relative_difference: float | None

    @property
    def comparable(self) -> bool:
        return self.comparability == COMPARABLE

    @property
    def equivalence_tested(self) -> bool:
        return False  # F4/M05 never implements statistical equivalence.


def _case_record(case: EvaluationCase) -> n.EvalCase:
    out = n.new_record(n.EvalCase)
    out.trace_handle = case.trace._alive()
    out.seed = n.check_u64(case.seed, "seed")
    out.attempt_budget = n.check_u64(case.attempt_budget, "attempt_budget")
    for name in ("architecture_id", "cohort_id", "split_id", "dynamics_mode",
                 "integrator_id", "policy_id", "metric_source_id"):
        setattr(out, name, n.encode(getattr(case, name)))
    return out


def evaluate_offline(baseline: EvaluationCase,
                     candidate: EvaluationCase) -> EvaluationReport:
    native = baseline.trace._native
    if native.path != candidate.trace._native.path:
        raise ValueError("paired traces must belong to the same native library")
    b, c = _case_record(baseline), _case_record(candidate)
    out = n.new_record(n.EvalReport)
    # Lock includes metadata retrieval so these ID copies cannot outlive a
    # concurrent native handle release.
    with n._NATIVE_LOCK:
        native.call("evaluate_offline", C.byref(b), C.byref(c), C.byref(out))
        baseline_id = baseline.trace.metadata("run_id")
        candidate_id = candidate.trace.metadata("run_id")
    return EvaluationReport(
        baseline_id=baseline_id, candidate_id=candidate_id,
        comparability=out.comparability, equivalence=out.equivalence,
        mismatch_reasons=out.mismatch_reasons, available=out.available,
        baseline_n_valid=out.baseline_n_valid,
        candidate_n_valid=out.candidate_n_valid,
        baseline_observed_attempts=out.baseline_observed_attempts,
        candidate_observed_attempts=out.candidate_observed_attempts,
        baseline_final_loss=out.baseline_final_loss if out.available & 1 else None,
        candidate_final_loss=out.candidate_final_loss if out.available & 2 else None,
        descriptive_difference=out.descriptive_difference if out.available & 4 else None,
        relative_difference=out.relative_difference if out.available & 8 else None,
    )
