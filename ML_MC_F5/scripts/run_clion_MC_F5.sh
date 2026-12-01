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
mkdir -p evidencia/ML_MC_F5
cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/ML_MC_F5/01-cmake-ml.log
cmake --build build-vmar-ml \
  2>&1 | tee evidencia/ML_MC_F5/02-compilacion-ml.log
ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F5/03-ctest-ml.log
make check 2>&1 | tee evidencia/ML_MC_F5/04-make-check.log
make shared 2>&1 | tee evidencia/ML_MC_F5/05-shared.log
cmake -S ML_MC_F5/consumer -B build-mc-f5 -DCMAKE_BUILD_TYPE=Debug \
  2>&1 | tee evidencia/ML_MC_F5/10-cmake-consumidor.log
cmake --build build-mc-f5 \
  2>&1 | tee evidencia/ML_MC_F5/11-compilacion-consumidor.log
ctest --test-dir build-mc-f5 --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F5/12-ctest-consumidor.log
"$ROOT/build-mc-f5/mc_f5_runner" \
  "$ROOT/ML_MC_F5/cases/02_semillas_pareadas.csv" \
  "$ROOT/ML_MC_F5/cases/01_protocolos_dinamicos.csv" "$ROOT/build" \
  2>&1 | tee evidencia/ML_MC_F5/13-motores-c23.log
wc -l build/mc_f5_states_c.csv build/mc_f5_receipts_c.csv \
  build/mc_f5_metrics_c.csv build/mc_f5_evaluation_c.csv \
  2>&1 | tee evidencia/ML_MC_F5/14-conteos.log
echo 'ML-MC-F5 C23 dynamic-context gate complete; RStudio oracle still pending.'
