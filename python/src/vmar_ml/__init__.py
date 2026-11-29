"""vMAR.ML F4.2 development Python consumer of the C23 kernel.

No Python scientific reimplementation and no automatic remote services.
Provide an explicit native binary via VMAR_ML_LIBRARY_PATH or library_path.
"""

from ._errors import (ABIMismatchError, ClosedResourceError, InvalidHandleError,
                      LibraryNotFoundError, VmarMLError)
from ._native import get_native
from .base import LearnedBase, VariableInfo
from .evaluation import (COMPARABLE, EQUIVALENCE_NOT_TESTED,
                         INSUFFICIENT_DATA, NO_COMPARABLE,
                         EvaluationCase, EvaluationReport, evaluate_offline)
from .metrics import Metrics, compute_metrics, norm2
from .regimes import (Frontier, FrontierConfig, Regime, RegimeConfig,
                      classify_regime, detect_frontier, legacy_frontier_config,
                      legacy_regime_config)
from .trace import AttemptView, StateView, Trace

__version__ = "0.1.0.dev1"

__all__ = [
    "ABIMismatchError", "AttemptView", "ClosedResourceError", "COMPARABLE",
    "EQUIVALENCE_NOT_TESTED", "EvaluationCase", "EvaluationReport", "Frontier",
    "FrontierConfig", "INSUFFICIENT_DATA", "InvalidHandleError",
    "LearnedBase", "LibraryNotFoundError", "Metrics", "NO_COMPARABLE",
    "Regime", "RegimeConfig", "StateView", "Trace", "VariableInfo", "VmarMLError",
    "classify_regime", "compute_metrics", "detect_frontier", "evaluate_offline",
    "get_native", "legacy_frontier_config", "legacy_regime_config", "norm2"
]
