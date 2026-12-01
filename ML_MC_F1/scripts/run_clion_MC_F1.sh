#!/usr/bin/env bash
# F1: regression del C23 observado y banco matematico; NO meta-control C23.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$repo_root"
mkdir -p evidencia/ML_MC_F1

cmake -S . -B build-vmar-ml \
  -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/ML_MC_F1/01-cmake.log

cmake --build build-vmar-ml \
  2>&1 | tee evidencia/ML_MC_F1/02-compilacion.log

ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/ML_MC_F1/03-ctest.log

make check \
  2>&1 | tee evidencia/ML_MC_F1/04-make-check.log

make shared \
  2>&1 | tee evidencia/ML_MC_F1/04b-shared.log

python3 ML_MC_F1/reference/build_f1_bank.py --check \
  2>&1 | tee evidencia/ML_MC_F1/04c-bank-verify.log

printf '%s\n' \
  'ML-MC-F1: existing C23 M01-M05 regression PASS if tests above passed' \
  'ML-MC-F1: frozen mathematical bank PASS' \
  'C23 meta-control implementation=NOT_PRESENT' \
  'C23 meta-control R-C23 parity=NOT_TESTED (future F2)' \
  | tee evidencia/ML_MC_F1/04d-scope.log
