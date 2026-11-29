# Interactive F3.3 RStudio runner. Open vMAR.ML as working directory first:
# setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
# C23 must have emitted build/base_c.csv before this script is run.

stopifnot(
  file.exists("reference/oracle_base.R"),
  file.exists("build/base_c.csv")
)
message("Selecciona ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R")
r_base <- file.choose()
stopifnot(basename(r_base) == "ml_base_dinamica_aprendida.R")

rscript <- file.path(R.home("bin"), "Rscript")
args <- shQuote(c(
  normalizePath("reference/oracle_base.R", mustWork = TRUE),
  normalizePath(r_base, mustWork = TRUE),
  normalizePath("build/base_c.csv", mustWork = TRUE)
))

resultado <- suppressWarnings(system2(
  command = rscript, args = args, stdout = TRUE, stderr = TRUE
))
cat(resultado, sep = "\n")
estado <- attr(resultado, "status")
if (is.null(estado)) estado <- 0L
cat("\nCodigo de salida:", estado, "\n")

dir.create("evidencia/F3_3", showWarnings = FALSE, recursive = TRUE)
writeLines(resultado, "evidencia/F3_3/05-paridad-estructural-r-c23.log")
writeLines(capture.output(sessionInfo()), "evidencia/F3_3/06-sesion-r.txt")
if (estado != 0L) stop("F3.3: la validación estructural R-C23 falló")
