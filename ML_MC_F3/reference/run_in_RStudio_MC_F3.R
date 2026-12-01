# ML-MC-F3: independent R mathematical oracle for REAL vMAR.MLP M0 C23 steps.
# Use after CLion runner; vMAR.MLP and vMAR.ML may remain sibling folders.
# No C-generated expectation is used in the R reference calculation.

mc3_root <- getwd()
mc3_bank_file <- file.path(mc3_root, "ML_MC_F3", "cases",
                           "01_paired_initial_conditions.csv")
mc3_evidence <- file.path(mc3_root, "evidencia", "ML_MC_F3")
dir.create(mc3_evidence, recursive = TRUE, showWarnings = FALSE)
mc3_output_files <- file.path(mc3_root, "build",
                              c("mc_f3_states_c.csv", "mc_f3_receipts_c.csv",
                                "mc_f3_evaluation_c.csv"))
stopifnot(file.exists(mc3_bank_file), all(file.exists(mc3_output_files)))

# Original historical R control functions, independently checked since F1.
invisible(capture.output(source(
  file.path(mc3_root, "ML_MC_F1", "reference", "run_in_RStudio_MC_F1.R"),
  local = TRUE, encoding = "UTF-8"
)))
stopifnot(exists("f1_env"), is.environment(f1_env))

mc3_read <- function(path) read.csv(path, stringsAsFactors = FALSE,
                                    na.strings = c("", "NA"),
                                    check.names = FALSE)
mc3_bank <- mc3_read(mc3_bank_file)
mc3_states_c <- mc3_read(mc3_output_files[1])
mc3_receipts_c <- mc3_read(mc3_output_files[2])
mc3_eval_c <- mc3_read(mc3_output_files[3])
stopifnot(nrow(mc3_bank) == 3L, nrow(mc3_states_c) == 150L,
          nrow(mc3_receipts_c) == 144L, nrow(mc3_eval_c) == 3L)

# Analytic independent reference for the same vMAR.MLP 1x1 identity/MSE model.
# The native M0 Euler step is theta[k+1] = theta[k] - eta[k] * grad_MSE(theta[k]).
# This is NOT a claim of full parity with the historical R neural trainer.
mc3_x <- c(-1, 0, 1)
mc3_y <- c(-.6, .2, 1)
mc3_measure <- function(theta) {
  residual <- theta[1] * mc3_x + theta[2] - mc3_y
  gradient <- c(2 * mean(residual * mc3_x), 2 * mean(residual))
  list(loss = mean(residual^2), gradient = gradient,
       norm = sqrt(sum(gradient^2)))
}
mc3_policy <- f1_env$ml_definir_politica_control(
  tipo = "reactiva", eta_base = .03, eta_min = 1e-5, eta_max = .1)
mc3_cfg <- f1_env$ml_definir_config_entrenamiento_adaptativo(
  politica = mc3_policy, modo_eta = "recursivo")
mc3_equal <- function(c23, r, key, field, atol = 1e-11, rtol = 1e-10) {
  if (length(c23) != 1L || length(r) != 1L) {
    stop("ML-MC-F3: vector en ", key, " / ", field)
  }
  if (is.na(c23) && is.na(r)) return(invisible(TRUE))
  if (is.numeric(c23) && is.numeric(r)) {
    if (!is.finite(c23) || !is.finite(r) ||
        abs(c23-r) > atol + rtol*max(abs(c23), abs(r))) {
      stop("ML-MC-F3: diferencia ", key, " / ", field,
           ": C23=", c23, " R=", r, call. = FALSE)
    }
  } else if (!identical(as.character(c23), as.character(r))) {
    stop("ML-MC-F3: diferencia ", key, " / ", field,
         ": C23=", c23, " R=", r, call. = FALSE)
  }
  invisible(TRUE)
}

