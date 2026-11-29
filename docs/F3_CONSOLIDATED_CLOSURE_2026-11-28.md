# F3 Consolidated Closure — vMAR.ML M01–M05

**Research program:** DSNeuralRNAS — Filosofía de Dinámica de Sistemas
**Researcher:** Rubén Alexander More Valencia
**Date of evidence report:** 2026-11-28 (Peru)
**Decision:** F3 is functionally closed **within its observational and
evaluative C23 scope**, based on successful preparation-workspace tests and
the researcher's CLion/RStudio logs reproduced in the conversation.

This document consolidates the contract and evidence ledger. It is not a
signed third-party audit and it does not imply that the local Mac's raw logs,
SHA digests or binary artifacts were independently retrieved and reverified.

## 1. Approved scope and scientific result

The approved F2 design calls for a standalone, non-interventive C23
library. The implementation now contains all five planned modules. The
meta-control, policy generation, training, causal policy effect, RL agents,
and replacement of historical R implementations remain outside F3.

| Module | Public entry points / artifact | Observable result |
| --- | --- | --- |
| M01: frozen trace | `trace.h`, `trace.c` | Sequential confirmed states, proposal summaries, provenance, sealing, cloned ownership |
| M02: metrics | `metrics.h`, `metrics.c` | Availability-aware loss, gradient, displacement and descriptive energy indicators |
| M03: regimes/frontiers | `regimes.h`, `frontier.h` | Versioned historical R classification, frontier evidence without executing advice |
| M04: learned base | `base.h`, `base.c` | Deep-owned heterogeneous registry linked to observed BO sources, clocks and units |
| M05: offline evaluation | `evaluation.h`, `evaluation.c` | Metadata-first paired comparability, available descriptive final-loss differences, no causal score |

The source is a scientific **C API**. This F3 archive contains a **static
library target only**, not a supported Python package, R `.Call` package,
installed shared library or externally certified stable binary ABI.

## 2. Researcher execution ledger (Mac)

| Milestone | AppleClang/CMake/CTest | Strict Make | Independent R–C23 | Evidence reported |
| --- | --- | --- | --- | --- |
| F3.1 M01–M02 | 2/2 PASS | 2/2 PASS | 3 rows, 5 variables PASS | R exit 0, `F3_1` logs |
| F3.2 M03 | 3/3 PASS | 3/3 PASS | 14 rows, historical regime PASS | R exit 0, `F3_2` logs and SHA command |
| F3.3 M04 | 4/4 PASS | 4/4 PASS | 2 variables, dimensions 1+2, structural PASS | R exit 0, `F3_3` logs and SHA command |
| F3.4 M05 | 5/5 PASS | 5/5 PASS | 7 cases, strict paired protocol PASS | R exit 0; four lines in `F3_4/07-sha256.txt` |

For F3.4, the recorded CTest wall-clock total was 1.87 s, with five named
tests passing: `test_trace`, `test_metrics`, `test_regimes`, `test_base` and
`test_evaluation`. `make check` produced the same five PASS messages, using
`-std=c2x -O2 -Wall -Wextra -Wpedantic -Werror`. RStudio printed:

```text
R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=7, protocol=strict_paired_final_loss_v1
Codigo de salida: 0
```

The researcher ran `shasum -a 256` on the final C23 CSV, M05 R oracle,
interactive R runner and historical R evaluation module and obtained
`4 evidencia/F3_4/07-sha256.txt` from `wc -l`. This confirms creation of
four digest entries **but does not validate their values**, nor establish
that the files were bit-identical to an earlier run. The actual SHA values
and original logs remain under the researcher's local `evidencia/` tree.

## 3. Independent R oracle policy

The C23 library is compared against independent R implementations or
independent R constructions using frozen input fixtures. The historical
source modules can reside outside the C project directory. Provenance used
throughout the technical specification is the historical R revision
`556c75ab7539e98ef887c47e88b3f10e5238e9dd`.

- F3.1: independent elementary metric calculations from historical R.
- F3.2: historical R regime labels and dynamic frontier precedence.
- F3.3: historical R learned-base **structural** registry correspondence;
  no equality of parameter training trajectories is implied.
- F3.4: R **independently reproduces the approved strict paired evaluation
  protocol** and checks the historical evaluation module's loss-orientation
  utility. The historical module's plan-generating and policy-ranking
  functions are deliberately not treated as an observational M05 oracle.

Availability bits are authoritative: a missing value is not zero. F3.4's
`comparability` and `equivalence` fields distinguish comparing compatible
run metadata from establishing inferential equivalence. The latter remains
NOT_TESTED. Comparing final losses is strictly descriptive.

## 4. Scope exclusions and residual risk

1. **No ABI stability certification:** `version.h` declares development
   0.1.0; public `size_t` and C enum layouts, exact `struct_size`, borrowed
   string/pointer views, and shared-library loading have not been validated
   across Python, R or target platforms.
2. **No full memory-leak certification:** earlier preparation-workspace
   ASan/UBSan checks passed with LeakSanitizer disabled owing to runtime
   restrictions; valgrind/LSan or equivalent leak evidence is still a
   separate release gate.
3. **No complete integration adapter:** published vMAR and vMAR.MLP C data
   paths and the historical R modules were analyzed, but first-party
   production input adapters, Python and R packages are not yet delivered.
4. **No intervention or untested causal effect:** M03 labels are not
   commands; M05 comparison is not an intervention, a statistical
   equivalence test, or proof of improvement caused by changing policy.
5. **External evidence custody:** the logs and historical R files remain
   on the researcher's Mac. No automatic GitHub push, independent file
   signature or release artifact attestation was performed here.

## 5. F3 acceptance and transition

**Acceptance:** Functionally accepted for the explicitly scoped M01–M05
observational/evaluative implementation, with cross-language source-oracle
evidence reported by the researcher and local strict compilation verified.

**Not accepted by inference:** publication readiness, stable ABI, R/Python
binding conformance, production integration, algorithmic training parity,
statistical equivalence and meta-control safety.

F4 begins only after preserving the F3 source archive, the `evidencia/F3_1`
through `evidencia/F3_4` records, and this closure ledger as the immutable
reference baseline. Additive changes must preserve and rerun all five C23
suites and the relevant historical R oracles. F4 contracts are specified in
`docs/F4_TECHNICAL_SPEC_2026-11-28.md` and are **proposed for approval**,
not implemented under this closure.
