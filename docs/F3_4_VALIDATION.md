# F3.4 — M05 Retrospective observational evaluation

## Scientific contract and implemented scope

The approved F2 C08/D06/V14 requirement is implemented by
`vmar_ml_evaluate_offline()` in `evaluation.h` and `evaluation.c`.
It accepts **two already sealed M01 trajectories**, a caller-designated
baseline and a candidate, plus their documented experimental metadata. It
does not train, generate policies, alter learning rates, apply interventions,
choose an action, construct a ranking or claim a causal effect.

F2's historical R module is
`ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R` at audited commit
`556c75ab7539e98ef887c47e88b3f10e5238e9dd`.
**Important distinction:** its `ml_comparar_politicas_control()` generates
policy-dependent plans on a common frontier and `ml_ranquear_politicas_control()`
produces an interpretive ranking. Neither is a comparable experiment with
separately executed fixed baselines. They are intentionally not translated
to C23 M05. The independent R test uses the historical module's published
`ml_normalizar_01()` only as a sanity check for the orientation of observed
loss, and independently implements the F2 **strict paired comparison** rules
in base R. This is independent **protocol/fixture parity**, **not** direct
historical algorithm equivalence or causal validation.

### Input contracts

`vmar_ml_eval_case` contains a sealed trace, architecture, cohort, split,
dynamics mode, integrator, policy identity, metric source, fixed seed and
documented total attempt budget. The trace already carries run ID, variable,
dataset, loss definition, engine and source revision; they are never replaced
by guessed labels. Every named field is required. Budget must be positive
and at least the sum of *physical attempts* stored across proposal summaries.
Two input cases can be drawn from different M04 registries or directly from
sealed M01 traces; M04's per-variable uniqueness is unchanged.

`vmar_ml_eval_report` borrows its ID, cohort and split pointers; the owner
must keep the input traces and metadata alive while reading those fields.
All other fields are copied scalars. Output remains unchanged after a failed
API invocation. `VMAR_ML_EVAL_NO_COMPARABLE` is a successful audit result,
not a C API error. Input traces are never mutated.

### Comparability gate (strict_paired_final_loss_v1)

Gate equality is required for dataset, variable, parameter dimension,
architecture, loss definition, cohort, train/validation/test split, dynamics
mode, integrator, total budget, metric source and seed. Two distinct run IDs
are required. The two policy IDs are recorded but may differ by design.

The default is deliberately conservative: **different seeds are not paired**,
and no cross-budget or cross-loss normalization protocol has been approved.
The mismatch `uint64_t` mask records all violated gates simultaneously.
Only zero mismatch mask permits computing a descriptive difference. A missing
last confirmed loss produces `VMAR_ML_EVAL_INSUFFICIENT_DATA` if the metadata
gate passes. Intermediate missing loss points are counted as missing rather
than imputed or treated as zero. `baseline_n_valid` and `candidate_n_valid`
count present confirmed loss samples; `*_observed_attempts` count physical
attempts (not just summaries).

For comparable final losses, the **descriptive difference** is

`baseline_final_loss - candidate_final_loss` (larger = lower observed
candidate loss). A **relative difference** is emitted only when baseline
final loss is nonzero; it is `difference / fabs(baseline_final_loss)`.
Overflow/nonfinite derived metrics return `VMAR_ML_ERR_NUMERIC` atomically.
Availability masks are authoritative, including when the true loss equals
zero. The protocol does not calculate statistical confidence intervals,
equivalence tests, intervention effects, counterfactuals or rankings. The
separate `equivalence` field is always `NOT_TESTED` (0). A comparability
gate passing does **not** establish statistical equivalence.

### Frozen evidence fixture

Seven C23 rows are independently reconstructed in R:

| Case | Outcome | Reason mask | Availability mask |
| --- | --- | ---: | ---: |
| comparable | COMPARABLE; difference 0.15; relative 0.2 | 0 | 15 |
| dataset_budget | NO_COMPARABLE; data and budget mismatch | 513 | 3 |
| split_seed | NO_COMPARABLE; split and seed mismatch | 2112 | 3 |
| missing_final | INSUFFICIENT_DATA; final candidate loss absent | 0 | 1 |
| same_run | NO_COMPARABLE; not two independent runs | 4096 | 3 |
| architecture_loss | NO_COMPARABLE; architecture and loss mismatch | 24 | 3 |
| zero_baseline | COMPARABLE; absolute difference 0.2; relative unavailable | 0 | 7 |

Both runs use a *synthetic* three-state frozen sequence; no model has been
trained by the fixture. Additional C23 unit tests cover inconsistent budgets,
ABI guards, null/empty fields, unsealed traces, independent metadata mismatch
bits, nonfinite derived differences and nonmutation on errors.

## CLion / Terminal macOS — reproducible order

Back up the preceding F3.3 checkpoint, unpack the F3.4 source snapshot into
the expected `vMAR.ML` root and retain historical `evidencia/F3_1`–`F3_3`
folders. In the **CLion Terminal**, from `vMAR.ML`:

```sh
mkdir -p evidencia/F3_4
set -o pipefail

cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/F3_4/01-cmake.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/F3_4/02-compilacion.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/F3_4/03-ctest.log
make check 2>&1 | tee evidencia/F3_4/04-make-check.log

make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

Expected CTest: `100% tests passed, 0 tests failed out of 5`.
Expected Make: `test_trace PASS`, `test_metrics PASS`, `test_regimes PASS`,
`test_base PASS`, `test_evaluation PASS`. The CSV must contain the seven
cases listed above. **Do not proceed to R if compilation or tests fail.**

## RStudio — historical R sources may be in another directory

Do not type console `>` or `+` characters. In RStudio's R console, execute:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/evaluation_c.csv"))
source("reference/run_in_RStudio_F3_4.R", encoding = "UTF-8")
```

The single dialog requests:

`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R`

The `SYJ` historical R directory stays separate from the C23 project.
On **successful actual execution**, the expected output is:

```text
R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=7, protocol=strict_paired_final_loss_v1
Codigo de salida: 0
```

The runner writes `evidencia/F3_4/05-oraculo-retrospectivo-r-c23.log`
and `evidencia/F3_4/06-sesion-r.txt`, checks Rscript exit status and raises
an R error if the oracle failed. The expected message is **not** proof until
RStudio has actually printed it. The R oracle uses independently reconstructed
input vectors, reports and gate masks; tolerance for finite numerical
fields is `1e-12 + 1e-10 * abs(R)`.

Finally, in **CLion Terminal**:

```sh
shasum -a 256 \
  build/evaluation_c.csv \
  reference/oracle_evaluation.R \
  reference/run_in_RStudio_F3_4.R \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R" \
  > evidencia/F3_4/07-sha256.txt
```

## Verification and acceptance ledger

| Gate | State |
| --- | --- |
| GCC C23 strict warnings, M01–M05 Make suites | PASS in preparation workspace |
| Seven-row C23 frozen CSV emission | PASS in preparation workspace |
| Historical R independent oracle | PENDING — Rscript unavailable in preparation workspace |
| AppleClang 17/CMake/CTest, 5/5 suites | PENDING — execute on researcher's Mac |
| Researcher's local R source and output SHA-256 | PENDING — after execution |

F3.4 closes only when both execution environments and provenance checks pass.
F3.1–F3.3 successful gates reported by the researcher remain separate
evidence; M05 does not retroactively validate any untested math/algorithm.