mc3_states_r <- list()
mc3_receipts_r <- list()
mc3_evals_r <- list()
for (i in seq_len(nrow(mc3_bank))) {
  spec <- mc3_bank[i, ]
  finals <- list()
  for (arm in c("fija_003", "adapt_reactiva_recursiva")) {
    theta <- c(spec$initial_w, spec$initial_b)
    obs <- mc3_measure(theta)
    previous_loss <- NA_real_
    previous_velocity <- 0.0
    previous_eta <- .03
    mc3_states_r[[length(mc3_states_r)+1L]] <- data.frame(
      seed=spec$seed, arm=arm, k=0, loss=obs$loss,
      grad_norm=obs$norm, theta_w=theta[1], theta_b=theta[2],
      eta_applied=NA_real_, learning_time=0.0)

    for (k in seq_len(24L)) {
      fr <- f1_env$ml_clasificar_frontera_en_linea(
        loss_actual = obs$loss, loss_anterior = previous_loss,
        grad_norm = obs$norm, velocidad_parametrica = previous_velocity,
        config = mc3_cfg)
      if (arm == "fija_003") {
        eta_proposed <- .03
        action <- "mantener_eta_fija"
      } else {
        decision <- f1_env$ml_calcular_eta_adaptativa(
          evento_frontera = fr$evento_frontera, regimen = fr$regimen,
          eta_actual = previous_eta, config = mc3_cfg)
        eta_proposed <- as.numeric(decision$eta_sugerida)
        action <- as.character(decision$accion)
      }
      theta_before <- theta
      old <- obs
      theta <- theta_before - eta_proposed * old$gradient
      obs <- mc3_measure(theta)
      velocity <- sqrt(sum((theta - theta_before)^2))
      mc3_receipts_r[[length(mc3_receipts_r)+1L]] <- data.frame(
        seed=spec$seed, arm=arm, k=k,
        event=as.character(fr$evento_frontera), action=action,
        eta_proposed=eta_proposed, eta_applied=eta_proposed, accepted=1L,
        loss_before=old$loss, loss_after=obs$loss,
        grad_before=old$norm, grad_after=obs$norm,
        theta_w_before=theta_before[1], theta_b_before=theta_before[2],
        theta_w_after=theta[1], theta_b_after=theta[2],
        theta_displacement=velocity, effective_step=1.0,
        field_evaluations=1L)
      mc3_states_r[[length(mc3_states_r)+1L]] <- data.frame(
        seed=spec$seed, arm=arm, k=k, loss=obs$loss,
        grad_norm=obs$norm, theta_w=theta[1], theta_b=theta[2],
        eta_applied=eta_proposed, learning_time=as.numeric(k))
      previous_loss <- old$loss
      previous_velocity <- velocity
      previous_eta <- eta_proposed
    }
    finals[[arm]] <- obs$loss
  }
  lb <- finals[["fija_003"]]
  la <- finals[["adapt_reactiva_recursiva"]]
  mc3_evals_r[[length(mc3_evals_r)+1L]] <- data.frame(
    seed=spec$seed, comparable=1L, baseline_final=lb, adaptive_final=la,
    difference=lb-la, relative=(lb-la)/abs(lb),
    equivalence_tested=0L, baseline_updates=24L, adaptive_updates=24L)
}
mc3_state_r <- do.call(rbind, mc3_states_r)
mc3_receipt_r <- do.call(rbind, mc3_receipts_r)
mc3_eval_r <- do.call(rbind, mc3_evals_r)

mc3_parity <- data.frame(section=character(), key=character(),
                         status=character(), stringsAsFactors=FALSE)
