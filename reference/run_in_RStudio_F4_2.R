# F4.2: independent M05 C23-historical R regression after Python changes.
# No Python import or dynamic library use is allowed in the oracle itself.
# Keep F3.4 / F4.1 evidence immutable; write only to evidencia/F4_2.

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
  command = ejecutable_r, args = argumentos, stdout = TRUE, stderr = TRUE
))
cat(resultado, sep = "\n")
estado <- attr(resultado, "status")
if (is.null(estado)) estado <- 0L
cat("\nCodigo de salida:", estado, "\n")

dir.create("evidencia/F4_2", recursive = TRUE, showWarnings = FALSE)
writeLines(c(resultado, paste("Codigo de salida:", estado)),
           "evidencia/F4_2/10-oraculo-r-c23.log")
writeLines(capture.output(sessionInfo()),
           "evidencia/F4_2/11-sesion-r.txt")
if (estado != 0L) stop("F4.2: falló la regresión independiente R-C23")
