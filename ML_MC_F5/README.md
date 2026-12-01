# ML-MC-F5 · Integrated Context Sensitivity Study

**Audited milestone closed:** researcher-reported AppleClang CTest 17/17 (integrated consumer) and 11/11 (kernel), independently recomputed R–C23 oracle PASS (900 states, 864 receipts, 864 metrics and 18 within-engine pairs), and SHA-256 verification 31/31 OK. See [audit closure](../docs/ML_MC_F5_CIERRE_AUDITADO.md). The full generated R figures, CSVs, session logs and digest file remain on the researcher's Mac and are not bundled into Git.

One controlled, paired C23 experiment comparing the original historical **fixed** and **reactive-recursive** meta-control policies on two genuine vMAR learning engines and three declared mathematical contexts. No policy is retuned based on outcomes.

**Engines:** `vMAR.MLP` (three-sample supervised MSE), `vMAR.MLP.RL` (four-transition frozen-target Bellman full-output MSE). The native RL semi-gradient is **not** TD-RMSE. Both execute real C23 updates through the F3 meta-control adapter, with M01 traces, M02 metrics, **post-seal retrospective M03 regime/frontier labels**, and within-engine/within-context M05 pairs. Retrospective M03 does not influence intervention.

**Protocols** (`cases/01_protocolos_dinamicos.csv`):

- `regular`: no change, **F4 regression control**.
- `periodic`: additive target offset `0.35 * (-1) ** floor((k-1)/3)`, seven alternating changes over 24 updates.
- `switch`: offset zero through update 12; `+0.70` from update 13.

The offset changes supervised labels `y_i` or RL rewards `r_i` only. The original seeds (21, 37, 51), initial parameters, network structures, fixed replay transitions, discount gamma=0.9, integrator Euler, policy definitions and 24-update budget are preserved. These are **external target changes**, not presumed endogenous oscillations. The M03 labels remain measured observations.

**Interpretation safeguards:** `external_loss_jump` measures the objective change between successive steps with parameters unchanged; `update_loss_delta` measures only the real update effect on the current objective. M02 total delta includes both. `nominal_probe` measures the learned model against a **constant original F4 objective** at every step, so outcomes can be compared without confusing a moving objective with an optimizer failure. Final M05 comparisons are made only within the same engine, seed and protocol; cross-engine absolute MSE values are not comparable.

### Run (Mac / CLion)

Place `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` and `vMAR.ML` as sibling directories. From `vMAR.ML`:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Expected native outputs: 900 state rows, 864 receipt rows, 864 M02 rows and 18 M05 pairs. A total of 36 independent trajectories are recorded.

### Independent R oracle (RStudio)

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/mc_f5_evaluation_c.csv"))
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding="UTF-8")
```

The independent R oracle reads the original historical `ML.DSNeuralRNAS` policy and the original R Bellman implementation in `vMAR.MLP.RL`, then independently computes the analytical gradients, M03 retrospective labels and 2,646 row-level parity checks. It creates a four-panel dynamics figure, a separate M03 timeline map, a six-row contextual summary and R session logs.

### Evidence integrity after the RStudio PASS

```bash
bash ML_MC_F5/scripts/sha256_MC_F5.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt
```

**Observed result:** fixed learning rate `0.03` achieved lower final and fixed-reference loss in all 18 within-context pairs; the historical adaptive policy reduced its mean rate to roughly `0.0031–0.0042`. These outcomes characterize this frozen mathematical bank, not a universal controller ranking. See [README.es.md](README.es.md) for the scientific contract, exact equations and interpretation limits.
