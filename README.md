# vMAR.ML

**Image interoperability — 0.1.0.** Image 0.4.12 uses the existing native `vmar_ml_norm2` to observe confirmed visual revisions and contrast prototype distances. No dependency on Image or changes to M01–M05/meta-control. See [integration contract](docs/IMAGE_INTEROPERABILITY.md).

**Documentation:** English (this file) · [Español](README.es.md).
**License:** [MIT](LICENSE) — Copyright © 2026 Rubén Alexander More Valencia.
**Release scope:** source code for C23 + experimental Python consumer; no
prebuilt native package, R `.Call` consumer or stable cross-platform ABI yet.

`vMAR.ML` is a C23 research library that **observes, evaluates and can
intervene in** learning dynamics through explicitly separated contracts.
The original **M01–M05** kernel remains observational/evaluative; the **ML-MC-F1–F5**
extension formalizes the historical R controller, applies it to real native
engines through adapters, and audits its consequences. The MIT-licensed
source includes tests, reproducible scientific banks, English/Spanish
guidance, C examples and experimental Python bindings for M01–M05.

## Current status — F1–F5 synthesis

| Component | Scope and demonstrated status |
| --- | --- |
| **M01–M05 (F3)** | Confirmed-state traces, descriptive metrics/energy, regimes and frontiers, heterogeneous learned-base registry, and strict retrospective paired evaluation; historical independent R–C23 gates PASS. |
| **F4 shared library/FFI/Python** | Shared C23 library and version-queried FFI; Python `ctypes` for M01–M05, seven native-library tests and executable examples, previously validated on macOS. |
| **ML-MC-F1–F2** | Historical R correspondence and frozen bank, native pure C23 meta-control decision rules; R source 110 checks and R–C23 104 checks PASS. |
| **ML-MC-F3–F4** | Real native application via adapters to supervised MLP and frozen-target Bellman RL; R–C23 motor parity and SHA evidence reported PASS. |
| **ML-MC-F5** | One frozen integrated study (2 engines × 3 contexts × 2 policies × 3 seeds), 36 runs and 18 pairs; macOS CTest 17/17 + kernel 11/11; independent R–C23 PASS; SHA-256 31/31 OK. |

**Scientific finding (bounded):** the fixed η = 0.03 policy achieved lower
final loss and lower loss against a constant reference objective than the
original reactive-recursive controller in all 18 F5 pairs. F5 also isolates
**external objective changes** from losses caused by each actual native
update, making regime/frontier labels interpretable in context. These
results are not a universal fixed-rate advantage or a causal claim.

Read the complete [scientific and technical synthesis](docs/ML_META_CONTROL_SYNTHESIS_F1_F5.md),
the [Spanish analysis](docs/ML_META_CONTROL_SINTESIS_F1_F5.es.md), and the
[audited F5 closure](docs/ML_MC_F5_CIERRE_AUDITADO.md).

### Reproduce the integrated meta-control study

Keep `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` and `vMAR.ML` as sibling projects;
the native kernel itself does **not** depend on those siblings for standalone builds:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Then in RStudio, with the original `ML.DSNeuralRNAS/R` scripts in their
separate folder:

```r
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding = "UTF-8")
```

After `PASS`, generate and verify the 31-entry manifest as documented in
[ML_MC_F5/README.md](ML_MC_F5/README.md).

**API boundary:** `meta_control.h` and `meta_execution.h` are public C23
extension headers; the existing Python `ctypes` wrapper currently exposes
**M01–M05 only**, not these new intervention calls. No stable cross-platform
binary ABI, PyPI package, compiled R `.Call` binding or production RL policy
deployment is promised. F5 results never compare absolute MSE values
between different engines.

## Original M01–M05 technical reference (F3/F4)

The mathematical and architectural basis is the approved F2 specification
(28 November 2026) and the F1 correspondence matrix of 158 R functions.
Its original scientific source is the book *ML.DSNeuralRNAS — Meta-Aprendizaje
por Dinámica* by Rubén Alexander More Valencia (2026).

