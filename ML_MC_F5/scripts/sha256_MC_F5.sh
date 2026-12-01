#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
if [[ "$#" -ne 1 ]]; then
  echo 'Usage: bash ML_MC_F5/scripts/sha256_MC_F5.sh /absolute/ML.DSNeuralRNAS/R' >&2
  exit 2
fi
RDIR="$1"
files=(
  ML_MC_F5/README.es.md
  ML_MC_F5/README.md
  ML_MC_F5/cases/01_protocolos_dinamicos.csv
  ML_MC_F5/cases/02_semillas_pareadas.csv
  ML_MC_F5/consumer/CMakeLists.txt
  ML_MC_F5/consumer/mc_f5_runner.c
  ML_MC_F5/reference/run_in_RStudio_MC_F5.R
  ML_MC_F5/scripts/run_clion_MC_F5.sh
  ML_MC_F5/scripts/sha256_MC_F5.sh
  include/vmar_ml/meta_control.h
  include/vmar_ml/meta_execution.h
  src/meta_control.c
  src/meta_execution.c
  src/metrics.c
  ../vMAR.MLP/src/mlp.c
  ../vMAR.MLP/src/dynamics.c
  ../vMAR.MLP.RL/C23/include/vmar_mlp_rl/rl.h
  ../vMAR.MLP.RL/C23/src/rl_public.c
  ../vMAR.MLP.RL/g11r_examples/R/rl.R
  "$RDIR/ml_control_dinamico.R"
  "$RDIR/ml_entrenamiento_adaptativo.R"
  build/mc_f5_states_c.csv
  build/mc_f5_receipts_c.csv
  build/mc_f5_metrics_c.csv
  build/mc_f5_evaluation_c.csv
  evidencia/ML_MC_F5/06-oraculo-r-c23.log
  evidencia/ML_MC_F5/07-sesion-r.txt
  evidencia/ML_MC_F5/08-paridad-r-c23.csv
  evidencia/ML_MC_F5/09-dinamica-motores-contextos.png
  evidencia/ML_MC_F5/10-sintesis-contextos.csv
  evidencia/ML_MC_F5/11-mapa-regimenes-m03.png
)
for f in "${files[@]}"; do
  if [[ ! -f "$f" ]]; then
    echo "Missing mandatory evidence: $f" >&2
    exit 3
  fi
done
shasum -a 256 "${files[@]}" > evidencia/ML_MC_F5/15-sha256.txt
wc -l evidencia/ML_MC_F5/15-sha256.txt
