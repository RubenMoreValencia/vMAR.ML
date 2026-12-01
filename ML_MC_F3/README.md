# ML-MC-F3 | Audited real-engine adaptive intervention

This milestone couples the existing C23 vMAR.ML decision layer to the
existing vMAR.MLP learning engine through explicit callbacks. vMAR.ML itself
does **not** link to, reimplement, or own that engine.

Three fixed initial conditions are evaluated in paired arms (fixed eta=0.03
versus historical reactive recursive meta-control), with the same identity
1×1 MLP, three samples, MSE loss, 24 Euler updates and source vMAR integrator.
The C23 consumer writes 150 observed states, 144 actual-application receipts,
and three M05 strict-pair descriptive reports.

Run from the vMAR.ML root, with vMAR and vMAR.MLP in sibling directories:

    bash ML_MC_F3/scripts/run_clion_MC_F3.sh

Then execute in RStudio:

    source("ML_MC_F3/reference/run_in_RStudio_MC_F3.R", encoding="UTF-8")

Only after the R oracle passes, generate SHA-256 evidence:

    bash ML_MC_F3/scripts/sha256_MC_F3.sh "/path/to/ML.DSNeuralRNAS/R"

R computes the linear gradient flow independently and executes the original
historical R policy; this is parity for a specified M0 linear case, **not**
full R neural-engine equivalence. Results are not tuned after observation.
M05 comparability is not statistical equivalence and does not imply causal
superiority. See README.es.md for the complete Spanish research protocol.
