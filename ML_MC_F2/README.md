# ML-MC-F2 | C23 adaptive meta-control: verifiable pure semantics

This is the approved second milestone after the independent R-only contract
audit **ML-MC-F1**. It extends `vMAR.ML` without changing its observational
M01–M05 contracts. The `legacy_r_meta_control_0_1_0` profile is implemented
in the independent header `include/vmar_ml/meta_control.h`.

## Status and scientific scope

- **Observation:** online classification from current/previous loss,
  gradient norm and parameter velocity (historical ordered R rules).
- **Decision:** conservative, reactive and aggressive policies; local or
  recursive proposed learning rates, including clipping and R fallbacks.
- **Observational evaluation:** 18 legacy configurations, two cohort-based
  scores and six-criterion Pareto. The supplied five arms must have their
  comparability verified by their origin; ranking is descriptive, not causal.
- **Intervention NOT IMPLEMENTED:** no optimizer, weights, callbacks, or
  `application_receipt` are included. Actual application in a training engine
  belongs to MC-F3. Never call `eta_proposed` an applied learning rate.

## Run CLion / terminal on macOS

From the `vMAR.ML` repository root:

```bash
bash ML_MC_F2/scripts/run_clion_MC_F2.sh
```

This configures/compiles the existing M01–M05 library plus meta-control,
runs CTest with shared/static checks, performs strict C23 Make checks,
emits five CSVs and executes a C23 example. The frozen F1 inputs are in
`ML_MC_F1/cases/` and are not modified.

## RStudio R (the original R project may reside in another directory)

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/mc_f2_decisions_c.csv"))
source("ML_MC_F2/reference/run_in_RStudio_MC_F2.R", encoding = "UTF-8")
```

The R runner invokes the original historical functions from the separate
`ML.DSNeuralRNAS/R/` source location (automatic known path, environment
variable `ML_DSNEURALRNAS_R_DIR`, or one-time file chooser). It directly
recomputes all values, then compares them to the C23 emitter. Do **not**
call this oracle PASS until it has actually run in RStudio.

Once R reports PASS, preserve SHA-256 evidence:

```bash
bash ML_MC_F2/scripts/sha256_MC_F2.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
```

Expected sizes including CSV header: 30, 11, 43, 6 and 19 rows;
104 substantive cases in total. RStudio writes the per-case audit,
session information, log and graph into `evidencia/ML_MC_F2/`.

## API minimal example

```bash
make build/example_meta_control
./build/example_meta_control
```

See `examples/c/03_meta_control.c` for `observe → classify → propose`,
always displaying `engine_application=NOT_PERFORMED`.

Version: `mc_contract_v1` / implementation `ML-MC-F2`.
