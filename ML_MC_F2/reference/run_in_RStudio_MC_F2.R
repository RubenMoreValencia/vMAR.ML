# ML-MC-F2 - Genuine, independently computed R source ↔ C23 parity.
# Use from root vMAR.ML after `make emit-mc-f2` in CLion:
#   source("ML_MC_F2/reference/run_in_RStudio_MC_F2.R", encoding="UTF-8")
# Source ML.DSNeuralRNAS modules are NEVER copied into vMAR.ML.

mc_f2_root <- getwd()
mc_f2_cases <- file.path(mc_f2_root, "ML_MC_F1", "cases")
mc_f2_out <- file.path(mc_f2_root, "build")
mc_f2_evidence <- file.path(mc_f2_root, "evidencia", "ML_MC_F2")
dir.create(mc_f2_evidence, recursive = TRUE, showWarnings = FALSE)

mc_f2_names <- c("mc_f2_decisions_c.csv", "mc_f2_frontiers_c.csv",
                 "mc_f2_sequences_c.csv", "mc_f2_rank_c.csv", "mc_f2_grid_c.csv")
stopifnot(all(file.exists(file.path(mc_f2_out, mc_f2_names))))

# F1 provides the historical R-source loader and verifies the frozen
# mathematical baseline against the ORIGINAL, separately located R modules.
# Suppress its earlier F1-only 'C parity NOT TESTED' diagnostic in this phase.
invisible(capture.output(source(
  file.path(mc_f2_root, "ML_MC_F1", "reference", "run_in_RStudio_MC_F1.R"),
  local = TRUE, encoding = "UTF-8"
)))
stopifnot(exists("f1_env"), is.environment(f1_env))

mc_f2_read <- function(dir, name) read.csv(
  file.path(dir, name), stringsAsFactors = FALSE, na.strings = c("", "NA"),
  check.names = FALSE
)
mc_f2_equal <- function(actual, expected, id, field, atol = 1e-12, rtol = 1e-10) {
  if (is.numeric(actual) && is.numeric(expected)) {
    if (length(actual) != 1L || length(expected) != 1L ||
        !is.finite(actual) || !is.finite(expected) ||
        abs(actual - expected) > atol + rtol * max(abs(actual), abs(expected))) {
      stop("ML-MC-F2 ", id, " diferencia ", field, ": C23=", actual,
           ", R=", expected, call. = FALSE)
    }
  } else if (!identical(as.character(actual), as.character(expected))) {
    stop("ML-MC-F2 ", id, " diferencia ", field, ": C23=", actual,
         ", R=", expected, call. = FALSE)
  }
}
mc_f2_audit <- data.frame(section = character(), case_id = character(),
                          status = character(), stringsAsFactors = FALSE)
mc_f2_pass <- function(section, id) {
  mc_f2_audit <<- rbind(mc_f2_audit,
    data.frame(section = section, case_id = id, status = "PASS"))
}
mc_f2_match <- function(result, ids, i) {
  j <- match(as.character(ids[i]), result[[1]])
  if (is.na(j)) stop("Falta un caso C23: ", ids[i], call. = FALSE)
  result[j, , drop = FALSE]
}

# 1. Decision policy against historical R, not expected CSV outputs.
mc_d <- mc_f2_read(mc_f2_out, "mc_f2_decisions_c.csv")
mc_input_d <- mc_f2_read(mc_f2_cases, "01_decisions.csv")
stopifnot(nrow(mc_d) == nrow(mc_input_d), !anyDuplicated(mc_d$case_id))
for (i in seq_len(nrow(mc_input_d))) {
  z <- mc_input_d[i, ]; c23 <- mc_f2_match(mc_d, mc_input_d$case_id, i)
  p <- f1_env$ml_definir_politica_control(tipo = z$policy, eta_base = 0.03,
                                         eta_min = z$eta_min, eta_max = z$eta_max)
  a <- f1_env$ml_clasificar_accion_control(
    evento_frontera = z$event, regimen = z$regime,
    eta_actual = z$eta_reference, politica = p)
  mc_f2_equal(c23$policy, z$policy, z$case_id, "policy")
  mc_f2_equal(c23$event, z$event, z$case_id, "event")
  mc_f2_equal(c23$action, a$accion, z$case_id, "action")
  mc_f2_equal(c23$eta_reference, z$eta_reference, z$case_id, "eta_reference")
  mc_f2_equal(c23$factor, a$factor, z$case_id, "factor")
  mc_f2_equal(c23$eta_proposed, a$eta_sugerida, z$case_id, "eta_proposed")
  mc_f2_pass("decision", z$case_id)
}

