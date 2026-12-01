# ML-MC-F4 | Cross-engine learning dynamics

This bounded experimental study applies the same historical reactive-recursive
meta-control policy and a fixed-rate reference to two **real C23** engines:
`vMAR.MLP` supervised regression and `vMAR.MLP.RL` frozen-target Bellman Q
training. The latter is a public native RL training facade, not a simulated
optimizer. `vMAR.ML` remains an independently compiled observer/decision and
receipt-verification library.

The fixed bank has three explicit initial parameter vectors per engine,
24 updates per arm, six valid **within-engine** M05 comparisons, 300 M01
states, 288 actual-update receipts and 288 M02 metrics.

Run from the vMAR.ML project root, with vMAR, vMAR.MLP, and vMAR.MLP.RL
in sibling directories:

```bash
bash ML_MC_F4/scripts/run_clion_MC_F4.sh
```

Then run in RStudio:

```r
source("ML_MC_F4/reference/run_in_RStudio_MC_F4.R", encoding="UTF-8")
```

Only when the independent historical-R oracle passes, run
`bash ML_MC_F4/scripts/sha256_MC_F4.sh /path/to/ML.DSNeuralRNAS/R`.

**Scientific constraints:** Bellman full-output MSE is not the same endpoint
as supervised MSE; TD-RMSE is not a gradient; RL uses a fixed target network.
Do not compare absolute loss or energy across engines. A success receipt
attests to a native update and verified before/after parameters, not to
optimization superiority. See README.es.md for the detailed protocol.
