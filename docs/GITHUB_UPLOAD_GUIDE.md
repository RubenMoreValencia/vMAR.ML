# Uploading the vMAR.ML MIT source repository to GitHub

**Maintainer:** Rubén Alexander More Valencia.
**License:** MIT (`LICENSE` and `python/LICENSE`).
**Status:** source publication candidate; Python platform wheels and the
future R `.Call` package are **not** included or certified.

## Contents of the source folder

```text
vMAR.ML/
  LICENSE              # MIT copyright and permission notice
  README.md            # canonical English introduction and quickstart
  README.es.md         # Spanish introduction and CLion/RStudio steps
  CITATION.cff          # research software citation draft
  CHANGELOG.md         # development milestones (unreleased)
  CONTRIBUTING.md      # scientific and test contracts
  SECURITY.md          # provisional private disclosure guidance
  CMakeLists.txt        # C23 static/shared build and install
  Makefile              # standalone strict C23 checks
  include/vmar_ml/      # public C23 API and FFI header
  src/                  # native M01–M05 kernel and FFI
  tests/                # C23 tests and reproducible CSV emitters
  python/               # Python ctypes package, documentation and tests
  examples/c/           # runnable C23 examples
  examples/python/      # runnable Python examples
  reference/            # independent R oracle runners (not historical R source)
  scripts/              # evidence helpers
  docs/                 # contracts, milestones and publication audit
```

The **historic `ML.DSNeuralRNAS/R/` project is not bundled**. The user
selects the original R file via `file.choose()` inside RStudio. Do not
relocate it into this repository or substitute the Python binding as the
historical independent oracle.

Local `build/`, `build-vmar-ml/`, `.venv*/`, Python caches and
`evidencia/` (which may contain absolute paths and local configurations)
are deliberately excluded from the source publication ZIP and `.gitignore`.
Keep your existing `evidencia/F3_*` and `evidencia/F4_*` folders on the Mac.

## Before you upload

1. Back up your existing `vMAR.ML` project; merge carefully if local files
   differ. The ZIP supplies a full **source tree**, not an automatic merge.
2. Review `LICENSE`, README files and scientific attribution. MIT applies
   to the authored source **in this repository**, not to external historical
   works, books or independently licensed datasets.
3. Verify `make check` and native/FFI builds. Confirm Python tests and
   the independent R oracle in your own environment.
4. Generate F4.2 SHA evidence in the **Terminal CLion**:

```sh
bash scripts/generate_sha_f4_2.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R"

wc -l evidencia/F4_2/12-sha256.txt
```

The expected count is **18**. The script creates the previously missing
manifest; running `wc` before it exists only produces `No such file`.
Do **not** commit the path-bearing local evidence file to a public repo.

## Upload from an existing local Git repository

Check the active branch, uncommitted user changes and configured remote:

```sh
git status
git branch --show-current
git remote -v
```

Verify that the destination is your intended repository before staging
anything. A typical reviewed source-only commit uses:

```sh
git add .gitignore LICENSE README.md README.es.md CITATION.cff CHANGELOG.md \
  CONTRIBUTING.md SECURITY.md CMakeLists.txt Makefile include src tests \
  python examples reference scripts docs

git status
git diff --cached --stat
git diff --cached --check
git commit -m "Prepare MIT-licensed vMAR.ML C23 and Python research sources"
```

Push only after checking your own GitHub remote and branch. If the local
folder is not yet a Git repository, set it up following GitHub's official
guidance; do **not** run `git init` or replace an existing remote
blindly. The project has not been uploaded or released by the assistant.

## After upload

- Confirm GitHub detects MIT license and renders both README languages.
- Review the repository's Actions/CI result; an unrun workflow is never PASS.
- Check the exact published commit SHA and release-source archive SHA.
- Add a verified public URL to `CITATION.cff` only once the repository
  actually exists. Do not invent an article DOI or publication date.
- The Python developer package is source-first and still requires a matching
  C23 shared library. Never upload its pure-Python wheel as if it carried
  portable native binaries; PyPI/CRAN remain separate release gates.

Source of GitHub upload procedure:
https://docs.github.com/en/migrations/importing-source-code/using-the-command-line-to-import-source-code/adding-locally-hosted-code-to-github
