# vMAR.ML — Scientific and technical synthesis of meta-control (ML-MC-F1–F5)

**Research framework:** Rubén Alexander More Valencia · DSNeuralRNAS / vMAR · 2026.

**Status:** F1–F5 audit gates completed according to the researcher's C23, independent RStudio and SHA-256 evidence. The M01–M05 observational/evaluative kernel remains independent of its new C23 meta-control decision/application extension.

## Research question

> Under what mathematical and dynamical conditions does a meta-control decision favor, limit or modify learning, and which observational measurements explain the differences?

The work studies learning as an evolving, observable dynamical process, explicitly distinguishing a **classification** or **suggested policy** from an **effective intervention** in a real engine. It intentionally does not optimize a controller after inspecting the outcomes of a frozen experimental bank.

## F1–F5 functional progression

| Phase | Contract | Evidence boundary |
| --- | --- | --- |
| **F1 — R-source audit** | Functional R–C23 correspondence matrix, equations, seven frozen case banks and independent historical R oracle | R source: 110 checks PASS. No C23 meta-control was present or claimed equivalent at this stage. |
| **F2 — Pure C23 policy** | Historical event precedence, regime observation, action, rate clamping, decisions, plans and rankings | Independent R–C23 oracle: 104 checks PASS. A computed rate is **not** a motor update. |
| **F3 — Effective application** | C23 native adapter, applied-rate receipts, 3 matched supervised-engine pairs | 150 observed states, 144 actual updates; C/R parity and SHA-256 reported PASS. |
| **F4 — Cross-engine contexts** | The same historical controller acts on `vMAR.MLP` and `vMAR.MLP.RL` frozen-target Bellman learning | Six matched within-engine pairs, 300 states, 288 receipts and 288 M02 metrics; independent R parity and SHA reported PASS. |
| **F5 — Dynamic contexts** | One predeclared study: regular descent, periodic target forcing and a single target switch | 36 runs, 18 within-engine pairs, 900 states, 864 effective updates, 864 M02/M03 rows; native and R parity PASS, 31/31 hashes OK. |

### Scientific control loop

The historical recursive policy computes a proposed rate from an observed event:

\[
\eta_k = \operatorname{clip}\bigl(\eta_{k-1}f_\pi(e_k),\eta_{\min},\eta_{\max}\bigr).
\]

The engine then applies the requested rate to its **own native** gradient or semi-gradient update. A receipt records what was actually accepted and measured, including the post-update loss, parameters, rate and gradient. M01 stores the trajectory; M02 reports loss differences, parameter displacements and the descriptive learning-energy proxy

\[
E_k=L_k+\alpha\|g_k\|_2^2;
\]

M03 provides retrospective regime and frontier labels (computed after a trace is sealed in F5). M05 permits descriptive paired comparisons only when all engine-specific metadata and experimental conditions are matched. This proxy is **not** physical energy or a proven Lyapunov function; a M03 oscillation label is **not** evidence of persistent physical oscillation.

## F5 frozen design and findings

The 2 × 3 × 2 × 3 design crosses:

- Native `vMAR.MLP` supervised MSE and `vMAR.MLP.RL` frozen-target Bellman MSE; the latter uses a genuine native semi-gradient, **not** TD-RMSE as a gradient.
- Three target protocols: `regular` (`d_k=0`), `periodic` (`d_k=0.35(-1)^floor((k−1)/3)`), and `switch` (`d_k=0` through k=12, then `+0.70` from k=13).
- Historical fixed η=0.03 and historical reactive-recursive meta-control.
- Seeds 21, 37, 51 and **24 accepted native updates per run**.

The protocol modifies the supervised labels or Bellman rewards **externally** while holding the remaining experimental conditions fixed. Therefore a difference between consecutive observed losses may reflect two separable terms:

\[
\Delta L = \underbrace{L_k(\theta_{k-1})-L_{k-1}(\theta_{k-1})}_{\text{external target change}}
+\underbrace{L_k(\theta_k)-L_k(\theta_{k-1})}_{\text{effect of native update}}.
\]

F5 exports `external_loss_jump`, `update_loss_delta` and an invariant original-objective `nominal_probe` to prevent interpreting a change in the objective as optimizer failure. This is the main observational refinement of F5.

**Observed result:** within all **18/18 paired conditions**, the fixed rate achieved lower final loss on both the current objective and invariant nominal probe. Mean adaptive rates were approximately `0.003075–0.004200`, versus fixed `0.030000`. No within-step loss increase was observed across the 864 accepted updates; periodic/switch between-state increases can be explained partly by the exogenous changes. F5 therefore establishes a **context-specific limitation** of the studied historical controller, not a universal advantage of fixed-rate optimization or a universal disadvantage of meta-control.

The results do not identify a favorable regime for this historical reactive-recursive controller within the frozen bank. Discovering such a regime would require an independently declared experiment testing a different mathematical condition; retrospectively changing thresholds, rates or seeds would invalidate this F5 comparison.

### Audit evidence

The researcher reported:

| Verification | Result |
| --- | --- |
| AppleClang/CMake native integrated consumer | 17/17 CTest PASS |
| M01–M05 + meta-control kernel | 11/11 CTest PASS |
| Independent R–C23 dynamic-context oracle | PASS: 900 states, 864 receipts, 864 metrics, 18 pairs |
| SHA-256 integrity of source, external R scripts and generated evidence | 31/31 OK |

The historical R source remains separate and independently executes the original policy. The original generated `evidencia/` folder is on the researcher's computer, not asserted to be embedded in this repository. See the full [audited closure statement](ML_MC_F5_CIERRE_AUDITADO.md) and [Spanish scientific analysis](ML_META_CONTROL_SINTESIS_F1_F5.es.md).

## API and release boundary

The core `vMAR.ML` remains a C23 source library with an experimental F4 FFI 1.0 and Python `ctypes` binding for **M01–M05**. The new `include/vmar_ml/meta_control.h` and `meta_execution.h` expose **C23** meta-control contracts. Native applications to MLP and RL live in separately linked consumers `ML_MC_F3`, `ML_MC_F4`, and `ML_MC_F5`; those sibling engines are **not** mandatory dependencies of the observational kernel.

These additions **do not** imply that the new intervention API is already exposed in the Python wrapper, a compiled R `.Call` package, stable binary wheels, or a stable cross-platform ABI. No cross-engine absolute-MSE comparison, causal effectiveness claim, population inference or clinical deployment claim is made.

## Reproduce on macOS

Keep `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` and `vMAR.ML` as sibling directories. In the root of `vMAR.ML`:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Then in RStudio, with historical `ML.DSNeuralRNAS/R` accessible separately:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding = "UTF-8")
```

Finally, after `PASS`:

```bash
bash ML_MC_F5/scripts/sha256_MC_F5.sh "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt
```

The final contribution is a verifiable distinction between **observing a dynamical condition**, **deciding a control action**, **applying it to a genuine engine**, and **interpreting its consequences under a changing mathematical context**. The claim is deliberately bounded by what the independent R–C23 experiments establish.