# 2. R online classification, including exact sequential override priority.
mc_fr <- mc_f2_read(mc_f2_out, "mc_f2_frontiers_c.csv")
mc_input_f <- mc_f2_read(mc_f2_cases, "02_frontiers_online.csv")
stopifnot(nrow(mc_fr) == nrow(mc_input_f), !anyDuplicated(mc_fr$case_id))
for (i in seq_len(nrow(mc_input_f))) {
  z <- mc_input_f[i, ]; c23 <- mc_f2_match(mc_fr, mc_input_f$case_id, i)
  conf <- f1_env$ml_definir_config_entrenamiento_adaptativo(
    tol_delta = z$delta_tolerance, tol_grad_alto = z$high_gradient_tolerance,
    tol_grad_bajo = z$low_gradient_tolerance,
    tol_vel_baja = z$low_velocity_tolerance)
  fr <- f1_env$ml_clasificar_frontera_en_linea(
    loss_actual = z$loss_current, loss_anterior = z$loss_previous,
    grad_norm = z$gradient_norm, velocidad_parametrica = z$parameter_velocity,
    config = conf)
  mc_f2_equal(c23$event, fr$evento_frontera, z$case_id, "event")
  mc_f2_equal(c23$regime, fr$regimen, z$case_id, "regime")
  mc_f2_equal(c23$severity, fr$severidad, z$case_id, "severity")
  if (is.na(z$loss_previous)) {
    stopifnot(c23$delta_available == 0L, is.na(c23$delta_loss))
  } else {
    mc_f2_equal(c23$delta_available, 1L, z$case_id, "delta_available")
    mc_f2_equal(c23$delta_loss, z$loss_current - z$loss_previous,
                z$case_id, "delta_loss")
  }
  mc_f2_pass("frontier", z$case_id)
}

# 3. Local and recursive proposals, NEVER a claim of applied updates.
mc_s <- mc_f2_read(mc_f2_out, "mc_f2_sequences_c.csv")
mc_input_s <- mc_f2_read(mc_f2_cases, "03_sequences.csv")
stopifnot(nrow(mc_s) == nrow(mc_input_s), !anyDuplicated(mc_s$case_id))
for (i in seq_len(nrow(mc_input_s))) {
  z <- mc_input_s[i, ]; c23 <- mc_f2_match(mc_s, mc_input_s$case_id, i)
  p <- f1_env$ml_definir_politica_control(tipo = z$policy, eta_base = z$eta_base)
  conf <- f1_env$ml_definir_config_entrenamiento_adaptativo(
    politica = p, modo_eta = z$mode)
  a <- f1_env$ml_calcular_eta_adaptativa(
    evento_frontera = z$event, regimen = "no_utilizado_por_funcion_R",
    eta_actual = z$eta_previous, config = conf)
  mc_f2_equal(c23$policy, z$policy, z$case_id, "policy")
  mc_f2_equal(c23$mode, z$mode, z$case_id, "mode")
  mc_f2_equal(c23$event, z$event, z$case_id, "event")
  mc_f2_equal(c23$action, a$accion, z$case_id, "action")
  mc_f2_equal(c23$eta_reference,
              if (z$mode == "local") z$eta_base else z$eta_previous,
              z$case_id, "eta_reference")
  mc_f2_equal(c23$factor, a$factor, z$case_id, "factor")
  mc_f2_equal(c23$eta_proposed, a$eta_sugerida, z$case_id, "eta_proposed")
  mc_f2_pass("sequence", z$case_id)
}

# 4. R scoring and Pareto: values computed over cohort, not from frozen ranks.
mc_r <- mc_f2_read(mc_f2_out, "mc_f2_rank_c.csv")
mc_input_r <- mc_f2_read(mc_f2_cases, "04_rank_indicators.csv")
stopifnot(nrow(mc_r) == nrow(mc_input_r), !anyDuplicated(mc_r$id_meta))
meta <- structure(list(indicadores = mc_input_r,
                       base_metricas = data.frame(loss_final = 1.0)),
                  class = c("ml_meta_control_adaptativo", "list"))
opt <- structure(list(indicadores = mc_input_r),
                 class = c("ml_optimizacion_meta_control", "list"))
