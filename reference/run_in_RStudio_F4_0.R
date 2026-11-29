# F4.0 documentation-baseline check only. It reuses the independent F3.4
# mathematical oracle WITHOUT loading any unimplemented F4 R binding.
# The original F3.4 evidence files are never overwritten by this runner.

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
result <- suppressWarnings(system2(
  command = rscript, args = args, stdout = TRUE, stderr = TRUE
))
cat(result, sep = "\n")
exit_code <- attr(result, "status")
if (is.null(exit_code)) exit_code <- 0L
cat("\nCodigo de salida:", exit_code, "\n")

dir.create("evidencia/F4_0", recursive = TRUE, showWarnings = FALSE)
writeLines(result, "evidencia/F4_0/06-oraculo-r-c23.log")
writeLines(capture.output(sessionInfo()), "evidencia/F4_0/07-sesion-r.txt")
if (exit_code != 0L) stop("F4.0: falló la regresión independiente R–C23")
