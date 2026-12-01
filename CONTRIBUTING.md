# Contributing to vMAR.ML

Thank you for supporting reproducible scientific software in the DSNeuralRNAS
ecosystem. The repository is licensed under MIT; contributions must not
silently introduce incompatible licenses or unverified third-party data.

## Scientific boundaries

- The unique implementation of M01–M05 lives in C23. Python consumers
  call the native FFI and do **not** independently recalculate formulas.
- Keep confirmed states, rejected proposals, masks, provenance and
  learning/observed clocks separate and explicit.
- M03 classifies regimes/frontiers only. M05 is strictly descriptive,
  paired and retrospective; neither makes policy decisions or asserts
  causal/statistical equivalence.
- The historical R modules live in an independent repository. Do not copy
  them into this source tree or modify historical oracle expectations to
  conceal a C23 regression.
- The optional meta-control layer lives in `meta_control.h` and
  `meta_execution.h`; its genuine interventions are exercised by the
  separately linked consumers in `ML_MC_F3/`, `ML_MC_F4/` and `ML_MC_F5/`.
  Never present a proposed η as an applied engine update without a receipt.
- When objectives change between updates, distinguish `external_loss_jump`
  from `update_loss_delta` and record the fixed-objective `nominal_probe`.
  Retrospective M03 labels must not be silently fed to the intervention
  policy as if they were available online.

## Before proposing a change

1. Explain the contract affected (M01–M05, meta-control, ABI, ownership
   or documentation).
2. Add C23 tests and relevant Python integration cases for the changed API.
3. Run `make check`, CMake/CTest and native shared-library loading.
4. Run Python 3.10+ integration tests with a matching native library.
5. Re-run the independent historical R–C23 oracle from the relevant
   `reference/run_in_RStudio_F*.R` script using the original R module in
   its separate directory.
6. Record source revision, tool versions, output, exit codes and SHA-256
   without committing local build products or private personal paths.
7. For meta-control changes, additionally execute the appropriate frozen
   `ML_MC_F*` CLion consumer and independent RStudio oracle; never tune
   historical seeds, rates, thresholds or contexts after observing results.

## Development builds

```sh
cmake -S . -B build-vmar-ml -DCMAKE_BUILD_TYPE=Debug -DVMAR_ML_BUILD_SHARED=ON
cmake --build build-vmar-ml
ctest --test-dir build-vmar-ml --output-on-failure
make check
make shared
```

For the Python workflow, see `python/README.md`. Its FFI token registry is
single-threaded; bindings must serialize calls and never return borrowed
native data after a handle is closed.

## Review and release policy

Send small, focused changes with documentation updates and before/after
tests. Project ownership, semantic compatibility and public release tags
are decided by the maintainer; a green development test is not permission
to claim new platform support or publish a stable ABI.
