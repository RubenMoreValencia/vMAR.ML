#!/usr/bin/env bash
# Run ONLY after RStudio has generated the independent R-C23 evidence.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
SRC="${1:-}"
if [[ -z "$SRC" || ! -f "$SRC/ml_control_dinamico.R" ]]; then
  echo "Usage: bash ML_MC_F2/scripts/sha256_MC_F2.sh /absolute/path/ML.DSNeuralRNAS/R" >&2
  exit 2
fi
files=(
  include/vmar_ml/meta_control.h src/meta_control.c
  tests/test_meta_control.c tests/emit_meta_control.c
  examples/c/03_meta_control.c
  build/mc_f2_decisions_c.csv build/mc_f2_frontiers_c.csv
  build/mc_f2_sequences_c.csv build/mc_f2_rank_c.csv
  build/mc_f2_grid_c.csv
  ML_MC_F2/reference/run_in_RStudio_MC_F2.R
  evidencia/ML_MC_F2/06-oraculo-r-c23.log
  evidencia/ML_MC_F2/07-sesion-r.txt
  evidencia/ML_MC_F2/08-paridad-r-c23.csv
  evidencia/ML_MC_F2/09-secuencias-eta-propuesta.png
  "$SRC/ml_control_dinamico.R"
  "$SRC/ml_entrenamiento_adaptativo.R"
  "$SRC/ml_meta_control.R"
  "$SRC/ml_optimizacion_meta_control.R"
  "$SRC/ml_evaluacion_politicas_control.R"
)
for file in "${files[@]}"; do
  if [[ ! -f "$file" ]]; then
    echo "Missing mandatory ML-MC-F2 evidence: $file" >&2
    exit 3
  fi
done
shasum -a 256 "${files[@]}" > evidencia/ML_MC_F2/14-sha256.txt
wc -l evidencia/ML_MC_F2/14-sha256.txt
