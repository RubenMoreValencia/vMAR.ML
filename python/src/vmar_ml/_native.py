"""Private ctypes ABI 1.0 mirror; no algorithm is reimplemented here.

All calls are serialized. CDLL normally releases the GIL, while the F4.1
native handle registry is documented as single-threaded.
"""

from __future__ import annotations

import ctypes as C
import os
import re
from functools import lru_cache
from pathlib import Path
from threading import RLock

from ._errors import ABIMismatchError, InvalidHandleError, LibraryNotFoundError, VmarMLError

ABI_VERSION = 1 << 16
KERNEL_API_VERSION = 1 << 16
FEATURES_REQUIRED = 0x1F
INVALID_HANDLE = 1001
BUFFER_SHORT = 1002
NOT_FOUND = 11
_NATIVE_LOCK = RLock()

u32, u64, i32, f64, text = C.c_uint32, C.c_uint64, C.c_int32, C.c_double, C.c_char_p


class TraceConfig(C.Structure):
    _fields_ = [("struct_size", u32), ("api_version", u32),
                ("theta_capture", u32), ("reserved", u32),
                ("parameter_count", u64), ("state_capacity", u64),
                ("attempt_capacity", u64), ("theta_stride", u64),
                ("run_id", text), ("variable_id", text), ("dataset_id", text),
                ("source_engine", text), ("source_revision", text),
                ("loss_definition", text)]


class State(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32), ("k", u64),
                ("present", u64), ("decision_tick", u64),
                ("theta_length", u64), ("learning_time", f64),
                ("observed_time", f64), ("loss", f64),
                ("gradient_norm", f64), ("eta", f64),
                ("integrator_step", f64), ("memory_norm", f64)]


class Attempt(C.Structure):
    _fields_ = [("struct_size", u32), ("accepted", i32),
                ("proposal_id", u64), ("base_k", u64), ("attempts", u64),
                ("rejected", u64), ("field_evaluations", u64),
                ("requested_step", f64), ("effective_step", f64)]


class Metrics(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("k", u64), ("available", u64), ("delta_loss", f64),
                ("theta_displacement", f64), ("energy_proxy", f64),
                ("relative_loss_reduction", f64), ("gradient_norm", f64)]


class RegimeConfig(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("oscillation_window", u64), ("tol_delta", f64),
                ("tol_grad_low", f64), ("tol_displacement_low", f64),
                ("energy_alpha", f64)]


class RegimeReport(C.Structure):
    _fields_ = [("struct_size", u32), ("label", i32),
                ("quality", i32), ("reserved", u32), ("k", u64),
                ("metric_available", u64), ("oscillation_sign_changes", u64),
                ("profile_id", C.c_char * 32), ("rule_id", C.c_char * 96)]


class FrontierConfig(C.Structure):
    _fields_ = [("struct_size", u32), ("energy_mode", i32),
                ("tol_delta", f64), ("tol_grad_low", f64),
                ("tol_grad_high", f64), ("tol_displacement_low", f64),
                ("energy_alpha", f64), ("energy_threshold", f64),
                ("energy_quantile", f64)]


class FrontierReport(C.Structure):
    _fields_ = [("struct_size", u32), ("event", i32),
                ("severity", i32), ("energy_threshold_available", i32),
                ("k", u64), ("metric_available", u64),
                ("effective_energy_threshold", f64),
                ("rule_id", C.c_char * 96)]


class BaseConfig(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("variable_capacity", u64), ("system_id", text),
                ("description", text)]


class BaseEntry(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("trace_handle", u64), ("observed_base_id", text),
                ("observed_source_id", text), ("observed_units", text),
                ("observed_clock_id", text), ("learning_clock_id", text),
                ("diagnostic_reference", text)]


class BaseInfo(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("parameter_count", u64), ("state_count", u64),
                ("attempt_count", u64), ("present_any", u64),
                ("present_all", u64)]


