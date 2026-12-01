# ML-MC-F4: original historical R policy + original G1.1-R Bellman reference
# + independent analytical gradients. NEVER calls any C23 shared library.
# Execute after the C23 cross-engine consumer from the root of vMAR.ML.

mc4_root <- getwd()
mc4_evidence <- file.path(mc4_root,"evidencia","ML_MC_F4")
dir.create(mc4_evidence,showWarnings=FALSE,recursive=TRUE)
mc4_bank_file <- file.path(mc4_root,"ML_MC_F4","cases",
                           "01_contextos_pareados.csv")
mc4_out <- file.path(mc4_root,"build",paste0(
  "mc_f4_",c("states","receipts","metrics","evaluation"),"_c.csv"))
stopifnot(file.exists(mc4_bank_file), all(file.exists(mc4_out)))

# Source the ORIGINAL historical controls and their frozen F1 bank.
invisible(capture.output(source(
  file.path(mc4_root,"ML_MC_F1","reference","run_in_RStudio_MC_F1.R"),
  local=TRUE,encoding="UTF-8")))
stopifnot(exists("f1_env"),is.environment(f1_env))

# The original independent R Bellman functions live in the separate RL
# consumer repository, not a C23 export or a C-generated expected fixture.
mc4_rl_file <- file.path(dirname(mc4_root),"vMAR.MLP.RL",
                        "g11r_examples","R","rl.R")
stopifnot(file.exists(mc4_rl_file))
mc4_rl_env <- new.env(parent=globalenv())
source(mc4_rl_file,local=mc4_rl_env,encoding="UTF-8")

mc4_csv <- function(p) read.csv(p,stringsAsFactors=FALSE,
                                na.strings=c("","NA"),check.names=FALSE)
mc4_bank <- mc4_csv(mc4_bank_file)
mc4_states_c <- mc4_csv(mc4_out[1])
mc4_receipts_c <- mc4_csv(mc4_out[2])
mc4_metrics_c <- mc4_csv(mc4_out[3])
mc4_eval_c <- mc4_csv(mc4_out[4])
stopifnot(nrow(mc4_bank)==3L,nrow(mc4_states_c)==300L,
          nrow(mc4_receipts_c)==288L,nrow(mc4_metrics_c)==288L,
          nrow(mc4_eval_c)==6L)

mc4_x <- c(-1,0,1)
mc4_y <- c(-0.6,0.2,1)
mc4_t_obs <- matrix(c(-1,0,0.5,1),ncol=1)
mc4_t_next <- matrix(c(-0.5,1,NA_real_,0.25),ncol=1)
mc4_t_action <- c(1L,2L,1L,2L) # original R convention: one-based
mc4_transition <- mc4_rl_env$g11r_rl_transitions(
  observation=mc4_t_obs,action=mc4_t_action,
  reward=c(0.2,0.7,-0.6,1.0),next_observation=mc4_t_next,
  terminated=c(FALSE,FALSE,TRUE,FALSE),
  truncated=c(FALSE,FALSE,FALSE,TRUE))

mc4_predict <- function(theta,x) {
  # Native 1 -> 2 MLP lays out parameters as w0,w1,b0,b1.
  cbind(theta[1]*x+theta[3],theta[2]*x+theta[4])
}
mc4_measure <- function(engine,theta,frozen_target=NULL) {
  if(engine=="supervised_mlp") {
    residual <- theta[1]*mc4_x+theta[2]-mc4_y
    gradient <- c(2*mean(residual*mc4_x),2*mean(residual))
    return(list(loss=mean(residual^2),grad=gradient,
                norm=sqrt(sum(gradient^2)),td_rmse=NA_real_))
  }
  current <- mc4_predict(theta,mc4_t_obs[,1])
  next_q <- matrix(0,4,2)
  rows <- which(!mc4_transition$terminated)
  next_q[rows,] <- mc4_predict(frozen_target,mc4_t_next[rows,1])
  # Historical R Bellman and full-target functions are actually executed.
  bellman <- mc4_rl_env$g11r_rl_bellman_targets(
    mc4_transition,next_q,gamma=0.9)
  full <- mc4_rl_env$g11r_rl_mlp_targets(
    mc4_transition,current,bellman)
  residual <- current-full
  gradient <- c(
    mean(residual[,1]*mc4_t_obs[,1]),
    mean(residual[,2]*mc4_t_obs[,1]),
    mean(residual[,1]),
    mean(residual[,2])
  )
  td_errors <- current[cbind(1:4,mc4_t_action)]-bellman
  list(loss=mean(residual^2),grad=gradient,
       norm=sqrt(sum(gradient^2)),
       td_rmse=sqrt(mean(td_errors^2)))
}
mc4_policy <- f1_env$ml_definir_politica_control(
  tipo="reactiva",eta_base=0.03,eta_min=1e-5,eta_max=0.1)
