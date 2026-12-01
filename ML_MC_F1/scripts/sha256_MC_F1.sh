#!/bin/sh
# Ejecutar DESPUES de CLion y del oraculo R, desde cualquier carpeta.
# Argumento 1: ruta a ML.DSNeuralRNAS/R original (en otra carpeta).
set -eu

if [ "$#" -ne 1 ]; then
  echo 'Uso: sh ML_MC_F1/scripts/sha256_MC_F1.sh "/ruta/ML.DSNeuralRNAS/R"' >&2
  exit 2
fi

source_r_dir=$1
repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$repo_root"

for filename in \
  ml_control_dinamico.R \
  ml_entrenamiento_adaptativo.R \
  ml_meta_control.R \
  ml_optimizacion_meta_control.R \
  ml_evaluacion_politicas_control.R \
  ml_unidad_variable.R \
  ml_utilidades_internas.R
do
  if [ ! -f "$source_r_dir/$filename" ]; then
    echo "Missing source: $source_r_dir/$filename" >&2
    exit 1
  fi
done

for filename in \
  evidencia/ML_MC_F1/01-cmake.log \
  evidencia/ML_MC_F1/02-compilacion.log \
  evidencia/ML_MC_F1/03-ctest.log \
  evidencia/ML_MC_F1/04-make-check.log \
  evidencia/ML_MC_F1/04c-bank-verify.log \
  evidencia/ML_MC_F1/05-oraculo-r-contratos.log \
  evidencia/ML_MC_F1/06-sesion-r.txt \
  evidencia/ML_MC_F1/07-resultados-oraculo-r.csv
do
  if [ ! -f "$filename" ]; then
    echo "Missing mandatory evidence: $filename" >&2
    exit 1
  fi
done

set -- \
  ML_MC_F1/README.md \
  ML_MC_F1/01_MATRIZ_EQUIVALENCIA_R_C23.md \
  ML_MC_F1/02_ESPECIFICACION_TECNICA_C23.md \
  ML_MC_F1/03_BANCO_Y_VALIDACION.md \
  ML_MC_F1/reference/build_f1_bank.py \
  ML_MC_F1/reference/run_in_RStudio_MC_F1.R \
  ML_MC_F1/reference/run_experiment_in_RStudio_MC_F1.R \
  ML_MC_F1/scripts/run_clion_MC_F1.sh \
  ML_MC_F1/scripts/sha256_MC_F1.sh \
  ML_MC_F1/cases/*.csv \
  "$source_r_dir"/ml_control_dinamico.R \
  "$source_r_dir"/ml_entrenamiento_adaptativo.R \
  "$source_r_dir"/ml_meta_control.R \
  "$source_r_dir"/ml_optimizacion_meta_control.R \
  "$source_r_dir"/ml_evaluacion_politicas_control.R \
  "$source_r_dir"/ml_unidad_variable.R \
  "$source_r_dir"/ml_utilidades_internas.R \
  evidencia/ML_MC_F1/01-cmake.log \
  evidencia/ML_MC_F1/02-compilacion.log \
  evidencia/ML_MC_F1/03-ctest.log \
  evidencia/ML_MC_F1/04-make-check.log \
  evidencia/ML_MC_F1/04c-bank-verify.log \
  evidencia/ML_MC_F1/05-oraculo-r-contratos.log \
  evidencia/ML_MC_F1/06-sesion-r.txt \
  evidencia/ML_MC_F1/07-resultados-oraculo-r.csv

for optional in \
  evidencia/ML_MC_F1/04b-shared.log \
  evidencia/ML_MC_F1/04d-scope.log \
  evidencia/ML_MC_F1/08-diagnostico-hiperparametros-r.csv \
  evidencia/ML_MC_F1/09-experimento-r-indicadores.csv \
  evidencia/ML_MC_F1/10-experimento-r-ranking.csv \
  evidencia/ML_MC_F1/11-experimento-r.log
do
  if [ -f "$optional" ]; then
    set -- "$@" "$optional"
  fi
done

shasum -a 256 "$@" > evidencia/ML_MC_F1/12-sha256.txt
wc -l evidencia/ML_MC_F1/12-sha256.txt