## Build and C23 tests

The minimal Makefile works without external scientific libraries:

```sh
make check
```

For environments with CMake 3.21 or newer:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
```

The CMake path is provided for later portability verification. It was not run
in the first workspace because CMake/CTest was unavailable; M01/M02 were later
validated by the researcher on AppleClang 17 with 2/2 CTest PASS; M03 then
passed AppleClang/CTest 3/3 and independent R comparison on the Mac. F3.3
later passed 4/4 and F3.4 **5/5**, as reported by the researcher. The C23
library uses only the standard C library and `libm`.

## Independent R–C23 oracle

1. Checkout the historical repository at the exact audited commit:
   `ML.DSNeuralRNAS` revision
   `556c75ab7539e98ef887c47e88b3f10e5238e9dd`.
2. Ensure `Rscript` is available.
3. Run from this project root:

```sh
make oracle R_ORACLE_FILE=/absolute/path/ML.DSNeuralRNAS/R/ml_componentes_dinamicos.R
```

The driver sources `ml_componentes_dinamicos.R` directly, computes `delta_loss`,
the historical "velocidad paramétrica" (parameter displacement per iteration),
the gradient norm and the descriptive learning-energy proxy. C23 results are
generated separately by `tests/emit_metrics.c`. Differences are checked with
`|C-R| <= 1e-12 + 1e-10*|R|`, and missingness is checked exactly. These are
initial proposed tolerances, not proof of cross-platform parity.

### F3.2 historical regimes and frontier oracle

The new public headers are `regimes.h` and `frontier.h`. The M03 implementation
is frozen to the historical R algorithm `legacy_r_0_1_0` with explicit,
configurable thresholds and these defaults: delta `1e-4`, low gradient
`1e-2`, low displacement `1e-4`, oscillation window `5`, high gradient `0.5`,
and energy quantile `0.90` (R type 7). The energy proxy uses alpha `0.1`.
Historical R assignments run sequentially; parameter stabilization may
replace a plateau, oscillation runs last, and high-gradient/high-energy
frontiers can override previous events. The R textual "recommendations" are
intentionally **not** part of C23: reports contain only labels, severity,
evidence availability and rule identifiers.

From the project root, after placing the two historical R scripts anywhere:

```sh
make build/emit_regimes
./build/emit_regimes > build/regimes_c.csv
make oracle-regimes \
  R_REGIMES_FILE=/absolute/path/ML.DSNeuralRNAS/R/ml_regimenes_aprendizaje.R \
  R_FRONTIERS_FILE=/absolute/path/ML.DSNeuralRNAS/R/ml_fronteras_correccion.R
```

For the researcher's separate CLion and RStudio folders, use
`reference/run_in_RStudio_F3_2.R`: set the project working directory, source
this runner, and select the two historical R files in the dialogs. The runner
saves parity and R-session evidence. The independent fixture has 14 states and
tests exact regime/event/severity labels, quality codes and the numeric energy
threshold. This is **component parity**, not training-dynamics equivalence.

See `docs/F3_2_VALIDATION.md` for the original M03 validation protocol.

### F3.3 heterogeneous learned-base registry and independent R oracle

The new public header `base.h` provides an opaque scientific registry of
sealed traces. `vmar_ml_base_add()` deep-clones every supplied trace via the
new `vmar_ml_trace_clone()` API. Variable parameter dimensions, state and
proposal counts, observed source and base identity (BO), physical units,
observed clock and learning clock remain **independent per variable**.
`present_any`/`present_all` availability masks explicitly describe channel
coverage; missingness is never interpreted as zero. Duplicate variable names
are rejected without overwriting scientific provenance. The base can be
sealed and has no policy action or implicit interpolation.

The historical R `ml_base_dinamica_aprendida.R` module is an independent
**structural oracle** for create/add/validate behavior. The frozen reference
contains two different variables (parameter dimensions 1 and 2, confirmed
state counts 3 and 2). R compares their identities, source metadata, clocks,
provenance and channel masks to the separately emitted C23 CSV. The test does
not claim numerical optimizer equivalence or learned coupling.

In the project's Terminal:

```sh
make build/emit_base
./build/emit_base > build/base_c.csv
```

In RStudio, with `vMAR.ML` as the working directory:

```r
source("reference/run_in_RStudio_F3_3.R", encoding = "UTF-8")
```

Select the historical `ml_base_dinamica_aprendida.R` file in the one dialog.
The R checkout can remain in a separate directory. Full CLion/Terminal/RStudio
steps, expected 4/4 CTest and evidence retention are in
`docs/F3_3_VALIDATION.md`. These gates have since passed on the Mac.

### F3.4 retrospective M05 evaluation

`evaluation.h` and `evaluation.c` add a pure, metadata-first offline
comparison of two sealed trajectories. A strict paired protocol requires
matching dataset, variable, architecture, dimension, loss, cohort, split,
dynamics, integrator, budget, metric source and seed; run IDs must differ.
Each mismatch is reported as a reason bit. No comparison scores are produced
when metadata mismatches or the final loss is unavailable. This operation
neither selects nor executes a policy and asserts no statistical or causal
equivalence. The R historical `ml_evaluacion_politicas_control.R` file is
retained for provenance and its loss-orientation helper; its active policy
generation/ranking does **not** constitute an M05 oracle. R independently
checks the approved strict retrospective protocol.

```sh
make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

