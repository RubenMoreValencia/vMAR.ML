# F3.1 evidence and remaining validation

## Scope

This checkpoint implements M01/M02 only. The approved F2 design contains
M03–M05 and a later R/MLP/Python adapter path. This is not an F3 completion.

## Evidence hierarchy

| Gate | Evidence | Current status |
| --- | --- | --- |
| E01 C23 strict build | GCC `-std=c2x -O2 -Wall -Wextra -Wpedantic -Werror` | PASS, 2026-11-28 |
| E02 M01 invariants | `tests/test_trace.c` | PASS; 3 test functions |
| E03 M02 known-value tests | `tests/test_metrics.c` | PASS; 3 test functions |
| E04 C23 reference emission | `tests/emit_metrics.c` | PASS; 3 CSV rows, not R parity |
| E05 Independent R parity | `reference/oracle_components.R` with original historical R module | Not executed without Rscript |
| E06 AppleClang/CMake/CTest | CMake configuration, link and tests | Not executed in this environment |
| E07 Fuzz/property/cross-compiler tests | Randomized and adversarial cases | Planned; GCC `-fanalyzer` PASS without warnings |
| E08 Consumer ABI | R `.Call`/FFI and Python binding | Not implemented |
| E09 MLP adapter alignment | Before/after channels checked against C23 MLP | Not implemented |

Two test executables contain 98 explicit `CHECK` assertions in total. Both
passed under the regular strict C23 build. A separate GCC
`-fsanitize=address,undefined` build also passed each executable with
`ASAN_OPTIONS=detect_leaks=0`. LeakSanitizer could not run inside this
container (the runtime reports that it is unsupported under ptrace), so
**memory leak detection is still pending** and the sanitizer result must not
be described as a full ASan/LSan gate. The standalone GCC `-fanalyzer`
syntax/diagnostics check passed without warnings.

## Known design limitations

1. The source `gradient_norm_before` from MLP must not be treated as a
   post-step gradient. The adapter will report metric time basis or compute a
   new post-step gradient. This may affect F2's public channel-provenance
   contract before the adapter is finalized.
2. The `struct_size` ABI gate presently requires exact size. Forward-compatible
   ABI evolution remains a separate F2 D01 decision if the public structures
   change before release.
3. `STRIDED` theta capture intentionally makes adjacent-state displacement
   unavailable unless both states are preserved.
4. The distinction between a low-level per-attempt log and the aggregate
   `vmar_mlp_observation` is explicit. This checkpoint stores aggregate
   proposal reports rather than candidate-loss histories.
5. M02 does not diagnose convergence, stability, causal policy advantage or
   safe interventions. None of those conclusions follow from descriptive
   proxies alone.

## Reproduction commands

```sh
make check
make build/emit_metrics
./build/emit_metrics
make oracle R_ORACLE_FILE=/absolute/path/ML.DSNeuralRNAS/R/ml_componentes_dinamicos.R
```

The full source commits audited at F1 are vMAR
`cc7e566743c1dbc57de5fec4654ed7ba1572f5c1`, vMAR.MLP
`2636e71df9573c61cf59a1dbd0abc5b014b04c3d`, and historical R
`556c75ab7539e98ef887c47e88b3f10e5238e9dd`.
