# Reproducible examples — vMAR.ML

This directory contains three **real C23 consumer examples**, two executable
F4.2 Python `ctypes` quickstarts and a controlled map for future R/Colab
examples. It is deliberately impossible to
confuse a planned consumer interface with a published binding.

## 1. Available now: native C23 example

From the `vMAR.ML` project root (macOS CLion Terminal or Linux shell):

```sh
make check
make build/example_evaluate_frozen
./build/example_evaluate_frozen
```

Expected output (after successful local execution):

```text
baseline=baseline-fixed candidate=candidate-frozen comparable=0 difference=0.20 relative=0.25 equivalence_tested=0
```

`examples/c/01_evaluate_frozen.c` creates two synthetic **frozen** runs,
records k=0 and one accepted proposal, seals each trajectory, supplies the
same experimental design metadata (but different policy identifiers), then
calls `vmar_ml_evaluate_offline()`. It checks the availability mask before
using any numeric difference, reads the borrowed report strings while their
source traces still exist, and explicitly frees both traces. The result
shows a descriptive final-loss difference, not a causal policy effect.

The historical independent R oracles remain in `reference/`, with their
existing RStudio runners. They are scientifically distinct from the C demo.

### F4.1: fixed-width native FFI example (experimental)

```sh
make shared
make build/example_ffi_smoke
./build/example_ffi_smoke
```

Expected on local successful execution:

```text
ffi_abi=1.0 features=31 run=ffi-demo states=1
```

`examples/c/02_ffi_smoke.c` demonstrates the FFI ABI handshake, creating
and sealing a trace using fixed-width records, two-call owned metadata
copy and handle release. This example links the static archive for ease of
first execution; the dedicated `test_ffi_shared` CTest target actually
links the shared library. The ABI is experimental and **single-threaded**.
Mac CLion, RStudio and SHA validation: `docs/F4_1_VALIDATION.md`.

### ML-MC-F2–F5: historical C23 policy and real motor applications

```sh
make build/example_meta_control
./build/example_meta_control
```

The `03_meta_control.c` example diagnoses an observed event and computes
the proposed historical rate while **explicitly reporting that no engine
application occurs in this small demonstration**. To see genuine native
intervention, fixed-vs-adaptive paired traces and cross-context evaluation,
run the full [F5 experimental consumer](../ML_MC_F5/README.md):

```sh
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Unlike the stand-alone demo, this invokes the two externally linked real
engines `vMAR.MLP` and `vMAR.MLP.RL`, and generates auditable receipts
and independent R–C23 evidence. The new **C23 intervention API** is not yet
exposed by the Python F4.2 bindings.

## 2. Python F4.2 — EXECUTABLE WITH A MATCHING NATIVE LIBRARY

| Planned file | Purpose | Expected validation |
| --- | --- | --- |
| `python/01_trace_metrics.py` | M01 sealed trajectory, M02 masks, M03 regime/frontier | Linux and researcher-confirmed macOS PASS |
| `python/02_offline_evaluation.py` | Strict paired M05 descriptive difference | Linux and researcher-confirmed macOS PASS |
| `python/tests/test_native_binding.py` | Seven cases: lifecycle, missingness, M01–M05, ABI and non-comparability | Linux and macOS/Python 3.13 unittest/pytest PASS |
| `colab/01_native_install.ipynb` (future) | Platform-checked native distribution | Not implemented |

The F4.2 Python consumer source is implemented but has **not** been
published to PyPI. Use the real `Trace.create()` interface below:

```python
from vmar_ml import Trace

with Trace.create(run_id="baseline", variable_id="y", dataset_id="demo",
                  source_engine="example", source_revision="F4.2",
                  loss_definition="mse", parameter_count=1,
                  state_capacity=1) as trace:
    trace.append_state(k=0, loss=0.0)
    trace.seal()
    print(trace.state(0).loss)  # measured zero, not missing data
```

For full M05 metadata constructors and a working comparison, execute
`examples/python/02_offline_evaluation.py`. These are experimental APIs,
not a stable ABI or a certified cross-platform binary distribution.

## 3. RStudio examples to implement during F4.3 — NOT EXECUTABLE YET

| Planned file | Purpose | Validation |
| --- | --- | --- |
| `R/01_registrar_traza.R` | Build and seal one synthetic trace | `testthat`, ABI/ownership |
| `R/02_metricas.R` | Return named list/data.frame with `NA_real_` for absent channels | M02 independent R oracle |
| `R/03_regimenes.R` | Inspect historical labels and frontier reasons | M03 14-row oracle |
| `R/04_base_heterogenea.R` | Inspect two variables with different clocks and dimensions | M04 2-variable structural oracle |
| `R/05_evaluacion_retro.R` | Contrast comparable/non-comparable final losses | M05 7-case R–C23 oracle |

All new R binding functions will be documented with roxygen2 and verified
by `R CMD check`. The historical R source directory need not move next to
the C project. Every RStudio runner shall preserve the easy `file.choose()`
method and save session info, logs, exit code and SHA-256.

## 4. Example acceptance and release documentation

After F4 implementation, every example must have:

1. Expected input, complete commands, output and an explicit scientific
   interpretation (including non-comparability warnings).
2. A unit test validating the documented output on an actual installed
   library, and the supported OS/runtime conditions.
3. A provenance record (fixture/source revision, dependency versions and
   appropriate SHA), with a separate independent historical R oracle when
   the module has a matching reference.

Before public publication, add a tested Python and R quickstart to the
corresponding package README, a full API reference and a separate Spanish
getting-started guide. See `docs/F4_TECHNICAL_SPEC_2026-11-28.md` and
`docs/PUBLICATION_READINESS.md`.
