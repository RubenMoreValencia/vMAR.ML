# Independent historical-R oracle for F3.2. It never calls the C23 library.
# Usage: Rscript reference/oracle_regimes.R \
#   /absolute/path/ML.DSNeuralRNAS/R/ml_regimenes_aprendizaje.R \
#   /absolute/path/ML.DSNeuralRNAS/R/ml_fronteras_correccion.R \
#   build/regimes_c.csv
#
# Provenance: ML.DSNeuralRNAS 0.1.0,
# commit 556c75ab7539e98ef887c47e88b3f10e5238e9dd.

args <- commandArgs(trailingOnly = TRUE)
if (length(args) != 3L) {
  stop("Expected: <historical regimes R> <historical frontiers R> <C23 CSV>")
}
regime_path <- normalizePath(args[[1]], mustWork = TRUE)
frontier_path <- normalizePath(args[[2]], mustWork = TRUE)
csv_path <- normalizePath(args[[3]], mustWork = TRUE)

historical <- new.env(parent = baseenv())
sys.source(regime_path, envir = historical)
sys.source(frontier_path, envir = historical)

# Deliberately reconstructed from the published fixture, NOT read from the
# C23 CSV. The reference and implementation must remain independent.
loss <- c(1.00, .80, .79999, .79998, .83, .83, .80,
          .82, .79, .81, .78, .77, .80, .80)
grad <- c(.1, .1, .005, .05, .1, .004, .2,
          .1, .1, .1, .1, .6, .7, .05)
theta <- c(0, .2, .21, .22, .24, .24, .34,
           .44, .54, .64, .74, .84, .94, .94)
alpha <- 0.1
n <- length(loss)

componentes <- data.frame(
  variable = rep("x", n),
  iter = seq_len(n) - 1L,
  loss = loss,
  delta_loss = c(NA_real_, diff(loss)),
  grad_norm = grad,
  velocidad_parametrica = c(NA_real_, abs(diff(theta))),
  energia_aprendizaje = loss + alpha * grad^2,
  stringsAsFactors = FALSE
)
base <- structure(
  list(variable = "x", componentes = componentes),
  class = c("ml_componentes_dinamicos", "list")
)

reg <- historical$ml_detectar_regimenes_aprendizaje(
  base,
  tol_delta = 1e-4,
  tol_grad_bajo = 1e-2,
  tol_vel_baja = 1e-4,
  ventana_oscilacion = 5L
)
front <- historical$ml_detectar_fronteras_aprendizaje(
  reg,
  reglas = historical$ml_definir_reglas_frontera(
    tol_delta = 1e-4,
    tol_grad_bajo = 1e-2,
    tol_grad_alto = 0.5,
    tol_vel_baja = 1e-4,
    tol_energia_alta = NULL
  ),
  q_energia_alta = .90
)

expected <- data.frame(
  k = seq_len(n) - 1L,
  regime = reg$regimenes$regimen,
  quality = c(0L, rep(2L, n - 1L)),
  regime_rule = reg$regimenes$regimen,
  frontier = front$fronteras$evento_frontera,
  severity = front$fronteras$severidad,
  frontier_rule = front$fronteras$evento_frontera,
  energy_threshold = rep(front$energia_alta, n),
  stringsAsFactors = FALSE
)
actual <- utils::read.csv(csv_path, check.names = FALSE)
if (nrow(actual) != n) stop("F3.2 oracle FAIL: unexpected row count")
if (!identical(names(actual), names(expected))) {
  stop("F3.2 oracle FAIL: column contract differs")
}

for (name in names(expected)) {
  x <- expected[[name]]
  y <- actual[[name]]
  if (!identical(is.na(x), is.na(y))) {
    stop(sprintf("F3.2 oracle FAIL: missingness differs in %s", name))
  }
  if (is.numeric(x)) {
    valid <- !is.na(x)
    if (any(!is.finite(x[valid])) || any(!is.finite(y[valid])) ||
        any(abs(x[valid] - y[valid]) >
            1e-12 + 1e-10 * abs(x[valid]))) {
      stop(sprintf("F3.2 oracle FAIL: numeric mismatch in %s", name))
    }
  } else if (!identical(as.character(x), as.character(y))) {
    ix <- which(as.character(x) != as.character(y))[1L]
    stop(sprintf("F3.2 oracle FAIL: %s, k=%s, R=%s, C23=%s",
                 name, expected$k[[ix]], x[[ix]], y[[ix]]))
  }
}
cat(sprintf("R–C23 independent M03 oracle PASS, rows=%d, profile=legacy_r_0_1_0\n", n))
