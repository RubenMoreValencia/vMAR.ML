# F4.0 specification review and evidence procedure

This document is an **acceptance plan for contracts**, not evidence that
Python/R bindings or the shared library exist. F3 evidence remains frozen.
The independent R procedure here writes to `evidencia/F4_0`, never to
`evidencia/F3_4`.

## 1. Review first

1. Read `docs/F3_CONSOLIDATED_CLOSURE_2026-11-28.md` and confirm the
   reported F3.1–F3.4 gates match the original Mac logs.
2. Read `docs/F4_TECHNICAL_SPEC_2026-11-28.md`; decide FFI façade,
   Python 3.10+ baseline, R `.Call` bridge, platforms and ABI version.
3. Check `docs/PUBLICATION_READINESS.md` and `examples/README.md`; no
   unimplemented Python/R interface may be advertised as functional.
4. Do not replace the original historical R source scripts or copy them
   into the C project. Retain their independently verified SHA files.

## 2. CLion Terminal macOS — check existing native baseline

From the updated `vMAR.ML` root in CLion Terminal:

```sh
mkdir -p evidencia/F4_0
set -o pipefail

cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/F4_0/01-cmake.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/F4_0/02-compilacion.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/F4_0/03-ctest.log
make check 2>&1 | tee evidencia/F4_0/04-make-check.log

make build/example_evaluate_frozen
./build/example_evaluate_frozen \
  2>&1 | tee evidencia/F4_0/05-ejemplo-c23.log

make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

Expected CTest: `100% tests passed, 0 tests failed out of 5`.
Expected Make: five individual PASS messages. Expected example:

```text
baseline=baseline-fixed candidate=candidate-frozen comparable=0 difference=0.20 relative=0.25 equivalence_tested=0
```

The expected results are not a substitute for running the commands on the
researcher's Mac. F4.0 must preserve historical `evidencia/F3_*` files.

## 3. RStudio — independent M05 regression from a separate R folder

Execute in RStudio, without typing the console `>` or `+` prefixes:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/evaluation_c.csv"))
source("reference/run_in_RStudio_F4_0.R", encoding = "UTF-8")
```

Choose the existing historical file from the separate folder:

`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R`

Expected oracle result on actual successful execution:

```text
R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=7, protocol=strict_paired_final_loss_v1
Codigo de salida: 0
```

This regression is intentionally an **existing M05 reference gate**; it
does not claim that Python, R `.Call`, FFI or native shared-library tests
have passed. It keeps the same source/oracle separation as F3.

## 4. Capture F4.0 provenance without altering F3 logs

After the RStudio run, execute in CLion Terminal:

```sh
shasum -a 256 \
  docs/F3_CONSOLIDATED_CLOSURE_2026-11-28.md \
  docs/F4_TECHNICAL_SPEC_2026-11-28.md \
  docs/PUBLICATION_READINESS.md \
  examples/c/01_evaluate_frozen.c \
  build/evaluation_c.csv \
  reference/oracle_evaluation.R \
  reference/run_in_RStudio_F4_0.R \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R" \
  > evidencia/F4_0/08-sha256.txt

wc -l evidencia/F4_0/08-sha256.txt
```

Eight lines are expected. Inspect their digest format and compare with the
actual files before declaring immutable provenance. The contracts are
accepted for implementation **only after explicit user approval**, not
merely because regression tests passed.