mc4_cfg <- f1_env$ml_definir_config_entrenamiento_adaptativo(
  politica=mc4_policy,modo_eta="recursivo")

mc4_states_r <- list()
mc4_receipts_r <- list()
mc4_metrics_r <- list()
mc4_eval_r <- list()
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  for(i in seq_len(nrow(mc4_bank))) {
    spec <- mc4_bank[i,]
    final <- list()
    for(arm in c("fija_003","reactiva_recursiva")) {
      theta <- if(engine=="supervised_mlp")
        c(spec$supervised_w,spec$supervised_b) else
        c(spec$rl_w0,spec$rl_w1,spec$rl_b0,spec$rl_b1)
      frozen <- if(engine=="frozen_bellman_rl") theta else NULL
      obs <- mc4_measure(engine,theta,frozen)
      initial_loss <- obs$loss
      initial_grad <- obs$norm
      stopifnot(initial_loss>0,initial_grad>0)
      previous_loss <- NA_real_
      previous_velocity <- 0
      previous_eta <- 0.03
      high_count <- 0L
      min_eta_count <- 0L
      mc4_states_r[[length(mc4_states_r)+1L]] <- data.frame(
        engine=engine,seed=spec$seed,arm=arm,k=0L,loss=obs$loss,
        grad_norm=obs$norm,loss_ratio=1.0,grad_ratio=1.0,
        eta_applied=NA_real_,theta0=theta[1],theta1=theta[2],
        theta2=if(length(theta)==4) theta[3] else NA_real_,
        theta3=if(length(theta)==4) theta[4] else NA_real_,
        td_rmse=obs$td_rmse,learning_time=0.0)
      for(k in seq_len(24L)) {
        frontier <- f1_env$ml_clasificar_frontera_en_linea(
          loss_actual=obs$loss,loss_anterior=previous_loss,
          grad_norm=obs$norm,velocidad_parametrica=previous_velocity,
          config=mc4_cfg)
        if(frontier$evento_frontera=="frontera_gradiente_alto")
          high_count <- high_count+1L
        if(arm=="fija_003") {
          eta <- 0.03
          action <- "mantener_eta_fija"
        } else {
          decision <- f1_env$ml_calcular_eta_adaptativa(
            evento_frontera=frontier$evento_frontera,
            regimen=frontier$regimen,eta_actual=previous_eta,
            config=mc4_cfg)
          eta <- as.numeric(decision$eta_sugerida)
          action <- as.character(decision$accion)
          if(eta<=1e-5+1e-14)min_eta_count <- min_eta_count+1L
        }
        before <- theta
        old <- obs
        # Both actual C23 engines accept a 1.0 Euler step in this bank.
        # RL differentiates the frozen full-target MSE; Bellman targets are
        # re-evaluated after the update for the next observational state.
        theta <- theta-eta*old$grad
        obs <- mc4_measure(engine,theta,frozen)
        displacement <- sqrt(sum((theta-before)^2))
        norm_before <- sqrt(sum(before^2))
        norm_after <- sqrt(sum(theta^2))
        mc4_receipts_r[[length(mc4_receipts_r)+1L]] <- data.frame(
          engine=engine,seed=spec$seed,arm=arm,k=k,
          event=as.character(frontier$evento_frontera),
          regime=as.character(frontier$regimen),action=action,
          eta_proposed=eta,eta_applied=eta,accepted=1L,
          loss_before=old$loss,loss_after=obs$loss,
          grad_before=old$norm,grad_after=obs$norm,
          theta_displacement=displacement,
          theta_norm_before=norm_before,theta_norm_after=norm_after,
          effective_step=1.0,
          field_evaluations=if(engine=="supervised_mlp")1L else 0L,
          td_rmse_before=old$td_rmse,td_rmse_after=obs$td_rmse,
          field_evaluations_known=as.integer(engine=="supervised_mlp"))
        mc4_states_r[[length(mc4_states_r)+1L]] <- data.frame(
          engine=engine,seed=spec$seed,arm=arm,k=k,loss=obs$loss,
          grad_norm=obs$norm,loss_ratio=obs$loss/initial_loss,
          grad_ratio=obs$norm/initial_grad,eta_applied=eta,
          theta0=theta[1],theta1=theta[2],
          theta2=if(length(theta)==4)theta[3] else NA_real_,
          theta3=if(length(theta)==4)theta[4] else NA_real_,
          td_rmse=obs$td_rmse,learning_time=as.numeric(k))
        mc4_metrics_r[[length(mc4_metrics_r)+1L]] <- data.frame(
          engine=engine,seed=spec$seed,arm=arm,k=k,
          delta_loss=obs$loss-old$loss,theta_displacement=displacement,
          energy_proxy=obs$loss+0.1*obs$norm^2)
        previous_loss <- old$loss
        previous_velocity <- displacement
        previous_eta <- eta
      }
      final[[arm]] <- list(loss=obs$loss,initial=initial_loss,
                           high=high_count,atmin=min_eta_count,
                           lasteta=previous_eta)
    }
    baseline <- final[["fija_003"]]
    adaptive <- final[["reactiva_recursiva"]]
    delta <- baseline$loss-adaptive$loss
    mc4_eval_r[[length(mc4_eval_r)+1L]] <- data.frame(
      engine=engine,seed=spec$seed,comparable=1L,
      baseline_final=baseline$loss,adaptive_final=adaptive$loss,
      difference=delta,relative=delta/abs(baseline$loss),
      baseline_loss_ratio=baseline$loss/baseline$initial,
      adaptive_loss_ratio=adaptive$loss/adaptive$initial,
      baseline_high_gradient=baseline$high,
      adaptive_high_gradient=adaptive$high,
      adaptive_eta_at_min=adaptive$atmin,
      baseline_eta_last=baseline$lasteta,
      adaptive_eta_last=adaptive$lasteta,equivalence_tested=0L)
  }
}
mc4_states_r <- do.call(rbind,mc4_states_r)
mc4_receipts_r <- do.call(rbind,mc4_receipts_r)
mc4_metrics_r <- do.call(rbind,mc4_metrics_r)
mc4_eval_r <- do.call(rbind,mc4_eval_r)

