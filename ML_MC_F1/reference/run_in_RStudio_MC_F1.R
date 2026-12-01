# ML-MC-F1 - Oraculo de contratos R originales frente al banco congelado.
# Uso desde la raiz vMAR.ML:
#   source("ML_MC_F1/reference/run_in_RStudio_MC_F1.R", encoding = "UTF-8")
# No requiere que ML.DSNeuralRNAS y vMAR.ML esten en la misma carpeta.
# NO ejecuta C23 de meta-control: esto es el oraculo R de referencia F1.

f1_root <- file.path(getwd(), "ML_MC_F1")
stopifnot(file.exists(file.path(f1_root, "cases", "01_decisions.csv")))

f1_r_dir <- Sys.getenv("ML_DSNEURALRNAS_R_DIR", unset = "")
f1_default_r <- "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
if (!nzchar(f1_r_dir) && file.exists(file.path(f1_default_r, "ml_control_dinamico.R"))) {
  f1_r_dir <- f1_default_r
}
if (!nzchar(f1_r_dir)) {
  cat("Selecciona ML.DSNeuralRNAS/R/ml_control_dinamico.R\n")
  f1_r_dir <- dirname(file.choose())
}
f1_r_dir <- normalizePath(f1_r_dir, mustWork = TRUE)

f1_source_files <- c(
  "ml_control_dinamico.R",
  "ml_entrenamiento_adaptativo.R",
  "ml_meta_control.R",
  "ml_optimizacion_meta_control.R",
  "ml_evaluacion_politicas_control.R"
)
stopifnot(all(file.exists(file.path(f1_r_dir, f1_source_files))))
f1_env <- new.env(parent = globalenv())
for (f1_src in f1_source_files) {
  source(file.path(f1_r_dir, f1_src), local = f1_env, encoding = "UTF-8")
}

f1_cases <- function(name) {
  read.csv(
    file.path(f1_root, "cases", name),
    stringsAsFactors = FALSE, na.strings = c("", "NA"), check.names = FALSE
  )
}
f1_equal_num <- function(actual, expected, id, field, atol = 1e-12, rtol = 1e-10) {
  if (length(actual) != 1L || length(expected) != 1L ||
      !is.finite(actual) || !is.finite(expected) ||
      abs(actual - expected) > atol + rtol * max(abs(actual), abs(expected))) {
    stop("ML-MC-F1 ", id, ": fallo ", field, " actual=", actual,
         " esperado=", expected, call. = FALSE)
  }
}
f1_equal_text <- function(actual, expected, id, field) {
  if (!identical(as.character(actual), as.character(expected))) {
    stop("ML-MC-F1 ", id, ": fallo ", field, " actual=", actual,
         " esperado=", expected, call. = FALSE)
  }
}
f1_rows <- data.frame(
  section = character(), case_id = character(), status = character(),
  stringsAsFactors = FALSE
)
f1_record <- function(section, id) {
  f1_rows <<- rbind(f1_rows, data.frame(
    section = section, case_id = as.character(id), status = "PASS",
    stringsAsFactors = FALSE
  ))
}

# 1. Politicas puras originales de R.
f1_decisions <- f1_cases("01_decisions.csv")
for (i in seq_len(nrow(f1_decisions))) {
  z <- f1_decisions[i, ]
  p <- f1_env$ml_definir_politica_control(
    tipo = z$policy, eta_base = 0.03,
    eta_min = z$eta_min, eta_max = z$eta_max
  )
  a <- f1_env$ml_clasificar_accion_control(
    evento_frontera = z$event, regimen = z$regime,
    eta_actual = z$eta_reference, politica = p
  )
  f1_equal_text(a$accion, z$expected_action, z$case_id, "accion")
  f1_equal_num(a$factor, z$expected_factor, z$case_id, "factor")
  f1_equal_num(a$eta_sugerida, z$expected_eta, z$case_id, "eta")
  f1_record("decision", z$case_id)
}

# 2. Clasificacion en linea y precedencia de reglas.
f1_frontiers <- f1_cases("02_frontiers_online.csv")
for (i in seq_len(nrow(f1_frontiers))) {
  z <- f1_frontiers[i, ]
  config <- f1_env$ml_definir_config_entrenamiento_adaptativo(
    tol_delta = z$delta_tolerance,
    tol_grad_alto = z$high_gradient_tolerance,
    tol_grad_bajo = z$low_gradient_tolerance,
    tol_vel_baja = z$low_velocity_tolerance
  )
  fr <- f1_env$ml_clasificar_frontera_en_linea(
    loss_actual = z$loss_current,
    loss_anterior = z$loss_previous,
    grad_norm = z$gradient_norm,
    velocidad_parametrica = z$parameter_velocity,
    config = config
  )
  f1_equal_text(fr$evento_frontera, z$expected_event, z$case_id, "evento")
  f1_equal_text(fr$regimen, z$expected_regime, z$case_id, "regimen")
  f1_equal_text(fr$severidad, z$expected_severity, z$case_id, "severidad")
  f1_record("frontier", z$case_id)
}

# 3. Tasa local versus recursiva, con mismo historial declarado.
f1_sequences <- f1_cases("03_sequences.csv")
for (i in seq_len(nrow(f1_sequences))) {
  z <- f1_sequences[i, ]
  policy <- f1_env$ml_definir_politica_control(tipo = z$policy, eta_base = z$eta_base)
  config <- f1_env$ml_definir_config_entrenamiento_adaptativo(
    politica = policy, modo_eta = z$mode
  )
  ref <- if (z$mode == "local") z$eta_base else z$eta_previous
  f1_equal_num(ref, z$eta_reference, z$case_id, "eta_reference")
  a <- f1_env$ml_calcular_eta_adaptativa(
    evento_frontera = z$event, regimen = "no_utilizado_por_funcion_R",
    eta_actual = z$eta_previous, config = config
  )
  f1_equal_text(a$accion, z$expected_action, z$case_id, "accion")
  f1_equal_num(a$factor, z$expected_factor, z$case_id, "factor")
  f1_equal_num(a$eta_sugerida, z$expected_eta, z$case_id, "eta")
  f1_record("sequence", z$case_id)
}

