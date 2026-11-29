"""M04 heterogeneous observational learned-base, with deep-owned traces."""

from __future__ import annotations

import ctypes as C
from dataclasses import dataclass

from . import _native as n
from ._errors import ClosedResourceError
from .trace import Trace


@dataclass(frozen=True)
class VariableInfo:
    variable_id: str
    parameter_count: int
    state_count: int
    attempt_count: int
    present_any: int
    present_all: int
    observed_base_id: str | None
    observed_source_id: str | None
    observed_units: str | None
    observed_clock_id: str | None
    learning_clock_id: str | None
    diagnostic_reference: str | None
    run_id: str | None
    dataset_id: str | None


class LearnedBase:
    """C23 M04 owner. Native insertion clones each sealed input trace."""

    def __init__(self, native: n.Native, handle: int):
        self._native = native
        self._handle = handle

    @classmethod
    def create(cls, *, system_id: str, variable_capacity: int,
               description: str | None = None, library_path=None) -> LearnedBase:
        native = n.get_native(library_path)
        cfg = n.new_record(n.BaseConfig)
        cfg.variable_capacity = n.check_u64(variable_capacity, "variable_capacity")
        cfg.system_id = n.encode(system_id)
        cfg.description = n.encode(description)
        handle = n.u64()
        native.call("base_create", C.byref(cfg), C.byref(handle))
        return cls(native, handle.value)

    def _alive(self):
        if not self._handle:
            raise ClosedResourceError(n.INVALID_HANDLE, "base already closed")
        return self._handle

    def __enter__(self) -> LearnedBase:
        self._alive()
        return self

    def __exit__(self, *_):
        self.close()

    def close(self) -> None:
        if self._handle:
            self._native.call("base_release", self._handle)
            self._handle = 0

    def __del__(self):
        if getattr(self, "_handle", 0):
            try:
                self._native.call("base_release", self._handle, check=False)
            except Exception:
                pass
            self._handle = 0

    @property
    def sealed(self) -> bool:
        out = n.i32()
        self._native.call("base_is_sealed", self._alive(), C.byref(out))
        return bool(out.value)

    def add(self, trace: Trace, *, observed_base_id: str,
            observed_source_id: str, observed_units: str,
            observed_clock_id: str, learning_clock_id: str,
            diagnostic_reference: str | None = None) -> None:
        if self._native.path != trace._native.path:
            raise ValueError("base and trace must use the same native library")
        entry = n.new_record(n.BaseEntry)
        entry.trace_handle = trace._alive()
        fields = (("observed_base_id", observed_base_id),
                  ("observed_source_id", observed_source_id),
                  ("observed_units", observed_units),
                  ("observed_clock_id", observed_clock_id),
                  ("learning_clock_id", learning_clock_id),
                  ("diagnostic_reference", diagnostic_reference))
        for field, value in fields:
            setattr(entry, field, n.encode(value))
        self._native.call("base_add", self._alive(), C.byref(entry))

    def seal(self) -> None:
        self._native.call("base_seal", self._alive())

    def count(self) -> int:
        out = n.u64()
        self._native.call("base_count", self._alive(), C.byref(out))
        return out.value

    def find(self, variable_id: str) -> int | None:
        out = n.u64()
        status = self._native.call("base_find", self._alive(), n.encode(variable_id),
                                   C.byref(out), check=False)
        if status == n.NOT_FOUND:
            return None
        if status:
            self._native.raise_status(status)
        return out.value

    def metadata(self, key: str) -> str | None:
        return self._native.copy_text("base_copy_metadata", (self._alive(), n.encode(key)))

    def info(self, index: int) -> VariableInfo:
        index = n.check_u64(index, "index")
        out = n.new_record(n.BaseInfo)
        with n._NATIVE_LOCK:
            self._native.call("base_info_get", self._alive(), index, C.byref(out))

            def field(key):
                return self._native.copy_text("base_copy_field", (self._alive(), index, n.encode(key)))

            return VariableInfo(
                variable_id=field("variable_id"), parameter_count=out.parameter_count,
                state_count=out.state_count, attempt_count=out.attempt_count,
                present_any=out.present_any, present_all=out.present_all,
                observed_base_id=field("observed_base_id"),
                observed_source_id=field("observed_source_id"),
                observed_units=field("observed_units"),
                observed_clock_id=field("observed_clock_id"),
                learning_clock_id=field("learning_clock_id"),
                diagnostic_reference=field("diagnostic_reference"),
                run_id=field("run_id"), dataset_id=field("dataset_id"),
            )
