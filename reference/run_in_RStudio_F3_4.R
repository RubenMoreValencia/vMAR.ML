# Interactive F3.4 RStudio sequence. C23 first writes build/evaluation_c.csv.
# The historical R and C23 source folders are intentionally kept separate.

stopifnot(file.exists("reference/oracle_evaluation.R"),
          file.exists("build/evaluation_c.csv"))
message("Selecciona ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R")
r_eval <- file.choose()
stopifnot(basename(r_eval) == "ml_evaluacion_politicas_control.R")

rscript <- file.path(R.home("bin"), "Rscript")
args <- shQuote(c(
  normalizePath("reference/oracle_evaluation.R", mustWork = TRUE),
  normalizePath(r_eval, mustWork = TRUE),
  normalizePath("build/evaluation_c.csv", mustWork = TRUE)
))
resultado <- suppressWarnings(system2(
  command = rscript, args = args, stdout = TRUE, stderr = TRUE
))
cat(resultado, sep = "\n")
estado <- attr(resultado, "status")
if (is.null(estado)) estado <- 0L
cat("\nCodigo de salida:", estado, "\n")

dir.create("evidencia/F3_4", recursive = TRUE, showWarnings = FALSE)
writeLines(resultado, "evidencia/F3_4/05-oraculo-retrospectivo-r-c23.log")
writeLines(capture.output(sessionInfo()), "evidencia/F3_4/06-sesion-r.txt")
if (estado != 0L) stop("F3.4: la comparación independiente R-C23 falló")
