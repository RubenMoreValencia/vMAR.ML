#!/usr/bin/env bash
# Run from anywhere; evidence is rooted in vMAR.ML.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
mkdir -p evidencia/ML_MC_F2

cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/ML_MC_F2/01-cmake.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/ML_MC_F2/02-compilacion.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F2/03-ctest.log
make check 2>&1 | tee evidencia/ML_MC_F2/04-make-check.log
make shared 2>&1 | tee evidencia/ML_MC_F2/05-shared.log
make emit-mc-f2 2>&1 | tee evidencia/ML_MC_F2/10-emision-c23.log
make build/example_meta_control \
  2>&1 | tee evidencia/ML_MC_F2/11-compilacion-ejemplo.log
./build/example_meta_control \
  2>&1 | tee evidencia/ML_MC_F2/12-ejemplo-c23.log

wc -l \
  build/mc_f2_decisions_c.csv \
  build/mc_f2_frontiers_c.csv \
  build/mc_f2_sequences_c.csv \
  build/mc_f2_rank_c.csv \
  build/mc_f2_grid_c.csv \
  2>&1 | tee evidencia/ML_MC_F2/13-conteos.log
printf '%s\n' "ML-MC-F2 CLion C23 stages PASS if all commands above succeeded"
printf '%s\n' "R-C23 independent parity PENDING: run the RStudio script next"
