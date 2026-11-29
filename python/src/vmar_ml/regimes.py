"""M03 read-only historical R regime and frontier report consumers."""

from __future__ import annotations

import ctypes as C
from dataclasses import dataclass

from . import _native as n
from .trace import Trace


@dataclass(frozen=True)
class RegimeConfig:
    oscillation_window: int
    tol_delta: float
    tol_grad_low: float
    tol_displacement_low: float
    energy_alpha: float


@dataclass(frozen=True)
class FrontierConfig:
    energy_mode: int
    tol_delta: float
    tol_grad_low: float
    tol_grad_high: float
    tol_displacement_low: float
    energy_alpha: float
    energy_threshold: float
    energy_quantile: float


@dataclass(frozen=True)
class Regime:
    k: int
    label: int
    quality: int
    metric_available: int
    oscillation_sign_changes: int
    profile_id: str
    rule_id: str


@dataclass(frozen=True)
class Frontier:
    k: int
    event: int
    severity: int
    metric_available: int
    effective_energy_threshold: float | None
    rule_id: str


def legacy_regime_config(*, library_path=None) -> RegimeConfig:
    native = n.get_native(library_path)
    out = n.new_record(n.RegimeConfig)
    native.call("regime_config_legacy", C.byref(out))
    return RegimeConfig(out.oscillation_window, out.tol_delta, out.tol_grad_low,
                        out.tol_displacement_low, out.energy_alpha)


def legacy_frontier_config(*, library_path=None) -> FrontierConfig:
    native = n.get_native(library_path)
    out = n.new_record(n.FrontierConfig)
    native.call("frontier_config_legacy", C.byref(out))
    return FrontierConfig(out.energy_mode, out.tol_delta, out.tol_grad_low,
                          out.tol_grad_high, out.tol_displacement_low,
                          out.energy_alpha, out.energy_threshold, out.energy_quantile)


def _regime_record(config: RegimeConfig) -> n.RegimeConfig:
    out = n.new_record(n.RegimeConfig)
    out.oscillation_window = n.check_u64(config.oscillation_window, "oscillation_window")
    out.tol_delta = config.tol_delta
    out.tol_grad_low = config.tol_grad_low
    out.tol_displacement_low = config.tol_displacement_low
    out.energy_alpha = config.energy_alpha
    return out


def _frontier_record(config: FrontierConfig) -> n.FrontierConfig:
    out = n.new_record(n.FrontierConfig)
    out.energy_mode = config.energy_mode
    out.tol_delta = config.tol_delta
    out.tol_grad_low = config.tol_grad_low
    out.tol_grad_high = config.tol_grad_high
    out.tol_displacement_low = config.tol_displacement_low
    out.energy_alpha = config.energy_alpha
    out.energy_threshold = config.energy_threshold
    out.energy_quantile = config.energy_quantile
    return out


def classify_regime(trace: Trace, index: int,
                    *, config: RegimeConfig | None = None) -> Regime:
    if config is None:
        config = legacy_regime_config(library_path=trace._native.path)
    rc = _regime_record(config)
    out = n.new_record(n.RegimeReport)
    trace._native.call("regimes_classify", trace._alive(), n.check_u64(index, "index"),
                       C.byref(rc), C.byref(out))
    return Regime(out.k, out.label, out.quality, out.metric_available,
                  out.oscillation_sign_changes,
                  out.profile_id.decode("utf-8"), out.rule_id.decode("utf-8"))


def detect_frontier(trace: Trace, index: int, *,
                    regime_config: RegimeConfig | None = None,
                    frontier_config: FrontierConfig | None = None) -> Frontier:
    if regime_config is None:
        regime_config = legacy_regime_config(library_path=trace._native.path)
    if frontier_config is None:
        frontier_config = legacy_frontier_config(library_path=trace._native.path)
    rc = _regime_record(regime_config)
    fc = _frontier_record(frontier_config)
    out = n.new_record(n.FrontierReport)
    trace._native.call("frontiers_detect", trace._alive(), n.check_u64(index, "index"),
                       C.byref(rc), C.byref(fc), C.byref(out))
    return Frontier(out.k, out.event, out.severity, out.metric_available,
                    out.effective_energy_threshold if out.energy_threshold_available else None,
                    out.rule_id.decode("utf-8"))
