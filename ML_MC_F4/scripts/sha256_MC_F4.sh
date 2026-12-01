#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
if [[ "$#" -ne 1 ]]; then
  echo 'Usage: bash ML_MC_F4/scripts/sha256_MC_F4.sh /absolute/ML.DSNeuralRNAS/R' >&2
  exit 2
fi
RDIR="$1"
files=(
  ML_MC_F4/README.es.md
  ML_MC_F4/cases/01_contextos_pareados.csv
  ML_MC_F4/consumer/CMakeLists.txt
  ML_MC_F4/consumer/mc_f4_runner.c
  ML_MC_F4/reference/run_in_RStudio_MC_F4.R
  ML_MC_F4/scripts/run_clion_MC_F4.sh
  include/vmar_ml/meta_execution.h
  src/meta_execution.c
  ../vMAR.MLP/src/mlp.c
  ../vMAR.MLP/src/dynamics.c
  ../vMAR.MLP.RL/C23/include/vmar_mlp_rl/rl.h
  ../vMAR.MLP.RL/C23/src/rl_public.c
  ../vMAR.MLP.RL/g11r_examples/R/rl.R
  "$RDIR/ml_control_dinamico.R"
  "$RDIR/ml_entrenamiento_adaptativo.R"
  build/mc_f4_states_c.csv
  build/mc_f4_receipts_c.csv
  build/mc_f4_metrics_c.csv
  build/mc_f4_evaluation_c.csv
  evidencia/ML_MC_F4/06-oraculo-r-c23.log
  evidencia/ML_MC_F4/07-sesion-r.txt
  evidencia/ML_MC_F4/08-paridad-r-c23.csv
  evidencia/ML_MC_F4/09-comparacion-dinamicas.png
)
for f in "${files[@]}"; do
  if [[ ! -f "$f" ]]; then
    echo "Missing mandatory evidence: $f" >&2
    exit 3
  fi
done
shasum -a 256 "${files[@]}" > evidencia/ML_MC_F4/15-sha256.txt
wc -l evidencia/ML_MC_F4/15-sha256.txt
