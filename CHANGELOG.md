# Changelog — vMAR.ML (research development)

No version tag, GitHub release, PyPI or CRAN package has been published
through this development snapshot. Entries below describe development
milestones, not advertised stable releases.

## Unreleased — MIT source publication preparation (29 November 2026)

- Added the **MIT License** as explicitly authorized by Rubén Alexander
  More Valencia, including Python package licensing metadata.
- Prepared English and Spanish repository guidance, citation draft,
  contribution/security policies and a GitHub owner-upload checklist.
- Added an initial Linux/macOS GitHub Actions workflow (not run remotely).
- Added a one-command F4.2 SHA-256 manifest generator for the historical
  R-source and native/Python evidence, without importing R scripts.
- Recorded researcher-confirmed macOS Python 3.13 `unittest` 7/7,
  `pytest` 7/7, two example runs and independent R–C23 M05 PASS.
- Public GitHub upload remains under the researcher's own control.

## Unreleased — F4.2 source preparation (29 November 2026)

- Added Python 3.10+ `ctypes` bindings for M01–M05 using the exact F4.1
  shared native library, with ABI/record-size checks and serialized calls.
- Added owned `Trace` and `LearnedBase` context managers, immutable value
  reports, missingness masks and explicit C status exceptions.
- Added seven live-library integration tests and two Python quickstarts.
- Added separate CLion/Python/RStudio evidence protocol and publication audit.
- Local Linux/Python 3.12 tests pass; macOS Python and independent R
  F4.2 regressions were subsequently reported PASS by the researcher.

## Unreleased — F4.1 C FFI (28–29 November 2026)

- Added an experimental C FFI ABI 1.0 over the C23 M01–M05 kernel, opaque
  generation-tagged handles and copied output buffers.
- Added shared `.dylib`/`.so` targets, header/library CMake install and
  native shared-link test.
- Researcher reported CTest 7/7, Make 6/6, FFI smoke, R M05 oracle exit 0,
  installed export files and SHA manifest count 8 on macOS.

## Unreleased — F3 observational kernel

- Implemented M01 confirmed traces, M02 metrics, M03 historical regimes
  and frontiers, M04 heterogeneous learned-base registry and M05 strict
  paired retrospective description.
- Researcher reported independent R–C23 parity for the frozen F3 fixtures.
- Interventive meta-control intentionally remains outside the kernel.