meta_rank <- f1_env$ml_ranquear_meta_control(meta)
opt_rank <- f1_env$ml_ranquear_optimizacion_meta_control(opt)
pareto_rank <- f1_env$ml_detectar_pareto_optimizacion_meta(opt)
for (i in seq_len(nrow(mc_input_r))) {
  id <- mc_input_r$id_meta[i]
  row <- mc_r[match(id, mc_r$id_meta), , drop = FALSE]
  im <- match(id, meta_rank$id_meta)
  io <- match(id, opt_rank$id_meta)
  ip <- match(id, pareto_rank$id_meta)
  stopifnot(!anyNA(c(im, io, ip)))
  mc_f2_equal(row$score_meta, meta_rank$score_meta[im], id, "score_meta")
  mc_f2_equal(row$rank_meta, as.integer(im), id, "rank_meta")
  mc_f2_equal(row$score_opt, opt_rank$score_opt[io], id, "score_opt")
  mc_f2_equal(row$rank_opt, as.integer(io), id, "rank_opt")
  mc_f2_equal(row$pareto, pareto_rank$pareto[ip], id, "pareto")
  mc_f2_equal(row$improvement_vs_base, 1 - mc_input_r$loss_final[i],
              id, "improvement_vs_base")
  mc_f2_pass("ranking", id)
}

# 5. 18-row historical grid independently built by R.
mc_g <- mc_f2_read(mc_f2_out, "mc_f2_grid_c.csv")
grid <- f1_env$ml_crear_grilla_meta_control()
stopifnot(nrow(mc_g) == 18L, nrow(grid) == 18L)
for (i in seq_len(nrow(grid))) {
  for (col in setdiff(names(mc_g), "row_index")) {
    mc_f2_equal(mc_g[[col]][i], grid[[col]][i], paste0("GRID_", i), col)
  }
  mc_f2_equal(mc_g$row_index[i], as.integer(i), paste0("GRID_", i), "row_index")
  mc_f2_pass("grid", paste0("GRID_", i))
}

stopifnot(nrow(mc_f2_audit) == 104L, all(mc_f2_audit$status == "PASS"))
write.csv(mc_f2_audit, file.path(mc_f2_evidence, "08-paridad-r-c23.csv"),
          row.names = FALSE)
writeLines(capture.output(sessionInfo()),
           file.path(mc_f2_evidence, "07-sesion-r.txt"))
writeLines(c(
  "ML-MC-F2 independent R-C23 oracle PASS",
  "cases=104 (29 decisions, 10 frontiers, 42 eta steps, 5 arms, 18 grid)",
  "tolerance=atol=1e-12, rtol=1e-10",
  "R_source=original ML.DSNeuralRNAS/R functions",
  "C_source=public vmar_ml_mc_* C23 API",
  "scope=classification, proposed decisions, cohort ranking; no motor application",
  "M01-M05=observational semantics unchanged",
  paste0("r_source_dir=", f1_r_dir)
), file.path(mc_f2_evidence, "06-oraculo-r-c23.log"))

# Single descriptive plot: these are PROPOSED etas, not applied etas.
png(file.path(mc_f2_evidence, "09-secuencias-eta-propuesta.png"),
    width = 1500, height = 700, res = 140)
op <- par(mfrow = c(1, 2), mar = c(4.2, 4.2, 3, 1),
          oma = c(1, 0, 2, 0))
policies <- c("conservadora", "reactiva", "agresiva")
colors <- c("#087E8B", "#ED8B2C", "#8B48A6")
for (mode in c("local", "recursivo")) {
  plot(1:7, rep(NA_real_, 7), type = "n", xlim = c(1, 7),
       ylim = range(c(mc_s$eta_proposed, 0.0)) * c(0.95, 1.05),
       xlab = "Decisión propuesta k", ylab = "Tasa de aprendizaje η sugerida",
       main = paste("Modo", mode))
  graphics::grid()
  for (j in seq_along(policies)) {
    p <- policies[j]
    z <- mc_s[mc_s$policy == p & mc_s$mode == mode, ]
    ref <- mc_input_s[mc_input_s$policy == p & mc_input_s$mode == mode, ]
    lines(ref$k, z$eta_proposed, col = colors[j], lwd = 2.5)
    points(ref$k, ref$expected_eta, col = colors[j], pch = 16, cex = .75)
  }
  legend("topright", legend = policies, col = colors, lty = 1,
         pch = 16, cex = .78, bty = "n")
}
mtext("Puntos: oráculo R / líneas: C23 · tasa sugerida, NO aplicada",
      outer = TRUE, cex = 1.05)
par(op); dev.off()

cat("ML-MC-F2 R-C23 independent meta-control oracle PASS, checks=104\n")
cat("Origen R:", f1_r_dir, "\n")
cat("C23 meta-control: OBSERVAR / DECIDIR solamente; aplicar pendiente de F3\n")
cat("Evidencia:", mc_f2_evidence, "\n")
