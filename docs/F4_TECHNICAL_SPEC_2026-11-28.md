# F4 Technical Specification — Native API and R/Python Consumers

**Status:** historical F4.0 proposed contract, subsequently approved for
F4.1. The experimental C23 FFI was implemented after this specification;
F4.1 passed the researcher's Mac verification gates. Python F4.2 now has
experimental source implementations and seven passing Linux tests, but Mac
acceptance remains pending. R F4.3 and public ABI certification are not
implemented. See `docs/F4_1_VALIDATION.md`, `docs/F4_2_VALIDATION.md` and
the publication audit for current evidence and acceptance gates.
**Baseline:** F3 observational/evaluative M01–M05, frozen at development API
version 0.1.0. **Owner:** Rubén Alexander More Valencia.
**Language policy:** English is canonical for package APIs, errors, ABI
documentation and tests. Spanish user guidance is maintained separately.

## 1. Goal, invariants and decisions proposed

F4 shall make the already verified C23 scientific kernel usable from
standalone C clients, R/RStudio and Python/Colab without sacrificing
provenance, ownership, availability masks or the independent R–C23 oracles.
The C23 kernel remains the sole implementation of M01–M05; wrappers expose
it but do not recalculate the formulas or invent channels.

**Proposed architecture:** Preserve current F3 public C calls, add an
independently versioned **fixed-width FFI façade** over opaque handles, then
build Python and R bindings on the façade. The façade is a new compatibility
surface; until its acceptance and actual tests, F3's `size_t`, enums and
`struct_size` layout remain a development C API, not a stable cross-language
ABI. A shared library is a build artifact, **not a remote HTTP API**.

The library performs no automatic policy generation, training or
meta-control. M05 `COMPARABLE` means only that declared experimental
metadata match under a strict paired protocol; `equivalence=NOT_TESTED`
must remain distinguishable from statistical equivalence.

## 2. Present state versus F4 target

| Capability | Implemented at F3 | Required at F4 |
| --- | --- | --- |
| Native C23 static library | `vmar_ml` STATIC | Preserve, regression test and install |
| Native shared runtime | Not built | Opt-in SHARED library, clear exported symbols, install paths and runtime lookup |
| ABI version query | Compile-time `VMAR_ML_API_VERSION` macro | Runtime ABI/version/feature query and explicit mismatch error |
| Python module | Not present | `vmar_ml` with typed, owned wrappers and reproducible tests |
| R package | Not present | R package with `.Call`, registration, external pointers and roxygen2 |
| Source/oracle separation | R historical modules are independent | Historical oracles cannot import Python/R consumer wrappers |
| Publication | Neither PyPI nor CRAN nor GitHub release performed | Versioned release artifacts, examples, citations and verified provenance |

F3's current `CMakeLists.txt` invokes `add_library(vmar_ml STATIC ...)`.
Its `trace.h`, `base.h` and `evaluation.h` expose borrowed pointers,
`size_t` fields and C enum members. These details work for local C
consumers but require ABI guarding across platforms and language runtimes.

## 3. Architecture and boundary ownership

```text
Python API (ctypes)              R API (.Call)
         |                              |
         +-----------+------------------+
                     |
          Fixed-width C FFI façade
          (ABI checks, opaque handles)
                     |
          C23 kernel vMAR.ML M01–M05
                     |
       Frozen traces and independent
       R historical oracle fixtures
```

The Python/R bindings must never be imported by the independent historical
oracle scripts. The diagram shows logical use, not an implemented wrapper.

### F4-C01: Shared library and distribution

- Retain `libvmar_ml.a` as an installable C23 static archive; introduce an
  opt-in shared target without changing the tested kernel or symbol names.
- Initial validation matrix: macOS Apple Silicon and Intel **if available
  for testing**; Linux x86_64 second; Windows only after a working toolchain,
  export map, DLL loading and ABI tests exist. No platform is certified here.
- Deliver CMake install/export metadata, version compatibility policy and
  platform-specific loader instructions. `libm` remains an explicit native
  linkage dependency where required.
- Confirm `nm`/equivalent exported symbols, debug/release compatibility and
  successful external C client link from an installed prefix, not just from
  the source tree.

### F4-C02: Fixed-width ABI façade

The proposed public companion header is `include/vmar_ml/ffi.h` (future).
Its operations will return stable numeric status codes, use opaque `uint64_t`
handle tokens (registry ID plus generation, not raw pointers), `uint32_t`
for versions/status and `uint64_t` for capacities,
indexes, counts, seeds, budgets and availability masks. All conversions to
internal `size_t` are checked for overflow. Floating values are finite
IEEE-754 `double` on explicitly validated target ABIs.

