# F4.2 — Python ctypes consumer, CLion/macOS and independent RStudio

**State:** F4.2 **functionally validated** on Linux/Python 3.12 and by the
researcher on macOS/Python 3.13.0: CTest 7/7, Make 6/6, `unittest` 7/7,
`pytest` 7/7, both examples and independent M05 R–C23 PASS. **Formal
evidence closure awaits only generation of the 18-line SHA manifest.**

F4.1 was closed by the researcher's evidence: seven native CTest suites,
six Make suites, M05 historical independent R oracle cases=7 exit=0,
native `.dylib` symbol listing, CMake stage installation and eight recorded
SHA-256 files. F4.2 must not overwrite any F3 or F4.1 evidence.

## 1. CLion Terminal — C23 and Python environment

Work from `/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML`.
The commands below intentionally omit shell comments because an interactive
zsh session can otherwise interpret `#` as a command (`command not found`).

```sh
mkdir -p evidencia/F4_2
set -o pipefail

cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug -DVMAR_ML_BUILD_SHARED=ON \
  2>&1 | tee evidencia/F4_2/01-cmake.log

cmake --build build-vmar-ml \
  2>&1 | tee evidencia/F4_2/02-compilacion.log

ctest --test-dir build-vmar-ml --output-on-failure \
  2>&1 | tee evidencia/F4_2/03-ctest.log

make check 2>&1 | tee evidencia/F4_2/04-make-check.log
make shared 2>&1 | tee evidencia/F4_2/05-shared.log

python3 -m venv .venv-f4-2
source .venv-f4-2/bin/activate
export VMAR_ML_LIBRARY_PATH="$PWD/build/libvmar_ml.dylib"

python --version
python -m pip install -e ./python \
  2>&1 | tee evidencia/F4_2/06-python-instalacion.log

python -m unittest discover -s python/tests -v \
  2>&1 | tee evidencia/F4_2/07-python-unittest.log

python -m pip install pytest
python -m pytest python/tests -q \
  2>&1 | tee evidencia/F4_2/08-python-pytest.log

python examples/python/01_trace_metrics.py \
  2>&1 | tee evidencia/F4_2/09-python-ejemplos.log
python examples/python/02_offline_evaluation.py \
  2>&1 | tee -a evidencia/F4_2/09-python-ejemplos.log

make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

Expected only upon actual execution: CTest 7/7, Make 6/6,
Python unittest 7/7, pytest 7/7. Example outputs:

```text
states=2 delta_loss=-0.20 theta_displacement=0.50
regime=descenso_dirigido frontier=sin_frontera
comparable=1 difference=0.20 relative=0.25 equivalence_tested=0
```

If the Mac's Python cannot build the editable package, preserve the error
log and report its `python --version`, `pip --version` and exact exception;
do not declare PASS or switch to an unrelated numerical implementation.

## 2. RStudio — historical, independent M05 oracle

Use the R console, not CLion, and select the historical module from its
independent location in `/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/`:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/evaluation_c.csv"))
source("reference/run_in_RStudio_F4_2.R", encoding = "UTF-8")
```

The expected output remains:

```text
R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=7, protocol=strict_paired_final_loss_v1
Codigo de salida: 0
```

This specifically confirms that adding Python did not mutate the original
C23 scientific results or historic R comparisons. The runner writes to
`evidencia/F4_2/10-oraculo-r-c23.log` and `11-sesion-r.txt`.

## 3. SHA and replay

**Simplest macOS method (recommended):** from the CLion Terminal, run
this helper. It creates the previously missing file before `wc` reads it:

```sh
bash scripts/generate_sha_f4_2.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R"

wc -l evidencia/F4_2/12-sha256.txt
```

The complete manual equivalent follows for audit transparency.

In CLion Terminal, record **all authoritative Python source and test
inputs**, plus C23 dynamic library, R reference and CSV:

```sh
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
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R" \
  > evidencia/F4_2/12-sha256.txt

wc -l evidencia/F4_2/12-sha256.txt
```

Expected **18** SHA entries. The count alone is not proof of the digests;
preserve the actual 64-character values and the environment logs.

F4.2 functional closure requires a clean virtual environment, successful
native loading, seven real-library tests, both examples, independent R
oracle unchanged, and the SHA record. Publication of binary wheels is a
**separate F4.4 gate** and cannot be inferred from these tests.