In RStudio, after setting the `vMAR.ML` working directory:

```r
source("reference/run_in_RStudio_F3_4.R", encoding = "UTF-8")
```

Select the historical R evaluation file from the separate `ML.DSNeuralRNAS`
folder. Full evidence, gates and Mac commands are in
`docs/F3_4_VALIDATION.md`. The seven-case oracle subsequently passed in
RStudio with exit code 0. The comparison remains descriptive only.

### Consolidated closure and F4 consumer design

`docs/F3_CONSOLIDATED_CLOSURE_2026-11-28.md` records F3 evidence and
scientific limitations. `docs/F4_TECHNICAL_SPEC_2026-11-28.md` establishes
**F4 contracts for shared C and Python/R consumers**. F4.1 now implements
the first experimental C FFI layer; F4.2 Python is implemented as an
experimental **source consumer** and F4.3 R remains to be implemented.
See `python/README.md` and `docs/F4_2_VALIDATION.md` for executable
Python/CLion/RStudio tests. F4.1 passed the researcher's Mac gates.

The F4.1 header is `include/vmar_ml/ffi.h`. On macOS or Linux:

```sh
make check
make shared
make build/example_ffi_smoke
./build/example_ffi_smoke
```

Or build shared and static libraries together via CMake:

```sh
cmake -S . -B build-cmake -DVMAR_ML_BUILD_SHARED=ON
cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
```

The FFI returns owned 64-bit handle tokens and copies strings and numeric
arrays into caller buffers. All calls must be serialized in its current
single-threaded implementation. A shared object is a native dynamic
library, **not** an HTTP API.

### Python quickstart (development installation)

```sh
make shared
python3 -m venv .venv-vmar-ml
source .venv-vmar-ml/bin/activate
export VMAR_ML_LIBRARY_PATH="$PWD/build/libvmar_ml.dylib"
python -m pip install -e ./python
python -m unittest discover -s python/tests -v
python examples/python/02_offline_evaluation.py
```

Use `.so` instead of `.dylib` on Linux. The native library is never
downloaded or discovered from untrusted directories automatically. The
Python package does not bundle the C23 shared object. See `python/README.md`.

### Pre-publication review

`docs/F4_PUBLICATION_AUDIT_2026-11-29.md` records GitHub/source-release,
citation, PyPI/CRAN and platform-distribution gates. **MIT is now selected**
and included in the source. No public
`RubenMoreValencia/vMAR.ML` repository was verified from accessible metadata
(404, also possible for private repos). The researcher will choose/verify
the GitHub destination and perform the actual upload. See
`docs/GITHUB_UPLOAD_GUIDE.md`; no external release was performed here.