# 4. Puntuacion y Pareto originales sobre una cohorte fija.
f1_indicator <- f1_cases("04_rank_indicators.csv")
f1_rank_expected <- f1_cases("05_rank_expected.csv")
meta <- structure(list(
  indicadores = f1_indicator,
  base_metricas = data.frame(loss_final = 1.0)
), class = c("ml_meta_control_adaptativo", "list"))
opt <- structure(list(
  indicadores = f1_indicator
), class = c("ml_optimizacion_meta_control", "list"))
rank_meta <- f1_env$ml_ranquear_meta_control(meta)
rank_opt <- f1_env$ml_ranquear_optimizacion_meta_control(opt)
pareto <- f1_env$ml_detectar_pareto_optimizacion_meta(opt)
for (i in seq_len(nrow(f1_rank_expected))) {
  z <- f1_rank_expected[i, ]
  im <- match(z$id_meta, rank_meta$id_meta)
  io <- match(z$id_meta, rank_opt$id_meta)
  ip <- match(z$id_meta, pareto$id_meta)
  stopifnot(!is.na(im), !is.na(io), !is.na(ip))
  f1_equal_num(rank_meta$score_meta[im], z$expected_score_meta, z$id_meta, "score_meta")
  f1_equal_num(rank_opt$score_opt[io], z$expected_score_opt, z$id_meta, "score_opt")
  f1_equal_num(im, z$expected_rank_meta, z$id_meta, "rank_meta")
  f1_equal_num(io, z$expected_rank_opt, z$id_meta, "rank_opt")
  f1_equal_text(pareto$pareto[ip], z$expected_pareto, z$id_meta, "pareto")
  f1_record("ranking", z$id_meta)
}

# 5. Grilla historica de 18 configuraciones (orden de expand.grid incluido).
f1_grid_expected <- f1_cases("06_meta_grid.csv")
grid <- f1_env$ml_crear_grilla_meta_control()
stopifnot(nrow(grid) == nrow(f1_grid_expected),
          !anyDuplicated(grid$id_meta))
for (i in seq_len(nrow(grid))) {
  z <- f1_grid_expected[i, ]
  for (nm in setdiff(names(f1_grid_expected), "row_index")) {
    if (is.numeric(grid[[nm]])) {
      f1_equal_num(grid[[nm]][i], z[[nm]], i, nm)
    } else {
      f1_equal_text(grid[[nm]][i], z[[nm]], i, nm)
    }
  }
  f1_record("grid", paste0("GRID_", i))
}

# 6. Rechazos contractuales del R original.
f1_invalid <- f1_cases("07_rejection_cases.csv")
f1_bad_call <- function(call_id) {
  switch(call_id,
    invalid_policy = f1_env$ml_definir_politica_control(tipo = "inexistente"),
    eta_base_zero = f1_env$ml_definir_politica_control(eta_base = 0),
    eta_limits_inverted = f1_env$ml_definir_politica_control(eta_min = .1, eta_max = .1),
    eta_current_negative = f1_env$ml_clasificar_accion_control(
      "sin_frontera", "descenso_dirigido", -0.01,
      f1_env$ml_definir_politica_control()
    ),
    grid_bad_mode = f1_env$ml_crear_grilla_meta_control(modos = "otro"),
    opt_max_configs_zero = f1_env$ml_crear_grilla_optimizacion_meta_control(max_configs = 0),
    stop("Caso de rechazo no reconocido: ", call_id)
  )
}
for (i in seq_len(nrow(f1_invalid))) {
  z <- f1_invalid[i, ]
  error_observed <- tryCatch({
    f1_bad_call(z$call_id)
    FALSE
  }, error = function(e) TRUE)
  if (!isTRUE(error_observed)) {
    stop("Se esperaba rechazo R en ", z$case_id, "/", z$call_id)
  }
  f1_record("rejection", z$case_id)
}

f1_evidence <- file.path(getwd(), "evidencia", "ML_MC_F1")
dir.create(f1_evidence, recursive = TRUE, showWarnings = FALSE)
write.csv(f1_rows, file.path(f1_evidence, "07-resultados-oraculo-r.csv"), row.names = FALSE)
writeLines(capture.output(sessionInfo()), file.path(f1_evidence, "06-sesion-r.txt"))
writeLines(c(
  "ML-MC-F1 independent R source oracle PASS",
  paste0("checks=", nrow(f1_rows)),
  paste0("source_dir=", f1_r_dir),
  "scope=R legacy source against frozen mathematical bank",
  "C23 meta-control parity=NOT_TESTED",
  paste0("source_md5:", paste(names(tools::md5sum(file.path(f1_r_dir, f1_source_files))),
                                tools::md5sum(file.path(f1_r_dir, f1_source_files)),
                                collapse = " | "))
), file.path(f1_evidence, "05-oraculo-r-contratos.log"))

cat("ML-MC-F1 independent R source oracle PASS, checks=", nrow(f1_rows), "\n", sep = "")
cat("C23 meta-control parity: NOT TESTED (F2 pendiente)\n")
cat("Evidencia: ", f1_evidence, "\n", sep = "")