| Proposed operation family | Semantics and ownership |
| --- | --- |
| `vmar_ml_ffi_query_abi` | Runtime API version, FFI major/minor, feature set, primitive sizes and supported flags; fail closed on mismatch |
| `vmar_ml_ffi_trace_*` | Create, append confirmed states/proposals, seal, count, copy selected channels and metadata, release handle |
| `vmar_ml_ffi_metrics_*` | Derive M02 from sealed trace; return numeric values plus explicit availability masks |
| `vmar_ml_ffi_regimes_*`, `vmar_ml_ffi_frontiers_*` | M03 exact output labels, profile and rule identifiers; no policy application |
| `vmar_ml_ffi_base_*` | M04 add cloned sealed trace, find, inspect and copy metadata while base owns its trace |
| `vmar_ml_ffi_evaluate_offline` | M05 paired metadata gate; copy all report fields and distinguish status, comparability and equivalence |
| `vmar_ml_ffi_status_message` | Status-to-readable-message conversion with defined buffer length rules |

These are **proposed names**, not existing F3 symbols. Before implementation
approve exact function signatures, version layout, error codes, required
buffer sizes and availability flags. All getters for arrays or strings
should use one of two explicit patterns:

1. Caller-allocated output buffers with `capacity`, `written` and
   `required`; return an insufficient-capacity status without overflowing.
2. A two-call size query followed by copy into a caller-owned buffer.

Never return a borrowed `double *` or `char *` beyond a native handle's
lifetime through Python/R. Preserve `k=0`, accepted/rejected proposal order,
separate observed/learning clocks and actual `uint64_t` presence masks.

### F4-C03: ABI and error behavior

- Binding initialization queries and validates FFI major version and
  capabilities before any handle is created. A mismatch is a deterministic
  error, not a segmentation fault or an implicit downgrade.
- Error paths do not mutate successfully constructed objects or partially
  publish output values. A `NO_COMPARABLE` M05 result is data, not an API
  exception. The same applies to `INSUFFICIENT_DATA` and missing channels.
- The FFI tracks handle kinds (trace/base/report where applicable), rejects
  invalid/zero type combinations, guards integer overflow and prevents
  double-release through a generation-checked handle registry. Concurrent
  read access requires sealed input; mutation
  is single-writer unless separately proven thread safe.
- Input UTF-8 strings are copied on ingestion. A returned string is copied
  to the caller's buffer with documented byte count, terminator and encoding.
- No exposed Python/R object may retain memory from a freed C trace/base.
  Zero-copy array access is **excluded** from the first F4 release.
- Lifecycle status/error mapping is explicit; errors include invalid
  argument, ABI mismatch, state/order, dimension/capacity, numeric overflow,
  allocation, duplicate and not found. Existing C `status.h` values are
  treated as a historical source, not silently remapped.

## 4. Python consumer contract

**Initial choice proposed:** `ctypes` from the Python standard library,
bound only to the fixed-width façade. It supports a Python 3.10+ baseline
without introducing NumPy as a compulsory dependency. Later vectorized
NumPy adapters remain optional and must copy their native inputs/outputs.

Proposed distribution import name: `vmar_ml`; proposed distribution name:
`vmar-ml`. Both require name-availability and publication approval checks.
Public package structure to implement later:

```text
python/
  pyproject.toml
  src/vmar_ml/__init__.py
  src/vmar_ml/_native.py       # load and type the shared library
  src/vmar_ml/_errors.py       # deterministic error mapping
  src/vmar_ml/trace.py
  src/vmar_ml/metrics.py
  src/vmar_ml/regimes.py
  src/vmar_ml/base.py
  src/vmar_ml/evaluation.py
  tests/test_trace.py
  tests/test_metrics.py
  tests/test_evaluation.py
  README.md
```

Python semantic types (proposed):

- `Trace`: owned native handle, `close()`, context manager, sealed-state
  protection, idempotent cleanup and read-only snapshot access.
- `State`, `Attempt`, `Metrics`, `Regime`, `Frontier`: immutable typed
  results; `None` represents absent data, not `0.0`.
- `LearnedBase`: owns clones of sealed traces and returns value copies,
  never borrowed mutable native pointers.
- `EvaluationCase`, `EvaluationReport`, `Comparability`: complete source
  metadata, strict paired M05 gate and an explicit NOT_TESTED equivalence
  field, preserving differences only when available.
- Native exceptions inherit `VmarMLError`, with stable status attributes
  and specific invalid-input/ABI/numeric/memory variants; comparability
  outcomes are **not** thrown as exceptions.