`examples/c/01_evaluate_frozen.c` demonstrates the existing public C23
API with two synthetic, sealed trajectories:

```sh
make build/example_evaluate_frozen
./build/example_evaluate_frozen
```

`examples/README.md` specifies the executable Python 3.10+ examples and
planned RStudio consumer examples. `docs/PUBLICATION_READINESS.md` lists
the remaining release gates, including platform testing, native wheels,
R-package builds and fuller API documentation. Source licensing is MIT.

## Trace state machine

1. Create the trace with fixed parameter dimension and named provenance.
2. Append exactly one initial confirmed state `k=0`.
3. Append one proposal summary with `proposal_id=1`, `base_k=0`. The summary
   contains `attempts`, `rejected`, `accepted`, `field_evaluations`, and step
   metadata. It may represent multiple backtracking attempts.
4. When `accepted=1`, append the confirmed state `k=1` before any other
   proposal. When `accepted=0`, do not append a state; the next proposal uses
   the same confirmed `base_k`.
5. Seal the trace before computing metrics. A pending accepted proposal cannot
   be sealed. No mutation is allowed after sealing.

The library deep-copies the parameters it decides to retain. It never borrows
the model's mutable parameter pointer beyond a call. Parameter retention modes
are `NONE`, `FULL`, and `STRIDED`; missing snapshots are never interpolated.
The `STRIDED` mode retains `k=0` and every `theta_stride` confirmed states; a
displacement is unavailable when either adjacent state was not captured.

### Important adapter-specific warning

`vmar_mlp_dynamic_step` exposes `gradient_norm_before` and `memory_norm_before`;
they describe the **pre-step confirmed state**, while `loss_after` describes the
post-step committed state when accepted. The historical `vmar_mlp_train` trace
also includes an initial point and one record per proposal, including a
possible final rejected proposal. These fields must never be inserted together
as if they described one simultaneous state. To obtain a post-step gradient,
recompute it using `vmar_mlp_loss_gradient` on committed parameters or mark the
channel unavailable. The **ML-MC-F3–F5 consumers now implement and test**
this native post-update remeasurement. This warning remains relevant when
developing any additional consumer or engine adapter.

Time domains remain distinct: observed physical time, learning-integration
time, confirmed-state index `k`, and optional meta-decision tick `m`. Neither
`integrator_step` nor `eta` is implicitly interpreted as an observed time step.

## Mathematical definitions

At a confirmed iteration `k`:

- `delta_loss[k] = L[k] - L[k-1]` (unavailable at `k=0`).
- `theta_displacement[k] = ||theta[k] - theta[k-1]||_2` (no division by time).
- `energy_proxy[k] = L[k] + alpha * ||gradient[k]||_2^2`, `alpha >= 0`.
- `relative_loss_reduction[k] = (L[0]-L[k])/L[0]`, undefined for `L[0]=0`.

Each metric carries an `available` bit; a numeric zero does not mean missing.
The energy proxy is descriptive, not physical energy or a Lyapunov certificate.
The source C23 MLP loss is mean squared error averaged over samples and output
units; this does not establish equivalence with historical R training updates.

## ABI and ownership

Public names use the prefix `vmar_ml_`. Input structures require an exact
`struct_size` in this F3.4 preview, and create requires the published
`VMAR_ML_API_VERSION` value. The trace is opaque and library-owned; use
`vmar_ml_trace_free()`. Returned state pointers are borrowed and read-only;
never free them. No operation mutates output or the trace on a rejected input.
The current ABI is a **development preview**, not a stability promise.

## Next milestone

The researcher reported successful F3.1–F3.4, F4.1 and F4.2 functional
macOS/RStudio gates. The F3 closure report and the F4 publication audit
record their scope and remaining limitations. The immediate F4.2 task is
retaining the 18-entry integrity manifest on the researcher's Mac.
An independent R `.Call` consumer (F4.3), native Python wheel distribution,
any stable public ABI and the planned meta-control extension remain future
work. Positive and negative scientific evidence must be retained.
