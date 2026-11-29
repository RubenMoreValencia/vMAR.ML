# F4.1 — Shared C23 library and FFI ABI (M01–M05)

**Status:** C23 implementation and Linux/GCC local checks completed;
the researcher subsequently confirmed **macOS CTest 7/7, Make 6/6,
shared library symbol export, staged CMake installation, independent
R–C23 M05 PASS and eight-file SHA manifest**. Full SHA values were not
independently transferred for inspection. F4.1 functional/installation
closure is accepted on this reported evidence.
**Independent baseline:** F3 closed according to the researcher's reported
AppleClang and RStudio evidence. F4.1 must not modify those reports.

## Scientific and ABI scope

This increment supplies `include/vmar_ml/ffi.h` and `src/ffi.c`:

- Fixed-width scalar records, ABI 1.0 handshake, kernel API 0.1.0 handshake,
  feature bitmask for M01–M05, runtime record sizes and pointer width.
- Generation-checked 64-bit trace/base handles, double-release and stale
  handle rejection; metadata and theta copied to caller-owned buffers.
- All M01–M05 operations are delegated to the historical C23 kernel;
  M03 emits labels/rules and M05 only retrospective descriptions.
- String copy supports a size query (`buffer=NULL`, `capacity=0`), returns
  byte requirements **including NUL**, and does not truncate on overflow.
- **Single-threaded only** for this FFI handle registry. It is a development
  ABI, not a stable/public cross-platform binary contract yet.

Not part of F4.1: the later F4.2 Python `ctypes` consumer, R `.Call` consumer
package, universal binary, Windows DLL, intervention, causal effect or
statistical equivalence. The Python source consumer was implemented in F4.2;
independent historical R oracles remain separate from the FFI.

## 1. CLion Terminal — macOS (from `vMAR.ML`)

First incorporate the delivered F4.1 source files into the **same** C
project directory; the historical R checkout stays in its existing place.
Do not paste R syntax into the CLion terminal.

```sh
mkdir -p evidencia/F4_1
set -o pipefail

cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/F4_1/01-cmake.log

cmake --build build-vmar-ml \
  2>&1 | tee evidencia/F4_1/02-compilacion.log

ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/F4_1/03-ctest.log

make check 2>&1 | tee evidencia/F4_1/04-make-check.log

make shared 2>&1 | tee evidencia/F4_1/05-shared.log

make build/example_ffi_smoke
./build/example_ffi_smoke 2>&1 | tee evidencia/F4_1/06-ffi-ejemplo.log

make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

Expected **only after observed execution**: CTest 7/7 when shared is ON
(`test_ffi_shared` explicitly links the dynamic library); Make 6/6; FFI
demo exit 0 and one line:

```text
ffi_abi=1.0 features=31 run=ffi-demo states=1
```

The M05 CSV must exist for the independent R oracle. The F3 reports and
logs in `evidencia/F3_*` must remain untouched.

### Shared-library and installed-prefix evidence

```sh
ls -lh build/libvmar_ml.dylib
nm -gU build/libvmar_ml.dylib | grep 'vmar_ml_ffi_'

cmake --install build-vmar-ml --prefix "$PWD/build-vmar-ml/stage" \
  2>&1 | tee evidencia/F4_1/07-instalacion.log

find build-vmar-ml/stage -type f
```

Inspect the installed header, static and shared libraries and CMake export.
`nm` should list FFI symbols; absence of any expected symbol fails F4.1.
The `test_ffi_shared` CTest verifies actual runtime linking; a subsequent
external C consumer against the installed prefix is a remaining release
gate if its cross-platform loader setup is not yet verified.

On Linux, `make shared` produces `build/libvmar_ml.so`; use
`nm -D --defined-only` instead of macOS `nm -gU`.

## 2. RStudio R — historical independent M05 regression

The R historical scripts stay at their previously established location:
`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/`.
No relocation, R package installation or manual path concatenation needed.

Execute in the RStudio **R console**:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/evaluation_c.csv"))
source("reference/run_in_RStudio_F4_1.R", encoding = "UTF-8")
```

Choose `ml_evaluacion_politicas_control.R` when prompted. The independent
oracle must load only historical R and the C-emitted CSV, never the FFI.
Expected output, subject to actual execution:

```text
R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=7, protocol=strict_paired_final_loss_v1
Codigo de salida: 0
```

The runner writes `evidencia/F4_1/08-oraculo-r-c23.log` and
`evidencia/F4_1/09-sesion-r.txt` even though the original F3.4 evidence
is already closed. A nonzero R exit stops the runner.

## 3. SHA-256 and acceptance

Return to the **CLion Terminal**:

```sh
shasum -a 256 \
  build/libvmar_ml.dylib \
  include/vmar_ml/ffi.h \
  src/ffi.c \
  tests/test_ffi.c \
  build/evaluation_c.csv \
  reference/oracle_evaluation.R \
  reference/run_in_RStudio_F4_1.R \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R" \
  > evidencia/F4_1/10-sha256.txt

wc -l evidencia/F4_1/10-sha256.txt
```

Expected count is **8 files**; hash equality to a different platform is
not required. Preserve source, environment/version logs and the precise
SHA values. Acceptance of F4.1 requires real macOS CTest/Make/shared
results, evidence of native dynamic symbol loading, RStudio M05 PASS and
SHA records. If any fails, retain the failure log and do not close F4.1.

## 4. Local verification already performed on the supplied source

- Linux/GCC with strict `-std=c2x -Wall -Wextra -Wpedantic -Werror`:
  six C23 Make tests PASS (five F3 regressions plus `test_ffi`).
- Native shared `.so` built and `test_ffi.c` linked/runs dynamically.
- Executable FFI C demo prints the expected ABI/features/run/count line.
- Native sanitizer run under ASan+UBSan and GCC static analysis passed;
  LeakSanitizer was not available in this environment and is **not** claimed.
- CMake/CTest and Rscript were unavailable in the original Linux workspace;
  macOS CTest 7/7 and independent RStudio M05 PASS were **subsequently
  reported by the researcher**, not rerun in that Linux workspace.

F4.1 is **functionally closed on the researcher's macOS evidence**. F4.2
Python was subsequently implemented and tested; the F4.3 R `.Call` consumer
remains a separate future milestone.