mc4_equal <- function(a,b,reference,field,atol=1e-11,rtol=1e-10) {
  stopifnot(length(a)==1L,length(b)==1L)
  if(is.na(a)&&is.na(b))return(invisible(TRUE))
  if(is.numeric(a)&&is.numeric(b)) {
    if(!is.finite(a)||!is.finite(b)||
       abs(a-b)>atol+rtol*max(abs(a),abs(b)))
      stop("ML-MC-F4 mismatch ",reference," / ",field,
           ": C23=",a," R=",b,call.=FALSE)
  } else if(!identical(as.character(a),as.character(b))) {
    stop("ML-MC-F4 mismatch ",reference," / ",field,
         ": C23=",a," R=",b,call.=FALSE)
  }
  invisible(TRUE)
}
mc4_compare <- function(c,r,section,keys) {
  stopifnot(identical(names(c),names(r)),nrow(c)==nrow(r))
  kc <- do.call(paste,c(c[keys],sep="|"))
  kr <- do.call(paste,c(r[keys],sep="|"))
  stopifnot(!anyDuplicated(kc),!anyDuplicated(kr),setequal(kc,kr))
  idx <- match(kr,kc)
  for(i in seq_len(nrow(r))) {
    for(field in names(r))
      mc4_equal(c[[field]][idx[i]],r[[field]][i],kr[i],field)
  }
  data.frame(section=section,key=kr,status="PASS")
}
mc4_parity <- rbind(
  mc4_compare(mc4_states_c,mc4_states_r,"state",c("engine","seed","arm","k")),
  mc4_compare(mc4_receipts_c,mc4_receipts_r,"receipt",c("engine","seed","arm","k")),
  mc4_compare(mc4_metrics_c,mc4_metrics_r,"metrics",c("engine","seed","arm","k")),
  mc4_compare(mc4_eval_c,mc4_eval_r,"paired",c("engine","seed")))
stopifnot(nrow(mc4_parity)==882L)

