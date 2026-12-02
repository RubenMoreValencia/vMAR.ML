# vmar-ml — experimental Python consumer of vMAR.ML C23

**Status: Python 0.1.0.dev2, F4.2 development; not PyPI-ready or ABI-stable.**
**License: MIT**, see [`LICENSE`](LICENSE) and the repository's root license.

This is a small Python 3.10+ `ctypes` façade over the **actual C23**
M01–M05 scientific kernel. Python does not recompute any mathematical
results or import the historical R oracles. All status codes, missingness
masks, ownership and strict paired comparisons originate in C23.

## Prerequisites

- A native C23 `vMAR.ML` shared binary built for **this same operating
  system and CPU**. The Python source distribution does **not** ship a
  native binary, so installing only this package cannot run the kernel.
- Python 3.10+; no required scientific third-party Python dependencies.
- Exact FFI ABI **1.0**, kernel API **0.1.0**, features M01–M05, matching
  compiler struct sizes and pointer size. Mismatch raises `ABIMismatchError`
  before any native resource is created.

From the project root:

```sh
make shared
python3 -m venv .venv-vmar-ml
source .venv-vmar-ml/bin/activate
python -m pip install -e ./python
export VMAR_ML_LIBRARY_PATH="$PWD/build/libvmar_ml.dylib"
```

On Linux replace the last extension with `.so` (or point to a tested
CMake-built shared library). Python dev2 supports numeric versioned Linux `.so` files and their symlinks, as well as macOS `.dylib`. The path must name an existing native binary;
no search through arbitrary libraries is performed. You can also pass
`library_path=...` into constructors. With an incompatible/absent native
library the package fails with a clear exception; it does not silently
switch to a Python reimplementation.

The researcher verified an editable Python **3.13.0** installation on
macOS, seven `unittest` and seven `pytest` cases, both quickstarts and the
independent historical M05 R oracle. The F4.2 SHA manifest remains to be
generated. Linux/Python 3.12 also passed locally.

## Quickstart: confirmed states and metrics

```python
from vmar_ml import Trace, compute_metrics

with Trace.create(run_id="baseline", variable_id="y", dataset_id="demo",
                  source_engine="example", source_revision="F4.2",
                  loss_definition="mse", parameter_count=1,
                  state_capacity=2, attempt_capacity=1) as trace:
    trace.append_state(k=0, loss=1.0)
    trace.append_attempt(proposal_id=1, base_k=0,
                         attempts=1, rejected=0, accepted=True,
                         requested_step=0.1, effective_step=0.1)
    trace.append_state(k=1, loss=0.8)
    trace.seal()
    metrics = compute_metrics(trace, 1)
    print(metrics.delta_loss)  # around -0.2; descriptive, not causal
```

Working examples (after native installation):

```sh
python examples/python/01_trace_metrics.py
python examples/python/02_offline_evaluation.py
```

The second example compares two frozen traces under strict, explicit
metadata. A positive `descriptive_difference` means the candidate's
*observed final loss* is numerically lower, **not** that a policy caused
an improvement or that statistical equivalence has been tested.

## Public contracts

| Family | Python API | Key guard |
| --- | --- | --- |
| M01 | `Trace.create`, `append_state`, `append_attempt`, `seal`, `state`, `attempt`, `metadata`, `clone`, `close` | k=0/confirmed states, proposal order, masks, copied theta |
| M02 | `compute_metrics`, `norm2` | availability bits determine `None` vs zero |
| M03 | `classify_regime`, `detect_frontier`, `legacy_*_config` | legacy profile, no action recommendations |
| M04 | `LearnedBase.create`, `add`, `info`, `find`, `seal`, `close` | C-owned deep clone per distinct variable |
| M05 | `EvaluationCase`, `evaluate_offline`, `EvaluationReport` | metadata-first, `NO_COMPARABLE` is data |

`Trace` and `LearnedBase` are context managers; `close()` is idempotent.
Python `StateView`, `Metrics`, `Regime`, `Frontier`, `VariableInfo` and
`EvaluationReport` are copied/immutable results. `None` means a channel
was not available; a measured `0.0` remains `0.0`. The `available` and
`present` bitmasks remain inspectable. Invalid C status codes are
`VmarMLError(status, message)`; `NO_COMPARABLE` and missing M05 scores
remain normal return values, not exceptions.

The FFI registry is currently **single-threaded**. Every Python native
call is serialized with a shared reentrant lock to prevent GIL-released
`ctypes` calls from overlapping. R or other foreign consumers in the same
process are *not* coordinated by this Python lock; do not run them
concurrently until native synchronization is implemented and verified.

## Tests

All seven tests use a live shared binary, not a mock implementation:

```sh
python -m unittest discover -s python/tests -v
python -m pip install pytest
python -m pytest python/tests -q
```

The Mac verification and independent RStudio re-run are documented
in `../docs/F4_2_VALIDATION.md`. The historical R source continues living
outside the C project, and the R–C23 oracle does not import `vmar_ml`.

## Publication limitations

This is a **source-first developer installation**. Its `pyproject.toml`
alone must not be uploaded to PyPI as a portable scientific package:
the Python wheel would be pure-Python but still requires a matching
native C23 library supplied externally. Platform-matched distribution,
ABI matrix, citation, clean-machine tests, package metadata and
release ownership need explicit approval. MIT licensing is already approved
and included. No GitHub release, PyPI upload
or CRAN publication has been performed by this change.
