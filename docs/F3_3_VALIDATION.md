# F3.3 M04 observational learned-base registry

## Scope and scientific boundary

F3.3 implements the approved F2 M04 requirement as an **observational
registry** of heterogeneous learned-variable trajectories. It introduces
`base.h` and `base.c` with `vmar_ml_base_create`, `vmar_ml_base_add`,
`vmar_ml_base_get`, `vmar_ml_base_find`, `vmar_ml_base_seal` and ownership
operations. It also adds `vmar_ml_trace_clone`, which preserves the complete
M01 event stream and theta retention policy by replaying a sealed trace.

The historical R reference is `ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R`
(0.1.0; commit `556c75ab7539e98ef887c47e88b3f10e5238e9dd`).
The independent oracle checks the historical registry operations
`ml_crear_base_dinamica_aprendida`, `ml_agregar_variable_base_aprendida`
(`reemplazar=FALSE`) and `ml_validar_base_dinamica_aprendida` using frozen,
structurally integrated mock records. This checks **registry and provenance
correspondence**, not training, loss, model weights or learned semantic roles.

The conceptual F2 relationship is `BA = {DA(x1), ..., DA(xm)}` with a link to
each BO observed source. A different parameter count, state count, unit,
observed clock or learning clock is allowed for every variable. M04 does not
merge, align, truncate or interpolate those histories. Cross-variable
correlation/coupling, learned roles, Hessian values and causal comparison are
**not inferred or implemented**. M05 retains responsibility for future
comparability and explicitly approved alignment policies.

## Contracts and ownership

- Every ingested source trace must be sealed. The base deep-clones it,
  including run/source metadata, k=0, accepted and rejected proposals,
  confirmed states, optional theta captures and channel availability.
- The caller can destroy the original trace immediately after `base_add`.
  The base owns its copies. A `base_get` view borrows strings and a read-only
  trace pointer that stay valid until `base_free`.
- Required per-variable metadata: observed-base ID, observed-source ID,
  observed units, observed-clock ID and learning-clock ID. An optional
  diagnostic-reference ID is stored as a reference, not invented evidence.
- `present_any` is the union of channel-availability bits over confirmed
  states; `present_all` is their intersection. Missingness is **not zero**.
- Distinct variables may have different `p`, state counts and attempt counts.
  A duplicate variable identifier is rejected with `VMAR_ML_ERR_DUPLICATE`.
  No implicit replacement of an existing scientific record is performed.
- `base_seal` prevents additions. Existing base/trace data remain read-only;
  invalid additions do not mutate the collection or transfer source ownership.

## Frozen structural fixture

| Variable | p | States | Attempts | Observed clock | Learning clock | any/all mask |
| --- | ---: | ---: | ---: | --- | --- | --- |
| temperatura | 1 | 3 | 3 | segundos | k_iter | 363 / 363 |
| demanda | 2 | 2 | 1 | dias | tiempo_optimizer | 355 / 33 |

The temperatura trace has one rejected proposal followed by two accepted
ones. The demanda trace uses STRIDED theta capture and has missing gradient,
observed time and parameter snapshot in its second confirmed state. The
historical R fixture reconstructs these fields independently and uses the
original R base registry to preserve their identities and source metadata.
No semantic equivalence of dynamic training algorithms is asserted.

## Current execution evidence

| Gate | Current result |
| --- | --- |
| Strict GCC C23 `-Wall -Wextra -Wpedantic -Werror` | PASS in preparation workspace |
| M01–M03 regression suites | PASS in preparation workspace |
| New M04 suite `test_base` | PASS in preparation workspace |
| C23 output `build/base_c.csv` | PASS; two heterogeneous rows |
| GCC `-fanalyzer` static check | PASS without warnings |
| ASan/UBSan M04 suite | PASS with `detect_leaks=0`; leak detection pending |
| Historical R structural oracle | Not executed in preparation workspace (Rscript unavailable) |
| AppleClang 17/CMake/CTest 4/4 | Pending on researcher's Mac |
| Final source/CSV SHA-256 | Pending researcher's evidence collection |

F3.1 and F3.2 previously passed independent C23/macOS and historical R checks.
These results do not automatically certify M04.

The four C23 source suites contain 280 explicit `CHECK` assertions (108 in the
new M04 suite), plus repeated runtime checks inside loops. The M04 suite also
passed separately with GCC `-fsanitize=address,undefined`, while
`ASAN_OPTIONS=detect_leaks=0` was necessary because LeakSanitizer cannot run
in the current execution environment. No leak-free certification is claimed.

## CLion / Terminal macOS sequence

From the updated `vMAR.ML` root (make a backup of the preceding checkpoint
and preserve all `evidencia/F3_2` logs):

```sh
mkdir -p evidencia/F3_3
set -o pipefail
cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/F3_3/01-cmake.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/F3_3/02-compilacion.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/F3_3/03-ctest.log
make check 2>&1 | tee evidencia/F3_3/04-make-check.log
make build/emit_base
./build/emit_base > build/base_c.csv
```

Expected CTest: `100% tests passed, 0 tests failed out of 4`.
Expected Make: `test_trace PASS`, `test_metrics PASS`, `test_regimes PASS`,
`test_base PASS`.

## Independent RStudio sequence with separate R project folder

In RStudio R (copy code without `>` or `+` console prefixes):

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/base_c.csv"))
source("reference/run_in_RStudio_F3_3.R", encoding = "UTF-8")
```

The dialog selects the historical file
`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R`.
The C23 and R projects remain separate. After **actual execution**, expect:

```text
R–C23 independent M04 STRUCTURAL oracle PASS, variables=2, dimensions=1+2
Codigo de salida: 0
```

The runner writes `evidencia/F3_3/05-paridad-estructural-r-c23.log` and
`evidencia/F3_3/06-sesion-r.txt`. To pin the exact local files in Terminal:

```sh
shasum -a 256 \
  build/base_c.csv \
  reference/oracle_base.R \
  reference/run_in_RStudio_F3_3.R \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R" \
  > evidencia/F3_3/07-sha256.txt
```

## Acceptance decision

PASS for F3.3 requires (1) AppleClang/CMake/CTest 4/4 and Make 4/4, (2) R
historical structural parity of both variable records with exit code 0,
(3) immutable metadata, availability and heterogeneity tests, and (4) source
provenance, SHA-256 and logs. Missing executions remain PENDING, not PASS.

F3.4 M05 retrospective evaluation, R/Python consumer bindings and the
separately planned intervention layer are outside F3.3.
