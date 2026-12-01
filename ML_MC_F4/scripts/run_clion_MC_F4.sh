#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
test -f ../vMAR/CMakeLists.txt || {
  echo 'Missing sibling ../vMAR' >&2; exit 2;
}
test -f ../vMAR.MLP/CMakeLists.txt || {
  echo 'Missing sibling ../vMAR.MLP' >&2; exit 2;
}
test -f ../vMAR.MLP.RL/C23/CMakeLists.txt || {
  echo 'Missing sibling ../vMAR.MLP.RL/C23' >&2; exit 2;
}
mkdir -p evidencia/ML_MC_F4
cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/ML_MC_F4/01-cmake-ml.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/ML_MC_F4/02-compilacion-ml.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F4/03-ctest-ml.log
make check 2>&1 | tee evidencia/ML_MC_F4/04-make-check.log
make shared 2>&1 | tee evidencia/ML_MC_F4/05-shared.log
cmake -S ML_MC_F4/consumer -B build-mc-f4 -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/ML_MC_F4/10-cmake-consumidor.log
cmake --build build-mc-f4 \
  2>&1 | tee evidencia/ML_MC_F4/11-compilacion-consumidor.log
ctest --test-dir build-mc-f4 --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F4/12-ctest-consumidor.log
"$ROOT/build-mc-f4/mc_f4_runner" \
  "$ROOT/ML_MC_F4/cases/01_contextos_pareados.csv" "$ROOT/build" \
  2>&1 | tee evidencia/ML_MC_F4/13-motores-c23.log
wc -l build/mc_f4_states_c.csv build/mc_f4_receipts_c.csv \
  build/mc_f4_metrics_c.csv build/mc_f4_evaluation_c.csv \
  2>&1 | tee evidencia/ML_MC_F4/14-conteos.log
echo 'ML-MC-F4 C23 crossed-context gate complete; RStudio oracle still pending.'
