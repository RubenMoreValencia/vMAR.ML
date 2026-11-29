# F3.4 M05 independent R reference for F2's STRICT_PAIRED_V1 protocol.
# It does not call C23 or apply historical R control policies.
# Usage: Rscript reference/oracle_evaluation.R \
#   /absolute/path/ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R \
#   build/evaluation_c.csv
# The historical R ranking is NOT a retrospective causal evaluation. Only
# its published loss-orientation utility is tested as ancillary provenance.

args <- commandArgs(trailingOnly = TRUE)
if (length(args) != 2L) stop("Expected: <historical R evaluation> <C23 CSV>")
r_source <- normalizePath(args[[1L]], mustWork = TRUE)
c_csv <- normalizePath(args[[2L]], mustWork = TRUE)

historical <- new.env(parent = baseenv())
sys.source(r_source, envir = historical)
if (!is.function(historical$ml_normalizar_01)) {
  stop("Historical R evaluation source lacks ml_normalizar_01")
}
# Lower observed loss must receive the higher orientation score. This is a
# historical utility check ONLY; ranking and policy generation are excluded.
orientation <- historical$ml_normalizar_01(c(0.60, 0.75), invertir = TRUE)
if (!isTRUE(all.equal(as.numeric(orientation), c(1, 0)))) {
  stop("Historical R orientation utility failed")
}

new_run <- function(id, values, dataset = "data_A", loss = "mse",
                    arch = "mlp-2", split = "test", seed = 41L,
                    budget = 3L, p = 2L) {
  list(
    id = id, values = values, dataset = dataset, variable = "temperatura",
    p = p, loss = loss, architecture = arch, cohort = "cohort-a",
    split = split, dynamics = "local", integrator = "rk-fixed",
    metric_source = "frozen-loss", seed = seed, budget = budget,
    observed_attempts = 2L
  )
}

baseline <- new_run("baseline-fixed", c(1.0, .85, .75))
candidate <- new_run("candidate-observed", c(.95, .72, .60))
other <- new_run("candidate-other", c(.95, .72, .60), dataset = "data_B",
                 budget = 4L)
split_seed <- new_run("candidate-observed", c(.95, .72, .60),
                      split = "validation", seed = 42L)
missing <- new_run("candidate-missing", c(.95, .72, NA_real_))
changed <- new_run("candidate-loss", c(.95, .72, .60), loss = "mae",
                   arch = "cnn")
zero <- new_run("baseline-zero", c(1.0, .1, 0.0))
negative <- new_run("candidate-negative", c(.8, .2, -.2))

reason <- function(b, c) {
  comparisons <- c(
    b$dataset != c$dataset,
    b$variable != c$variable,
    b$p != c$p,
    b$architecture != c$architecture,
    b$loss != c$loss,
    b$cohort != c$cohort,
    b$split != c$split,
    b$dynamics != c$dynamics,
    b$integrator != c$integrator,
    b$budget != c$budget,
    b$metric_source != c$metric_source,
    b$seed != c$seed,
    b$id == c$id
  )
  sum(2^(which(comparisons) - 1L))
}

evaluate <- function(label, b, c) {
  why <- reason(b, c)
  b_has <- !is.na(tail(b$values, 1L))
  c_has <- !is.na(tail(c$values, 1L))
  b_final <- if (b_has) tail(b$values, 1L) else 0.0
  c_final <- if (c_has) tail(c$values, 1L) else 0.0
  available <- as.integer(b_has) + 2L * as.integer(c_has)
  comparison <- if (why != 0L) 1L else if (!b_has || !c_has) 2L else 0L
  diff <- 0.0
  relative <- 0.0
  if (comparison == 0L) {
    diff <- b_final - c_final
    available <- available + 4L
    if (b_final != 0.0) {
      relative <- diff / abs(b_final)
      available <- available + 8L
    }
  }
  data.frame(
    case = label, baseline_id = b$id, candidate_id = c$id,
    cohort_id = b$cohort, split_id = b$split,
    score_config = "strict_paired_final_loss_v1",
    comparability = comparison, equivalence = 0L,
    reasons = why, available = available,
    baseline_n_valid = sum(!is.na(b$values)),
    candidate_n_valid = sum(!is.na(c$values)),
    baseline_observed_attempts = b$observed_attempts,
    candidate_observed_attempts = c$observed_attempts,
    baseline_final_loss = b_final, candidate_final_loss = c_final,
    difference = diff, relative_difference = relative,
    stringsAsFactors = FALSE
  )
}

expected <- do.call(rbind, list(
  evaluate("comparable", baseline, candidate),
  evaluate("dataset_budget", baseline, other),
  evaluate("split_seed", baseline, split_seed),
  evaluate("missing_final", baseline, missing),
  evaluate("same_run", baseline, baseline),
  evaluate("architecture_loss", baseline, changed),
  evaluate("zero_baseline", zero, negative)
))
rownames(expected) <- NULL
actual <- utils::read.csv(c_csv, check.names = FALSE,
                          stringsAsFactors = FALSE)
if (!identical(names(expected), names(actual)) ||
    nrow(expected) != nrow(actual)) {
  stop("M05 independent oracle FAIL: table schema or row count differs")
}
for (col in names(expected)) {
  a <- expected[[col]]
  b <- actual[[col]]
  if (!identical(is.na(a), is.na(b))) {
    stop(sprintf("M05 oracle FAIL: missingness in '%s'", col))
  }
  if (is.numeric(a)) {
    tolerance <- 1e-12 + 1e-10 * abs(a)
    if (any(abs(as.numeric(b) - as.numeric(a)) > tolerance)) {
      stop(sprintf("M05 oracle FAIL: numeric field '%s'", col))
    }
  } else if (!identical(as.character(a), as.character(b))) {
    stop(sprintf("M05 oracle FAIL: textual field '%s'", col))
  }
}
cat(sprintf("R–C23 independent M05 OBSERVATIONAL oracle PASS, cases=%d, protocol=strict_paired_final_loss_v1\n",
            nrow(expected)))