class EvalCase(C.Structure):
    _fields_ = [("struct_size", u32), ("reserved", u32),
                ("trace_handle", u64), ("seed", u64),
                ("attempt_budget", u64), ("architecture_id", text),
                ("cohort_id", text), ("split_id", text),
                ("dynamics_mode", text), ("integrator_id", text),
                ("policy_id", text), ("metric_source_id", text)]


class EvalReport(C.Structure):
    _fields_ = [("struct_size", u32), ("comparability", i32),
                ("equivalence", i32), ("reserved", u32),
                ("mismatch_reasons", u64), ("available", u64),
                ("baseline_n_valid", u64), ("candidate_n_valid", u64),
                ("baseline_observed_attempts", u64),
                ("candidate_observed_attempts", u64),
                ("baseline_final_loss", f64), ("candidate_final_loss", f64),
                ("descriptive_difference", f64), ("relative_difference", f64)]


RECORDS = dict(enumerate(
    (TraceConfig, State, Attempt, Metrics, RegimeConfig, RegimeReport,
     FrontierConfig, FrontierReport, BaseConfig, BaseEntry, BaseInfo,
     EvalCase, EvalReport), start=1))


def new_record(record_type):
    record = record_type()
    record.struct_size = C.sizeof(record_type)
    return record


def encode(value: str | None) -> bytes | None:
    if value is None:
        return None
    if not isinstance(value, str) or "\x00" in value:
        raise ValueError("metadata must be a string without NUL")
    return value.encode("utf-8", "strict")


def check_u64(value: int, name: str) -> int:
    if type(value) is not int or not 0 <= value <= (1 << 64) - 1:
        raise ValueError(f"{name} must be uint64")
    return value


