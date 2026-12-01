# ML-MC-F1 - Experimento piloto *solo R* con entrenamiento realmente adaptativo.
# Ejecutar desde raiz vMAR.ML, despues de revisar la nota de hiperparametros:
# source("ML_MC_F1/reference/run_experiment_in_RStudio_MC_F1.R", encoding="UTF-8")
# No sostiene paridad C23 ni superioridad de la politica ganadora.

source("ML_MC_F1/reference/run_in_RStudio_MC_F1.R", encoding = "UTF-8")
for (f1_src in c("ml_unidad_variable.R", "ml_utilidades_internas.R")) {
  source(file.path(f1_r_dir, f1_src), local = f1_env, encoding = "UTF-8")
}

# Caso EX01: datos sinteticos deterministas, un objetivo, misma semilla y
# presupuesto de aprendizaje para las cuatro configuraciones comparadas.
time <- seq_len(60)
pilot_data <- data.frame(
  y = 0.42 * sin(time / 7) + 0.18 * cos(time / 9) + 0.01 * time / 60
)
pilot_unit <- f1_env$ml_definir_unidad_variable(
  variable_objetivo = "y", rezagos = 3, d_hidden = 4,
  eta = 0.03, iter = 24, init_sd = 0.08, seed = 2026,
  activation = "tanh", normalizar = TRUE
)

# Auditoria de la forma original de la unidad: el entrenador adaptativo
# historico consulta campos top-level, aunque el constructor los guardo
# dentro de unidad$config. Registrar la discrepancia sin cambiar las fuentes.
pilot_aliases <- c("d_hidden", "activation", "iter", "init_sd", "seed")
pilot_defaults <- list(d_hidden = 5L, activation = "tanh", iter = 100L,
                       init_sd = 0.1, seed = NA)
pilot_audit <- data.frame(
  field = pilot_aliases,
  configured = vapply(pilot_aliases, function(k) as.character(pilot_unit$config[[k]]), ""),
  legacy_top_level = vapply(pilot_aliases, function(k) {
    v <- f1_env$ml_extraer_campo_defecto(pilot_unit, k, pilot_defaults[[k]])
    as.character(v)
  }, ""),
  stringsAsFactors = FALSE
)

# Adaptacion EXPLICITA DEL FIXTURE, no parche del paquete R:
# los cinco campos se exponen tambien en top-level para que la implementacion
# historica del entrenador adaptativo use los mismos valores declarados.
for (k in pilot_aliases) pilot_unit[[k]] <- pilot_unit$config[[k]]

pilot_grid <- f1_env$ml_crear_grilla_meta_control(
  tipos = c("conservadora", "reactiva"),
  modos = c("local", "recursivo"),
  tol_grad_alto_vals = c(0.5)
)
stopifnot(nrow(pilot_grid) == 4L)

pilot_meta <- f1_env$ml_ejecutar_meta_control_adaptativo(
  unidad = pilot_unit, datos = pilot_data,
  grilla_meta = pilot_grid, verbose = FALSE
)
pilot_rank <- f1_env$ml_ranquear_meta_control(pilot_meta)
stopifnot(nrow(pilot_rank) == 4L,
          all(is.finite(pilot_rank$score_meta)))

pilot_evidence <- file.path(getwd(), "evidencia", "ML_MC_F1")
dir.create(pilot_evidence, recursive = TRUE, showWarnings = FALSE)
write.csv(pilot_audit, file.path(pilot_evidence, "08-diagnostico-hiperparametros-r.csv"),
          row.names = FALSE)
write.csv(pilot_meta$indicadores,
          file.path(pilot_evidence, "09-experimento-r-indicadores.csv"),
          row.names = FALSE)
write.csv(pilot_rank,
          file.path(pilot_evidence, "10-experimento-r-ranking.csv"),
          row.names = FALSE)
writeLines(c(
  "ML-MC-F1 R-only training pilot PASS",
  "cases=4 paired configurations; synthetic deterministic time series",
  "profiles=conservadora/reactiva x local/recursivo",
  "fixture_adapter=explicit top-level aliases for historic adaptive trainer",
  "C23 meta-control parity=NOT_TESTED",
  "ranking=descriptive, no universal superiority claim"
), file.path(pilot_evidence, "11-experimento-r.log"))

cat("ML-MC-F1 R-only meta-control experiment PASS, arms=4\n")
cat("Revisar evidencia/ML_MC_F1/08-diagnostico-hiperparametros-r.csv\n")
cat("C23 meta-control parity: NOT TESTED (F2 pendiente)\n")