`_native.py` must assign both `argtypes` and `restype` for every function
before the first call. Never use `ctypes.c_char_p` as a long-lived borrowed
string or reinterpret C `size_t` without the ABI check. Load the library
from an installed wheel/package resource or an explicit validated path,
not from untrusted arbitrary filesystem search directories.

Suggested installation phases:

1. **Developer:** source checkout + CMake shared target + editable Python
   install with explicitly supplied native-library path.
2. **Research release:** versioned source distribution and platform-matched
   wheels after local wheel-install and clean-environment tests.
3. **Public publication:** PyPI only after final license, packaging, signing
   and CI decisions. No publication is authorized in F4 design.

Python packaging uses `pyproject.toml`, modern builds and platform-specific
wheels for compiled native artifacts. Do not claim that one macOS wheel is
portable to Linux or across CPU architectures.

## 5. R consumer contract

The new R package is **separate** from the historical oracle source
directory `ML.DSNeuralRNAS/R/`. Working name: `vMAR.ML` (subject to package
name and namespace validation). Proposed layout:

```text
R/vMAR.ML/
  DESCRIPTION
  NAMESPACE           # generated by roxygen2
  R/trace.R
  R/metrics.R
  R/regimes.R
  R/base.R
  R/evaluation.R
  src/bridge.c         # .Call native wrapper and handle validation
  src/init.c           # registered routines; no dynamic lookup
  tests/testthat/
  man/                 # generated from roxygen2
  README.md
```

- R functions expose named lists/data.frames using Spanish-friendly
  examples while keeping English function/API names and errors canonical.
- Use `.Call` with registered native routines and external pointers
  (externalptr) owning a small R-side native wrapper of the opaque FFI token.
  Finalizers release exactly once and free that wrapper; a user-visible
  close method clears the external pointer.
- Convert C bitmask-missing channels to R `NA_real_` while retaining an
  explicit `available`/`present` mask; never infer presence from zero.
- Preserve scalar numeric double semantics, integer counts and precision
  (do not silently coerce potentially large `uint64_t` counters to 32-bit
  R integers). For unrepresentable values, specify error or safe string
  representation and test it.
- Document every exported function using roxygen2: parameters, return,
  assumptions, examples, ownership and status handling. Generate and
  verify NAMESPACE and `man/*.Rd`; test with `testthat`, then run
  `R CMD check` in a clean environment.
- Keep independent historical R oracles in `reference/`, outside binding
  test imports. The binding tests and R–C23 parity are **different gates**.

## 6. API equivalence map and consumer-level tests

| F3 family | Python interface (future) | R interface (future) | Verification |
| --- | --- | --- | --- |
| M01 trace | `Trace`/`State`/`Attempt` | `trace_create`, `trace_add_*`, `trace_seal` | k=0, rejected proposal, masks, lifecycle |
| M02 metrics | `compute_metrics` | `metrics_compute` | finite values, missingness, α, zero baseline |
| M03 regimes | `classify_regimes`, `detect_frontiers` | `regimes_classify`, `frontiers_detect` | historical labels and priority, no actions |
| M04 base | `LearnedBase` | `base_create`, `base_add`, `base_get` | heterogeneous dimensions, clone and source provenance |
| M05 evaluation | `evaluate_offline` | `evaluate_offline` | seven frozen cases, full reason masks and null equivalence |

**Minimum required cases** (all are acceptance gates, not merely examples):

- 64-bit and 32-bit primitive boundaries where targets are supported;
  rejected wrong ABI version; correct symbol loading and cleanup.
- Constructor failures leave Python/R objects uninitialized without leaks;
  double close and stale-handle access are safe and deterministic.
- A C view's theta and text data remain valid only while owned; Python/R
  copies stay valid after explicit native close.
- Cases with `loss=0` and loss unavailable remain distinguishable in both
  consumers. Missing historical theta under STRIDED capture stays missing.
- Exact confirmed state count, rejected-attempt accounting, base provenance,
  clock identity, cohort/split and historical R fixture parity.
- Strict paired M05 compatible, metadata mismatch, missing final loss,
  zero baseline, different seed/budget and no causal/equivalence claims.
- Invalid UTF-8, malformed sizes/lengths, overflow, nonfinite numbers,
  empty arrays, invalid indices, nullable IDs and resource cleanup.
- Sanitizers/static analysis for native code; `pytest` and Python memory
  lifecycle checks; `testthat` and `R CMD check` in R; repeat CTest/Make
  M01–M05 on every update.