class Native:
    def __init__(self, path: str):
        try:
            self.lib = C.CDLL(path)
        except OSError as exc:
            raise LibraryNotFoundError(-1, f"cannot load {path}: {exc}") from exc
        self.path = path
        self._declare("vmar_ml_ffi_abi_version", u32, [])
        self._declare("vmar_ml_ffi_kernel_api_version", u32, [])
        self._declare("vmar_ml_ffi_features", u64, [])
        self._declare("vmar_ml_ffi_pointer_width", u32, [])
        self._declare("vmar_ml_ffi_record_size", u64, [u32])
        with _NATIVE_LOCK:
            self._check_abi()
        self._declare_remaining()

    def _declare(self, name, return_type, arguments):
        try:
            method = getattr(self.lib, name)
        except AttributeError as exc:
            raise ABIMismatchError(9, f"missing native symbol {name}") from exc
        method.argtypes = arguments
        method.restype = return_type

    def _check_abi(self):
        checks = [
            ("ffi", self.lib.vmar_ml_ffi_abi_version(), ABI_VERSION),
            ("kernel", self.lib.vmar_ml_ffi_kernel_api_version(), KERNEL_API_VERSION),
            ("pointer bytes", self.lib.vmar_ml_ffi_pointer_width(), C.sizeof(C.c_void_p)),
        ]
        for name, actual, wanted in checks:
            if actual != wanted:
                raise ABIMismatchError(9, f"{name} ABI mismatch: {actual} != {wanted}")
        features = self.lib.vmar_ml_ffi_features()
        if features & FEATURES_REQUIRED != FEATURES_REQUIRED:
            raise ABIMismatchError(9, f"missing M01-M05 features: {features:#x}")
        for kind, cls in RECORDS.items():
            actual = self.lib.vmar_ml_ffi_record_size(kind)
            if actual != C.sizeof(cls):
                raise ABIMismatchError(9, f"layout mismatch {cls.__name__}: {actual} != {C.sizeof(cls)}")

    def _declare_remaining(self):
        p = C.POINTER
        args = {
            "status_message": [i32, p(C.c_char), u64, p(u64)],
            "trace_create": [p(TraceConfig), p(u64)],
            "trace_clone": [u64, p(u64)],
            "trace_release": [u64],
            "trace_is_sealed": [u64, p(i32)],
            "trace_append_state": [u64, p(State), p(f64)],
            "trace_append_attempt": [u64, p(Attempt)],
            "trace_seal": [u64],
            "trace_counts": [u64, p(u64), p(u64), p(u64)],
            "trace_copy_state": [u64, u64, p(State), p(f64), u64, p(u64)],
            "trace_copy_attempt": [u64, u64, p(Attempt)],
            "trace_copy_metadata": [u64, text, p(C.c_char), u64, p(u64)],
            "metrics_compute": [u64, u64, f64, p(Metrics)],
            "norm2": [p(f64), u64, p(f64)],
            "regime_config_legacy": [p(RegimeConfig)],
            "regimes_classify": [u64, u64, p(RegimeConfig), p(RegimeReport)],
            "frontier_config_legacy": [p(FrontierConfig)],
            "frontiers_detect": [u64, u64, p(RegimeConfig), p(FrontierConfig), p(FrontierReport)],
            "base_create": [p(BaseConfig), p(u64)],
            "base_release": [u64],
            "base_is_sealed": [u64, p(i32)],
            "base_add": [u64, p(BaseEntry)],
            "base_seal": [u64],
            "base_count": [u64, p(u64)],
            "base_find": [u64, text, p(u64)],
            "base_info_get": [u64, u64, p(BaseInfo)],
            "base_copy_field": [u64, u64, text, p(C.c_char), u64, p(u64)],
            "base_copy_metadata": [u64, text, p(C.c_char), u64, p(u64)],
            "evaluate_offline": [p(EvalCase), p(EvalCase), p(EvalReport)],
        }
        for suffix, arguments in args.items():
            self._declare(f"vmar_ml_ffi_{suffix}", i32, arguments)

    def call(self, suffix: str, *arguments, check: bool = True) -> int:
        with _NATIVE_LOCK:
            status = getattr(self.lib, f"vmar_ml_ffi_{suffix}")(*arguments)
            if status and check:
                self.raise_status(status)
            return status

    def raise_status(self, status: int):
        with _NATIVE_LOCK:
            required = u64()
            self.lib.vmar_ml_ffi_status_message(status, None, 0, C.byref(required))
            msg = C.create_string_buffer(required.value or 1)
            self.lib.vmar_ml_ffi_status_message(status, msg, len(msg), C.byref(required))
        message = msg.value.decode("utf-8", "replace")
        exception = InvalidHandleError if status == INVALID_HANDLE else VmarMLError
        raise exception(status, message)

    def copy_text(self, suffix: str, args: tuple, *, absent_ok: bool = True) -> str | None:
        """Two-call NUL-terminated copy; hold lock across query and copy."""
        with _NATIVE_LOCK:
            needed = u64()
            status = self.call(suffix, *args, None, 0, C.byref(needed), check=False)
            if status == NOT_FOUND and absent_ok:
                return None
            if status:
                self.raise_status(status)
            if not needed.value or needed.value > 1 << 24:
                raise VmarMLError(1003, "unreasonable metadata byte length")
            destination = C.create_string_buffer(needed.value)
            self.call(suffix, *args, destination, len(destination), C.byref(needed))
            return destination.value.decode("utf-8", "strict")


def get_native(library_path: str | os.PathLike | None = None) -> Native:
    value = library_path if library_path is not None else os.environ.get("VMAR_ML_LIBRARY_PATH")
    if not value:
        raise LibraryNotFoundError(-1,
            "set VMAR_ML_LIBRARY_PATH to an absolute .so/.dylib or pass library_path")
    path = Path(value).expanduser().resolve(strict=False)
    # CMake VERSION/SOVERSION resolves lib.so to lib.so.<numeric version>.
    # Preserve explicit path and ABI verification, including the resolved file.
    valid_suffix = path.suffix in (".dylib", ".so", ".dll") or bool(
        re.fullmatch(r".+\.so(?:\.[0-9]+)+", path.name)
    )
    if not path.is_file() or not valid_suffix:
        raise LibraryNotFoundError(-1, f"native library file not found: {path}")
    return _cached_native(str(path))


@lru_cache(maxsize=8)
def _cached_native(path: str) -> Native:
    return Native(path)
