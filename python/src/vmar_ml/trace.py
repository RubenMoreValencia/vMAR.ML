"""M01 confirmed trajectories; all scientific state lives in C23."""

from __future__ import annotations

import ctypes as C
from dataclasses import dataclass
from typing import Sequence

from . import _native as n
from ._errors import ClosedResourceError

HAS_LOSS = 1 << 0
HAS_GRAD_NORM = 1 << 1
HAS_ETA = 1 << 2
HAS_INTEGRATOR_STEP = 1 << 3
HAS_MEMORY_NORM = 1 << 4
HAS_LEARNING_TIME = 1 << 5
HAS_OBSERVED_TIME = 1 << 6
HAS_DECISION_TICK = 1 << 7
HAS_THETA = 1 << 8


@dataclass(frozen=True)
class StateView:
    k: int
    present: int
    loss: float | None
    gradient_norm: float | None
    eta: float | None
    integrator_step: float | None
    memory_norm: float | None
    learning_time: float | None
    observed_time: float | None
    decision_tick: int | None
    theta: tuple[float, ...] | None


@dataclass(frozen=True)
class AttemptView:
    proposal_id: int
    base_k: int
    attempts: int
    rejected: int
    field_evaluations: int
    accepted: bool
    requested_step: float
    effective_step: float