mc3_compare <- function(c23, r, section, keys) {
  stopifnot(identical(names(c23), names(r)))
  key_c <- do.call(paste, c(c23[keys], sep="|"))
  key_r <- do.call(paste, c(r[keys], sep="|"))
  stopifnot(!anyDuplicated(key_c), !anyDuplicated(key_r),
            length(key_c) == length(key_r), setequal(key_c,key_r))
  idx <- match(key_r, key_c)
  for (i in seq_len(nrow(r))) {
    for (nm in names(r)) mc3_equal(c23[[nm]][idx[i]], r[[nm]][i], key_r[i], nm)
  }
  data.frame(section=section, key=key_r, status="PASS")
}
mc3_parity <- rbind(mc3_parity,
  mc3_compare(mc3_states_c, mc3_state_r, "state", c("seed", "arm", "k")),
  mc3_compare(mc3_receipts_c, mc3_receipt_r, "receipt", c("seed","arm","k")),
  mc3_compare(mc3_eval_c, mc3_eval_r, "evaluation", c("seed")))
stopifnot(nrow(mc3_parity) == 297L)
write.csv(mc3_parity, file.path(mc3_evidence, "08-paridad-r-c23.csv"),
          row.names=FALSE)
writeLines(capture.output(sessionInfo()), file.path(mc3_evidence, "07-sesion-r.txt"))
writeLines(c(
  "ML-MC-F3 R-C23 independent applied-motor oracle PASS",
  "native_engine=vMAR.MLP C23 M0; original integrator=vMAR Euler",
  "R_reference=independent analytic MSE gradient + original ML.DSNeuralRNAS policy",
  "states=150 receipts=144 paired_evaluations=3 total=297",
  "atol=1e-11 rtol=1e-10",
  "interpretation=verified applied learning dynamics for 1x1 identity MSE only",
  "M05=strict_paired_final_loss_v1, descriptive; equivalence NOT TESTED",
  paste0("r_policy_source=", f1_r_dir)
), file.path(mc3_evidence, "06-oraculo-r-c23.log"))

# Display the observed learning differences without selecting a winner post hoc.
png(file.path(mc3_evidence, "09-dinamica-real-meta-control.png"),
    width=1500, height=930, res=150)
op <- par(mfrow=c(2,2), mar=c(4,4,3,1), oma=c(1,0,2,0))
colors <- c(fija_003="#087E8B", adapt_reactiva_recursiva="#E17C2F")
for (seed in mc3_bank$seed) {
  rows <- mc3_state_r[mc3_state_r$seed==seed,]
  plot(0:24, rep(NA_real_,25), type="n",
       xlab="Actualización confirmada k", ylab="MSE",
       ylim=range(rows$loss), main=paste("Pérdida observada · semilla", seed))
  graphics::grid()
  for (arm in names(colors)) {
    z <- rows[rows$arm==arm,]
    lines(z$k,z$loss,col=colors[arm],lwd=2.5)
  }
  legend("topright", c("Fija η=0.03","Reactiva recursiva"),
         col=colors, lwd=2, bty="n", cex=.78)
}
z <- mc3_state_r[mc3_state_r$seed==21 & mc3_state_r$k>0, ]
plot(1:24,rep(NA_real_,24),type="n",ylim=range(z$eta_applied),
     xlab="Actualización confirmada k",ylab="η aplicada por motor",
     main="Tasa realmente aplicada · semilla 21")
graphics::grid()
for (arm in names(colors)) {
  a <- z[z$arm==arm,]
  lines(a$k,a$eta_applied,col=colors[arm],lwd=2.5)
}
legend("topright",c("Fija","Adaptativa"),col=colors,lwd=2,bty="n",cex=.8)
mtext("Motor C23 real · decisiones adaptativas auditadas · sin inferencia causal",
      outer=TRUE,cex=1.08)
par(op);dev.off()
cat("ML-MC-F3 independent R-C23 applied-motor oracle PASS:",
    "states=150, receipts=144, pairs=3\n")
cat("Diferencia M05 = pérdida fija - pérdida adaptativa:\n")
print(mc3_eval_r[,c("seed","baseline_final","adaptive_final","difference")],
      row.names=FALSE)
cat("Evidencia:",mc3_evidence,"\n")