- Compatibility smoke in CLion/macOS, RStudio and Python 3.10+, including a
  clean virtual environment; Colab only when Linux artifact compatibility
  and correct native installation have been demonstrated.

## 7. Implementation stages and stop conditions

| Stage | Deliverable | Acceptance gate |
| --- | --- | --- |
| F4.0 contracts | Approve this document, exact FFI signatures, ownership/ABI and release matrix | Written decision log and source-to-target mapping |
| F4.1 C FFI | Shared library, ABI query, copied output buffers, install/export, C smoke | New CTest suites + 5/5 original regression + symbol and installation test |
| F4.2 Python | ctypes bindings, typed objects, tests, example notebooks, `pyproject.toml` | `pytest`, wheel install, native memory/ABI tests and independent oracle preserved |
| F4.3 R | `.Call` package, externalptr, roxygen2, registration, testthat | R CMD check PASS + original R–C23 oracles after F4 changes |
| F4.4 publication preparation | Version/CITATION/license/CHANGELOG/docs/examples, platform artifacts | Clean-machine replay, SHA, provenance, license approval; no external release without authorization |

Every stage has its own `evidencia/F4_X/` with compile/test logs,
OS/compiler/interpreter versions, fixtures, independent R oracle output,
exit code, and SHA-256. When the R historical files live separately, an
interactive `file.choose()` runner shall remain available as in F3.1–F3.4.
Any failing gate freezes the stage with recorded evidence, never a
fabricated PASS. A significant ABI revision requires an explicit version
decision; the present development 0.1.0 is not silently declared stable.

The runnable **F4.0 contract-review baseline gate**, including CLion,
RStudio and separate new SHA logs, is in `docs/F4_0_REVIEW_VALIDATION.md`.

## 8. Documentation and example acceptance before release

The first release must provide:

- English `README.md` and Spanish `README.es.md`, clearly describing
  **what exists**, what is experimental, and what remains out of scope.
- C23 installation, first run, source-to-binary build and a runnable
  comparison example. The first F3-only example already exists at
  `examples/c/01_evaluate_frozen.c`.
- Python `quickstart` (install, import, create trace, metrics, compare two
  frozen runs, `close()`/context manager), RStudio analogue, and separated
  proof of CSV/oracle parity. Prototype examples must carry NOT YET
  IMPLEMENTED labels until their APIs actually exist.
- An API reference for every public function, with signatures, return
  types, ownership, missingness, failures and examples.
- Compatibility matrix (platform, CPU, compiler, Python/R versions),
  protocol/feature version, changelog, citation, license, contribution and
  security/contact policies, and reproducibility instructions.
- A **no native binary** contingency for notebook environments: fail with
  a clear message and a documented build/install recipe, never silently
  replace M01–M05 by an unrelated Python reimplementation.

Publication checklist: `docs/PUBLICATION_READINESS.md`.
Usage and reproducible example map: `examples/README.md`.

## 9. Decisions originally required before F4.1 implementation

1. **ABI façade (recommended):** approve fixed-width, opaque-handle FFI in
   addition to the existing C23 API. Alternative: direct `ctypes.Structure`
   against F3, which has greater portability and safety risk.
2. **Python baseline (recommended):** Python 3.10+ with standard-library
   `ctypes`, optional NumPy, source-first development. Platform wheels
   only after validated platform builds.
3. **R baseline (recommended):** a dedicated `.Call` package using
   roxygen2/testthat, not a dependency on the historical oracle package.
4. **Initial supported systems:** authorize which macOS CPU targets and
   Linux/Windows targets can actually be tested before declaring support.
5. **Version and public naming:** approve version transition on ABI change,
   Python distribution/import names, R package name and licensing policy.

The initial fixed-width and opaque-handle approach was approved and the F4.1
C façade is implemented for review. The remaining naming, licensing, target
platform and consumer release decisions are unresolved. **No F4 component
has been published.**

## 10. Authoritative implementation references

- Python `ctypes` (prototypes, ownership, native-call semantics):
  https://docs.python.org/3/library/ctypes.html
- PyPA project packaging and platform-specific wheels:
  https://packaging.python.org/en/latest/tutorials/packaging-projects/
- R Foundation *Writing R Extensions* (`.Call`, routine registration,
  external pointers and R package checks):
  https://cran.r-project.org/doc/manuals/R-exts.html
- CMake `add_library` and shared-library build rules:
  https://cmake.org/cmake/help/latest/command/add_library.html

This specification formalizes the F2 D07/V15/V16 consumer requirements
without changing the approved observational meaning of M01–M05.
