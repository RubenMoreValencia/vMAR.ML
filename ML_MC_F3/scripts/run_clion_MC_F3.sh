#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
test -f ../vMAR.MLP/CMakeLists.txt || {
  echo "Missing sibling engine ../vMAR.MLP; no fake intervention" >&2
  exit 2
}
test -f ../vMAR/CMakeLists.txt || {
  echo "Missing original numerical core ../vMAR" >&2
  exit 2
}
mkdir -p evidencia/ML_MC_F3
cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/ML_MC_F3/01-cmake-ml.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/ML_MC_F3/02-compilacion-ml.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F3/03-ctest-ml.log
make check 2>&1 | tee evidencia/ML_MC_F3/04-make-check.log
make shared 2>&1 | tee evidencia/ML_MC_F3/05-shared.log
cmake -S ML_MC_F3/consumer -B build-mc-f3 -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/ML_MC_F3/10-cmake-consumidor.log
cmake --build build-mc-f3 \
  2>&1 | tee evidencia/ML_MC_F3/11-compilacion-consumidor.log
ctest --test-dir build-mc-f3 --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F3/12-ctest-consumidor.log
"$ROOT/build-mc-f3/mc_f3_runner" \
  "$ROOT/ML_MC_F3/cases/01_paired_initial_conditions.csv" "$ROOT/build" \
  2>&1 | tee evidencia/ML_MC_F3/13-motor-c23.log
wc -l build/mc_f3_states_c.csv build/mc_f3_receipts_c.csv \
   build/mc_f3_evaluation_c.csv \
  2>&1 | tee evidencia/ML_MC_F3/14-conteos.log
echo "ML-MC-F3 C23 motor application: stages PASS when all commands succeed"
echo "R-C23 independent applied-motor parity PENDING RStudio"
