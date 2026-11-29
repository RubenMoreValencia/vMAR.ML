"""M02 observational metrics, preserving absence masks from native C23."""

from __future__ import annotations

import ctypes as C
from dataclasses import dataclass
from typing import Sequence

from . import _native as n
from .trace import Trace


@dataclass(frozen=True)
class Metrics:
    k: int
    available: int
    delta_loss: float | None
    theta_displacement: float | None
    energy_proxy: float | None
    relative_loss_reduction: float | None
    gradient_norm: float | None


def compute_metrics(trace: Trace, index: int, *, alpha: float = 0.1) -> Metrics:
    out = n.new_record(n.Metrics)
    trace._native.call("metrics_compute", trace._alive(),
                       n.check_u64(index, "index"), float(alpha), C.byref(out))
    def present(bit, value):
        return value if out.available & (1 << bit) else None
    return Metrics(out.k, out.available, present(0, out.delta_loss),
                   present(1, out.theta_displacement), present(2, out.energy_proxy),
                   present(3, out.relative_loss_reduction), present(4, out.gradient_norm))


def norm2(values: Sequence[float], *, library_path=None) -> float:
    native = n.get_native(library_path)
    raw = tuple(float(v) for v in values)
    array = (n.f64 * len(raw))(*raw)
    out = n.f64()
    native.call("norm2", array, len(raw), C.byref(out))
    return out.value
