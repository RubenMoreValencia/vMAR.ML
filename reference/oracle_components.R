# Independent historical-R oracle; NEVER calls C23 or Python bindings.
# Usage: Rscript reference/oracle_components.R \
#   ../ML.DSNeuralRNAS/R/ml_componentes_dinamicos.R build/metrics_c.csv

args <- commandArgs(trailingOnly = TRUE)
if (length(args) != 2L) {
  stop("Expected: <historical R module path> <C23 output CSV path>")
}
module_path <- normalizePath(args[[1]], mustWork = TRUE)
c_output <- normalizePath(args[[2]], mustWork = TRUE)

# The source is an independently maintained reference from the archived R
# package. Pin its repository commit before generating scientific evidence:
# 556c75ab7539e98ef887c47e88b3f10e5238e9dd (ML.DSNeuralRNAS 0.1.0).
ref <- new.env(parent = baseenv())
sys.source(module_path, envir = ref)

loss <- c(1.0, 0.8, 0.7)
grad_norm <- c(0.5, 0.2, 0.1)
theta <- matrix(c(0, 0, 0.3, 0.4, 0.3, 0.5), ncol = 2, byrow = TRUE)
alpha <- 0.1

expected <- data.frame(
  k = 0:2,
  delta_loss = ref$ml_calcular_variacion_perdida(loss),
  theta_displacement = ref$ml_calcular_velocidad_parametrica(theta),
  energy_proxy = ref$ml_calcular_energia_aprendizaje(loss, grad_norm, alpha),
  gradient_norm = ref$ml_calcular_norma_gradiente(grad_norm),
  relative_loss_reduction = (loss[[1]] - loss) / loss[[1]]
)
actual <- utils::read.csv(c_output, na.strings = "", check.names = FALSE)
if (!identical(names(expected), names(actual))) {
  stop("Oracle failed: column names differ")
}
if (!identical(expected$k, actual$k)) stop("Oracle failed: indices differ")

abs_tol <- 1e-12
rel_tol <- 1e-10
for (name in names(expected)[-1L]) {
  x <- expected[[name]]
  y <- actual[[name]]
  if (!identical(is.na(x), is.na(y))) {
    stop(sprintf("Oracle failed: missingness mismatch in %s", name))
  }
  valid <- !is.na(x)
  if (any(!is.finite(x[valid])) || any(!is.finite(y[valid]))) {
    stop(sprintf("Oracle failed: nonfinite values in %s", name))
  }
  if (any(abs(x[valid] - y[valid]) > abs_tol + rel_tol * abs(x[valid]))) {
    stop(sprintf("Oracle failed: numeric mismatch in %s", name))
  }
}
cat("R–C23 independent oracle PASS, rows=3, variables=5\n")
