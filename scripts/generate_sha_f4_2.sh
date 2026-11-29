#!/usr/bin/env bash
# F4.2 independent evidence manifest. Run from the vMAR.ML project root.
# Usage: bash scripts/generate_sha_f4_2.sh /absolute/path/ml_evaluacion_politicas_control.R
set -euo pipefail

if [[ "$#" -ne 1 || ! -f "$1" ]]; then
  printf 'Usage: bash scripts/generate_sha_f4_2.sh /absolute/path/ml_evaluacion_politicas_control.R\n' >&2
  exit 2
fi

if [[ "$(basename "$1")" != 'ml_evaluacion_politicas_control.R' ]]; then
  printf 'Expected historical R module ml_evaluacion_politicas_control.R\n' >&2
  exit 2
fi

mkdir -p evidencia/F4_2
out_file='evidencia/F4_2/12-sha256.txt'
temp_file="$(mktemp 'evidencia/F4_2/.sha256.XXXXXX')"
trap 'rm -f "$temp_file"' EXIT

shasum -a 256 \
  build/libvmar_ml.dylib \
  python/pyproject.toml \
  python/README.md \
  python/src/vmar_ml/__init__.py \
  python/src/vmar_ml/_native.py \
  python/src/vmar_ml/_errors.py \
  python/src/vmar_ml/trace.py \
  python/src/vmar_ml/metrics.py \
  python/src/vmar_ml/regimes.py \
  python/src/vmar_ml/base.py \
  python/src/vmar_ml/evaluation.py \
  python/tests/test_native_binding.py \
  examples/python/01_trace_metrics.py \
  examples/python/02_offline_evaluation.py \
  build/evaluation_c.csv \
  reference/oracle_evaluation.R \
  reference/run_in_RStudio_F4_2.R \
  "$1" > "$temp_file"

actual_count="$(wc -l < "$temp_file" | tr -d '[:space:]')"
if [[ "$actual_count" -ne 18 ]]; then
  printf 'F4.2 requires exactly 18 SHA entries\n' >&2
  exit 3
fi
mv "$temp_file" "$out_file"
printf 'SHA-256 evidence: %s files; saved to %s\n' "$actual_count" "$out_file"
