# Image interoperability — vMAR.ML 0.1.0

Image 0.4.12 consumes `vmar_ml_norm2` (`include/vmar_ml/metrics.h`) for norms and displacements of confirmed visual revisions. Image owns visual representation, calibration, decision, evidence and policy exploration. ML does not depend on Image or Prototypes. No invented optimizer proposals, gradients, losses or step sizes for incremental events.

Development evidence: O.5-F12 processed 18 states, 12 transitions and 282 native norms. Maximum cross-platform norm difference 1.07e-14; independent R oracle maximum 7.99e-15. This does not imply use of all ML regimes, M05 or meta-control APIs. F56 validated policy persistence and trajectory comparison in Image.

The GitHub main tree inspected on 2026-12-02 has matching native sources, headers, Python, tests and scientific-bank trees. No mathematical update or native version bump is needed. This folder refreshes documentation, citation and ignore rules, and fixes the Python loader for versioned Linux CMake shared libraries (Python 0.1.0.dev2). Native source and ABI remain unchanged. Existing Python FFI remains M01–M05 only.

```sh
CC=clang cmake -S . -B build-release -DVMAR_ML_BUILD_SHARED=ON
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
cmake --install build-release --prefix "$PWD/stage"
```

See [vMAR.Image](https://github.com/RubenMoreValencia/vMAR.Image), `examples/public/recognize_and_observe.c` and `examples/public/demo_synthetic.py`, for the integrated consumers. Historical R and meta-control studies remain independent.
