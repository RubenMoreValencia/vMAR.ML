# Publication readiness — vMAR.ML scientific API

**Current state:** public MIT **source repository** with an audited
ML-MC-F1–F5 extension. This remains a checklist for **stable binary/package
distribution**, not a statement that source code cannot be published.

**Meta-control F5 addendum:** see
[the scientific synthesis](ML_META_CONTROL_SINTESIS_F1_F5.es.md) and
[audited closure](ML_MC_F5_CIERRE_AUDITADO.md). The researcher reported
AppleClang 17/17 integrated tests, 11/11 kernel tests, independent R–C23
PASS and 31/31 SHA-256 verification. The historical R source remains
separate. C23 `meta_control.h`/`meta_execution.h` are source-level APIs;
there is not yet a matching Python intervention wrapper or a stable
platform ABI. Do not treat the F5 bank as proof of universal policy ranking.
The detailed 29 November 2026 gate report is
`F4_PUBLICATION_AUDIT_2026-11-29.md`.
F3 is accepted functionally as a native C23 observational/evaluative
kernel. F4.1 adds an **experimental shared native target and FFI façade**,
and the researcher reported successful Mac CTest, independent RStudio,
symbol export and staged CMake installation. F4.2 Python source passed
seven Linux tests and the researcher's Mac Python 3.13.0 tests (`unittest`
7/7 and `pytest` 7/7), both examples and an independent R M05 PASS.
The 18-file F4.2 SHA manifest, native platform wheels and F4.3 R consumer
remain pending. **MIT is now the explicitly authorized source license.**

## 1. Release identity and governance

- [x] Confirm public source repository name `RubenMoreValencia/vMAR.ML`
      and Python development distribution name `vmar-ml`.
- [ ] Approve any **stable release**/R package naming and distribution policy.
- [x] Authorize software license: **MIT**, requested explicitly by Rubén;
      `LICENSE` and `python/LICENSE` carry the full notice. This does not
      license historical external R scripts or separately published books.
- [ ] Define release version/ABI policy, changelog, tag and distribution
      freeze; do not publish development 0.1.0 as a promised stable ABI.
- [ ] Approve the `CITATION.cff` draft and a citation statement identifying
      Rubén Alexander More Valencia, the scientific publication(s), and the
      distinction between the theory and executable research components.
- [ ] Record third-party dependency licenses, contribution policy,
      security/contact details, code of conduct if applicable, and any
      intellectual-property permissions required for historical fixtures.

## 2. Technical package audit

- [ ] Test C23 static and shared installs independently from a clean checkout
      using release/debug builds; archive compiler/CMake versions.
- [ ] Verify exported C/FFI symbols, runtime ABI handshake, error domains,
      integer conversions, memory ownership and copied data lifetimes.
- [ ] Validate platform/CPU matrix rather than assuming cross-platform
      compatibility (macOS architectures, Linux, then Windows if resourced).
- [ ] Build versioned source package, platform-matched Python wheels and an
      R package; test installation in clean environments.
- [ ] Run `ctest`, `make check`, native ASan/UBSan and leak tests where
      supported; `pytest`, `testthat` and `R CMD check` with no silent skip.
- [ ] Keep F3.1–F3.4 R historical oracles independent from consumer wrappers;
      rerun after every kernel/ABI release candidate.
- [ ] Preserve exact source revision, inputs, expected outputs, seed,
      compiler/interpreter versions, status and SHA-256 for each test gate.
- [ ] Require no evidence-generating test to download or execute untrusted
      material implicitly; document intentional test data provenance.

## 3. First-contact documentation

- [ ] English `README.md`: purpose, install, minimal runnable C, Python and
      R examples, output semantics, compatibility and supported versions.
- [x] Spanish `README.es.md`: researcher-facing CLion/Terminal and RStudio
      instructions, with historical R project paths handled separately.
- [ ] API reference for all M01–M05 public operations: signatures, examples,
      `struct_size`/ABI version, status codes, masks, nonfinite input rules,
      memory ownership, optional channels and no-intervention boundary.
- [ ] Python README: `pip` install, runtime shared-library selection,
      Python 3.10+ support claims tested, exceptions, type annotations,
      context manager use, Colab limitation and executable quickstarts.
- [ ] R README: package install, registered `.Call`, roxygen2 docs,
      `NAMESPACE`, `man/`, `testthat`, `R CMD check`, data.frame/NA policy.
- [ ] Full examples for frozen M01/M02 metrics, M03 regime/frontier,
      heterogeneous M04 and paired M05, each with expected output and
      independent reference checks. Two runnable C examples are now at
      `examples/c/01_evaluate_frozen.c` and `examples/c/02_ffi_smoke.c`.
- [ ] FAQ/troubleshooting for wrong ABI, library not found, CPU mismatch,
      missing vs zero, double close, malformed metadata and non-comparability.
- [ ] Explain limits plainly: not a self-contained neural training engine,
      not a causal policy evaluator, and not a drop-in replacement for the
      historical R optimization suite. It **does** now provide an optional
      C23 meta-control policy and an actual motor intervention adapter.

## 4. Publication and post-release

- [ ] Only after explicit approval, prepare a GitHub release and attach
      build artifacts with SHA-256 and a reproducible source tag.
- [ ] Publish to PyPI and/or CRAN only after repository, version, packaging,
      licensing and site-specific policy validation is complete.
- [ ] Verify downloaded artifacts on a clean Mac and independent Linux
      system; retain installation/run logs and evidence bundle.
- [ ] State maintenance commitments, compatibility tiers and how to report
      scientific reproducibility problems.

**Release blocking decisions for native package distribution:** supported
platform matrix, runtime ABI stabilization,
native-binary wheel/R package packaging and security/contact review.
Source code can be owner-reviewed for GitHub under MIT now; do not claim
that GitHub source upload equals PyPI or CRAN approval.