class Trace:
    """Owned, generation-protected M01 token. Call close() or use `with`."""

    def __init__(self, native: n.Native, handle: int):
        self._native = native
        self._handle = handle

    @classmethod
    def create(cls, *, run_id: str, variable_id: str, dataset_id: str,
               source_engine: str, source_revision: str, loss_definition: str,
               parameter_count: int, state_capacity: int,
               attempt_capacity: int = 0, theta_capture: str = "none",
               theta_stride: int = 0, library_path=None) -> Trace:
        native = n.get_native(library_path)
        capture = {"none": 0, "full": 1, "strided": 2}
        if theta_capture not in capture:
            raise ValueError("theta_capture must be none, full, or strided")
        config = n.new_record(n.TraceConfig)
        config.api_version = n.KERNEL_API_VERSION
        config.theta_capture = capture[theta_capture]
        config.parameter_count = n.check_u64(parameter_count, "parameter_count")
        config.state_capacity = n.check_u64(state_capacity, "state_capacity")
        config.attempt_capacity = n.check_u64(attempt_capacity, "attempt_capacity")
        config.theta_stride = n.check_u64(theta_stride, "theta_stride")
        config.run_id = n.encode(run_id)
        config.variable_id = n.encode(variable_id)
        config.dataset_id = n.encode(dataset_id)
        config.source_engine = n.encode(source_engine)
        config.source_revision = n.encode(source_revision)
        config.loss_definition = n.encode(loss_definition)
        handle = n.u64()
        native.call("trace_create", C.byref(config), C.byref(handle))
        return cls(native, handle.value)

    @property
    def closed(self) -> bool:
        return not bool(self._handle)

    def _alive(self) -> int:
        if not self._handle:
            raise ClosedResourceError(n.INVALID_HANDLE, "trace already closed")
        return self._handle

    def __enter__(self) -> Trace:
        self._alive()
        return self

    def __exit__(self, *_):
        self.close()

    def close(self) -> None:
        if self._handle:
            self._native.call("trace_release", self._handle)
            self._handle = 0

    def __del__(self):
        if getattr(self, "_handle", 0):
            try:
                self._native.call("trace_release", self._handle, check=False)
            except Exception:
                pass
            self._handle = 0

    def clone(self) -> Trace:
        handle = n.u64()
        self._native.call("trace_clone", self._alive(), C.byref(handle))
        return Trace(self._native, handle.value)

    @property
    def sealed(self) -> bool:
        value = n.i32()
        self._native.call("trace_is_sealed", self._alive(), C.byref(value))
        return bool(value.value)

    def append_state(self, *, k: int, loss: float | None = None,
                     gradient_norm: float | None = None,
                     eta: float | None = None,
                     integrator_step: float | None = None,
                     memory_norm: float | None = None,
                     learning_time: float | None = None,
                     observed_time: float | None = None,
                     decision_tick: int | None = None,
                     theta: Sequence[float] | None = None) -> None:
        value = n.new_record(n.State)
        value.k = n.check_u64(k, "k")
        optional = (("loss", loss, HAS_LOSS),
                    ("gradient_norm", gradient_norm, HAS_GRAD_NORM),
                    ("eta", eta, HAS_ETA),
                    ("integrator_step", integrator_step, HAS_INTEGRATOR_STEP),
                    ("memory_norm", memory_norm, HAS_MEMORY_NORM),
                    ("learning_time", learning_time, HAS_LEARNING_TIME),
                    ("observed_time", observed_time, HAS_OBSERVED_TIME))
        for key, number, bit in optional:
            if number is not None:
                setattr(value, key, float(number))
                value.present |= bit
        if decision_tick is not None:
            value.decision_tick = n.check_u64(decision_tick, "decision_tick")
            value.present |= HAS_DECISION_TICK
        params = None
        if theta is not None:
            copied = tuple(float(x) for x in theta)
            value.theta_length = len(copied)
            params = (n.f64 * len(copied))(*copied)
            value.present |= HAS_THETA
        self._native.call("trace_append_state", self._alive(), C.byref(value), params)

    def append_attempt(self, *, proposal_id: int, base_k: int,
                       attempts: int, rejected: int, accepted: bool,
                       field_evaluations: int = 0, requested_step: float = 0.0,
                       effective_step: float = 0.0) -> None:
        value = n.new_record(n.Attempt)
        counts = (("proposal_id", proposal_id), ("base_k", base_k),
                  ("attempts", attempts), ("rejected", rejected),
                  ("field_evaluations", field_evaluations))
        for name, number in counts:
            setattr(value, name, n.check_u64(number, name))
        if type(accepted) is not bool:
            raise ValueError("accepted must be bool")
        value.accepted = int(accepted)
        value.requested_step = float(requested_step)
        value.effective_step = float(effective_step)
        self._native.call("trace_append_attempt", self._alive(), C.byref(value))

    def seal(self) -> None:
        self._native.call("trace_seal", self._alive())

    def counts(self) -> tuple[int, int, int]:
        states, attempts, params = n.u64(), n.u64(), n.u64()
        self._native.call("trace_counts", self._alive(),
                          C.byref(states), C.byref(attempts), C.byref(params))
        return states.value, attempts.value, params.value

    def state(self, index: int) -> StateView:
        index = n.check_u64(index, "index")
        out = n.new_record(n.State)
        needed = n.u64()
        # Hold the registry lock across both calls, since the C FFI does
        # not support simultaneous release and reader access.
        with n._NATIVE_LOCK:
            status = self._native.call("trace_copy_state", self._alive(), index,
                                       C.byref(out), None, 0, C.byref(needed), check=False)
            if status not in (0, n.BUFFER_SHORT):
                self._native.raise_status(status)
            values = None
            if needed.value:
                values = (n.f64 * needed.value)()
                self._native.call("trace_copy_state", self._alive(), index,
                                  C.byref(out), values, len(values), C.byref(needed))
        return StateView(
            out.k, out.present,
            out.loss if out.present & HAS_LOSS else None,
            out.gradient_norm if out.present & HAS_GRAD_NORM else None,
            out.eta if out.present & HAS_ETA else None,
            out.integrator_step if out.present & HAS_INTEGRATOR_STEP else None,
            out.memory_norm if out.present & HAS_MEMORY_NORM else None,
            out.learning_time if out.present & HAS_LEARNING_TIME else None,
            out.observed_time if out.present & HAS_OBSERVED_TIME else None,
            out.decision_tick if out.present & HAS_DECISION_TICK else None,
            tuple(values) if out.present & HAS_THETA else None,
        )

    def attempt(self, index: int) -> AttemptView:
        out = n.new_record(n.Attempt)
        self._native.call("trace_copy_attempt", self._alive(),
                          n.check_u64(index, "index"), C.byref(out))
        return AttemptView(out.proposal_id, out.base_k, out.attempts,
                           out.rejected, out.field_evaluations, bool(out.accepted),
                           out.requested_step, out.effective_step)

    def metadata(self, key: str) -> str | None:
        return self._native.copy_text("trace_copy_metadata", (self._alive(), n.encode(key)))
