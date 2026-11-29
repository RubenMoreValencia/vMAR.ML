# F4.1: regression of the historical, independent M05 R-C23 oracle.
# The new FFI shared library must NOT be loaded by this oracle: C23
# produces the CSV independently, and historical R recomputes its checks.
# Historical evidence in evidencia/F3_4 and F4_0 is never overwritten.

stopifnot(file.exists("reference/oracle_evaluation.R"),
          file.exists("build/evaluation_c.csv"))
message("Selecciona ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R")
modulo_r <- file.choose()
stopifnot(basename(modulo_r) == "ml_evaluacion_politicas_control.R")

ejecutable_r <- file.path(R.home("bin"), "Rscript")
argumentos <- shQuote(c(
  normalizePath("reference/oracle_evaluation.R", mustWork = TRUE),
  normalizePath(modulo_r, mustWork = TRUE),
  normalizePath("build/evaluation_c.csv", mustWork = TRUE)
))

resultado <- suppressWarnings(system2(
  command = ejecutable_r,
  args = argumentos,
  stdout = TRUE,
  stderr = TRUE
))
cat(resultado, sep = "\n")
estado <- attr(resultado, "status")
if (is.null(estado)) estado <- 0L
cat("\nCodigo de salida:", estado, "\n")

dir.create("evidencia/F4_1", recursive = TRUE, showWarnings = FALSE)
writeLines(c(resultado, paste("Codigo de salida:", estado)),
           "evidencia/F4_1/08-oraculo-r-c23.log")
writeLines(capture.output(sessionInfo()),
           "evidencia/F4_1/09-sesion-r.txt")
if (estado != 0L) stop("F4.1: falló la regresión independiente R-C23")
