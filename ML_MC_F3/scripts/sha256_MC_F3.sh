#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
if [[ "$#" -ne 1 ]]; then
  echo "Usage: bash ML_MC_F3/scripts/sha256_MC_F3.sh /absolute/ML.DSNeuralRNAS/R" >&2
  exit 2
fi
RDIR="$1"
if [[ ! -f "$RDIR/ml_control_dinamico.R" ]]; then
  echo "Missing historical R module: $RDIR/ml_control_dinamico.R" >&2
  exit 2
fi
files=(
  include/vmar_ml/meta_execution.h
  src/meta_execution.c
  tests/test_meta_execution.c
  ML_MC_F3/cases/01_paired_initial_conditions.csv
  ML_MC_F3/consumer/CMakeLists.txt
  ML_MC_F3/consumer/mc_f3_runner.c
  ML_MC_F3/reference/run_in_RStudio_MC_F3.R
  build/mc_f3_states_c.csv
  build/mc_f3_receipts_c.csv
  build/mc_f3_evaluation_c.csv
  evidencia/ML_MC_F3/06-oraculo-r-c23.log
  evidencia/ML_MC_F3/07-sesion-r.txt
  evidencia/ML_MC_F3/08-paridad-r-c23.csv
  evidencia/ML_MC_F3/09-dinamica-real-meta-control.png
  "$RDIR/ml_control_dinamico.R"
  "$RDIR/ml_entrenamiento_adaptativo.R"
  "$RDIR/ml_meta_control.R"
  "$RDIR/ml_optimizacion_meta_control.R"
  "$RDIR/ml_evaluacion_politicas_control.R"
)
for f in "${files[@]}"; do
  if [[ ! -f "$f" ]]; then
    echo "Missing mandatory evidence: $f" >&2
    exit 3
  fi
done
shasum -a 256 "${files[@]}" > evidencia/ML_MC_F3/15-sha256.txt
wc -l evidencia/ML_MC_F3/15-sha256.txt
