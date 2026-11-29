# F3.2 RStudio runner. Run AFTER the C23 emitter has produced
# build/regimes_c.csv. The two historical R files may live in any folder.
# Open vMAR.ML as the working directory first:
# setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")

stopifnot(
  file.exists("reference/oracle_regimes.R"),
  file.exists("build/regimes_c.csv")
)

message("Selecciona ML.DSNeuralRNAS/R/ml_regimenes_aprendizaje.R")
r_regimenes <- file.choose()
stopifnot(basename(r_regimenes) == "ml_regimenes_aprendizaje.R")

message("Selecciona ML.DSNeuralRNAS/R/ml_fronteras_correccion.R")
r_fronteras <- file.choose()
stopifnot(basename(r_fronteras) == "ml_fronteras_correccion.R")

rscript <- file.path(R.home("bin"), "Rscript")
args <- shQuote(c(
  normalizePath("reference/oracle_regimes.R", mustWork = TRUE),
  normalizePath(r_regimenes, mustWork = TRUE),
  normalizePath(r_fronteras, mustWork = TRUE),
  normalizePath("build/regimes_c.csv", mustWork = TRUE)
))

resultado <- suppressWarnings(system2(
  command = rscript, args = args, stdout = TRUE, stderr = TRUE
))
cat(resultado, sep = "\n")
estado <- attr(resultado, "status")
if (is.null(estado)) estado <- 0L
cat("\nCodigo de salida:", estado, "\n")

dir.create("evidencia/F3_2", showWarnings = FALSE, recursive = TRUE)
writeLines(resultado, "evidencia/F3_2/05-paridad-r-c23.log")
writeLines(capture.output(sessionInfo()), "evidencia/F3_2/06-sesion-r.txt")

if (estado != 0L) stop("F3.2: la comparación R-C23 falló")