# F3 is a strict regression fixture: the new supervised MLP subset must
# preserve the three frozen F3 within-engine results when that bank exists.
mc4_prior_f3 <- file.path(mc4_root,"build","mc_f3_evaluation_c.csv")
if(file.exists(mc4_prior_f3)) {
  prior <- mc4_csv(mc4_prior_f3)
  sup <- mc4_eval_r[mc4_eval_r$engine=="supervised_mlp",]
  for(i in seq_len(nrow(sup))) {
    j <- match(sup$seed[i],prior$seed)
    stopifnot(!is.na(j))
    mc4_equal(prior$baseline_final[j],sup$baseline_final[i],
              sup$seed[i],"F3 baseline regression")
    mc4_equal(prior$adaptive_final[j],sup$adaptive_final[i],
              sup$seed[i],"F3 adaptive regression")
  }
}

write.csv(mc4_parity,file.path(mc4_evidence,"08-paridad-r-c23.csv"),
          row.names=FALSE)
writeLines(capture.output(sessionInfo()),
           file.path(mc4_evidence,"07-sesion-r.txt"))
writeLines(c(
  "ML-MC-F4 independent R-C23 cross-context oracle PASS",
  "states=300 receipts=288 M02=288 M05_pairs=6 parity_records=882",
  "engines=supervised_mlp,frozen_bellman_rl",
  "R_source=historical ML.DSNeuralRNAS meta-control + G1.1-R RL",
  "R_math=independent analytic identity-MLP gradient and Euler",
  "RL_target=constant, RL_loss=frozen-full-target-MSE, TD_RMSE=not_gradient",
  "C23_R_parity=within each engine; cross-engine absolute losses NOT COMPARABLE",
  "atol=1e-11 rtol=1e-10 equivalence_statistics=NOT_TESTED",
  paste0("R_policy_dir=",f1_r_dir),paste0("R_Bellman_source=",mc4_rl_file)
),file.path(mc4_evidence,"06-oraculo-r-c23.log"))

# Visualization is supplementary: C23 data determine what is plotted.
png(file.path(mc4_evidence,"09-comparacion-dinamicas.png"),
    width=1600,height=1050,res=160)
old_par <- par(mfrow=c(2,2),mar=c(4,4,3,1),oma=c(1,0,2,0))
pal <- c(fija_003="#087E8B",reactiva_recursiva="#E17C2F")
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  d <- mc4_states_r[mc4_states_r$engine==engine,]
  plot(0:24,rep(NA_real_,25),type="n",ylim=range(d$loss_ratio),
       xlab="Actualización confirmada k",ylab="Pérdida / pérdida inicial",
       main=paste("Trayectorias relativas:",engine))
  graphics::grid()
  for(seed in mc4_bank$seed) for(arm in names(pal)) {
    z <- d[d$seed==seed & d$arm==arm,]
    lines(z$k,z$loss_ratio,col=pal[arm],lwd=1.7,
          lty=match(seed,mc4_bank$seed))
  }
  legend("topright",legend=c("Fija","Adaptativa","Semillas: línea 1,2,3"),
         col=c(pal,"black"),lty=c(1,1,3),lwd=c(2,2,1),cex=.72,bty="n")
}
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  z <- mc4_states_r[mc4_states_r$engine==engine &
                    mc4_states_r$seed==21 & mc4_states_r$k>0,]
  plot(1:24,rep(NA_real_,24),type="n",ylim=range(z$eta_applied),
       xlab="Actualización confirmada k",ylab="Tasa realmente aplicada",
       main=paste("Tasa aplicada:",engine,"· semilla 21"))
  graphics::grid()
  for(arm in names(pal)) {
    a <- z[z$arm==arm,]
    lines(a$k,a$eta_applied,col=pal[arm],lwd=2)
  }
}
mtext("vMAR.ML F4 · Dos objetivos matemáticos, una misma política histórica",
      outer=TRUE,cex=1.04)
par(old_par);dev.off()

cat("ML-MC-F4 independent R-C23 cross-context oracle PASS:",
    "states=300 receipts=288 M02=288 pairs=6\n")
print(mc4_eval_r[,c("engine","seed","baseline_final","adaptive_final",
                     "difference","adaptive_eta_last")],row.names=FALSE)
cat("Evidencia:",mc4_evidence,"\n")
