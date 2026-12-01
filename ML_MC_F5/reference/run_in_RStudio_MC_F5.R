# ML-MC-F5: independent R reconstruction of two engines, three exogenously
# changing mathematical objectives and the ORIGINAL historical R policy.
# NEVER loads a C23 library, expected fixture or C-generated decisions.

mc5_root <- getwd()
mc5_evidence <- file.path(mc5_root,"evidencia","ML_MC_F5")
dir.create(mc5_evidence,showWarnings=FALSE,recursive=TRUE)
mc5_bank_file <- file.path(mc5_root,"ML_MC_F5","cases",
                           "02_semillas_pareadas.csv")
mc5_protocol_file <- file.path(mc5_root,"ML_MC_F5","cases",
                              "01_protocolos_dinamicos.csv")
mc5_out <- file.path(mc5_root,"build",paste0(
  "mc_f5_",c("states","receipts","metrics","evaluation"),"_c.csv"))
stopifnot(file.exists(mc5_bank_file),file.exists(mc5_protocol_file),
          all(file.exists(mc5_out)))

# Source the ORIGINAL historical controls and their frozen F1 bank.
invisible(capture.output(source(
  file.path(mc5_root,"ML_MC_F1","reference","run_in_RStudio_MC_F1.R"),
  local=TRUE,encoding="UTF-8")))
stopifnot(exists("f1_env"),is.environment(f1_env))

# The original independent R Bellman functions live in the separate RL
# consumer repository, not a C23 export or a C-generated expected fixture.
mc5_rl_file <- file.path(dirname(mc5_root),"vMAR.MLP.RL",
                        "g11r_examples","R","rl.R")
stopifnot(file.exists(mc5_rl_file))
mc5_rl_env <- new.env(parent=globalenv())
source(mc5_rl_file,local=mc5_rl_env,encoding="UTF-8")

mc5_csv <- function(p) read.csv(p,stringsAsFactors=FALSE,
                                na.strings=c("","NA"),check.names=FALSE)
mc5_bank <- mc5_csv(mc5_bank_file)
mc5_protocols <- mc5_csv(mc5_protocol_file)
stopifnot(identical(mc5_protocols$protocol,c("regular","periodic","switch")),
          identical(as.integer(mc5_protocols$period),c(0L,3L,0L)),
          isTRUE(all.equal(mc5_protocols$amplitude,c(0,0.35,0.70))),
          identical(as.integer(mc5_protocols$change_at),c(0L,0L,13L)))
mc5_phase <- function(p,k) {
  if(p$protocol=="regular")return(0)
  if(p$protocol=="periodic") {
    block <- floor((max(k,1)-1)/p$period)
    return(if(block%%2==0) p$amplitude else -p$amplitude)
  }
  if(k>=p$change_at)p$amplitude else 0
}
mc5_states_c <- mc5_csv(mc5_out[1])
mc5_receipts_c <- mc5_csv(mc5_out[2])
mc5_metrics_c <- mc5_csv(mc5_out[3])
mc5_eval_c <- mc5_csv(mc5_out[4])
stopifnot(nrow(mc5_bank)==3L,nrow(mc5_protocols)==3L,
          nrow(mc5_states_c)==900L,nrow(mc5_receipts_c)==864L,
          nrow(mc5_metrics_c)==864L,nrow(mc5_eval_c)==18L)

mc5_x <- c(-1,0,1)
mc5_y <- c(-0.6,0.2,1)
mc5_t_obs <- matrix(c(-1,0,0.5,1),ncol=1)
mc5_t_next <- matrix(c(-0.5,1,NA_real_,0.25),ncol=1)
mc5_t_action <- c(1L,2L,1L,2L) # original R convention: one-based
mc5_transition <- mc5_rl_env$g11r_rl_transitions(
  observation=mc5_t_obs,action=mc5_t_action,
  reward=c(0.2,0.7,-0.6,1.0),next_observation=mc5_t_next,
  terminated=c(FALSE,FALSE,TRUE,FALSE),
  truncated=c(FALSE,FALSE,FALSE,TRUE))

mc5_predict <- function(theta,x) {
  # Native 1 -> 2 MLP lays out parameters as w0,w1,b0,b1.
  cbind(theta[1]*x+theta[3],theta[2]*x+theta[4])
}
mc5_measure <- function(engine,theta,frozen_target=NULL,shift=0) {
  if(engine=="supervised_mlp") {
    residual <- theta[1]*mc5_x+theta[2]-(mc5_y+shift)
    gradient <- c(2*mean(residual*mc5_x),2*mean(residual))
    return(list(loss=mean(residual^2),grad=gradient,
                norm=sqrt(sum(gradient^2)),td_rmse=NA_real_))
  }
  current <- mc5_predict(theta,mc5_t_obs[,1])
  next_q <- matrix(0,4,2)
  transitions <- mc5_transition
  transitions$reward <- mc5_transition$reward+shift
  rows <- which(!transitions$terminated)
  next_q[rows,] <- mc5_predict(frozen_target,mc5_t_next[rows,1])
  # Historical R Bellman and full-target functions are actually executed.
  bellman <- mc5_rl_env$g11r_rl_bellman_targets(
    transitions,next_q,gamma=0.9)
  full <- mc5_rl_env$g11r_rl_mlp_targets(
    transitions,current,bellman)
  residual <- current-full
  gradient <- c(
    mean(residual[,1]*mc5_t_obs[,1]),
    mean(residual[,2]*mc5_t_obs[,1]),
    mean(residual[,1]),
    mean(residual[,2])
  )
  td_errors <- current[cbind(1:4,mc5_t_action)]-bellman
  list(loss=mean(residual^2),grad=gradient,
       norm=sqrt(sum(gradient^2)),
       td_rmse=sqrt(mean(td_errors^2)))
}
mc5_policy <- f1_env$ml_definir_politica_control(
  tipo="reactiva",eta_base=0.03,eta_min=1e-5,eta_max=0.1)
mc5_cfg <- f1_env$ml_definir_config_entrenamiento_adaptativo(
  politica=mc5_policy,modo_eta="recursivo")

mc5_states_r <- list()
mc5_receipts_r <- list()
mc5_metrics_r <- list()
mc5_eval_r <- list()
for(ip in seq_len(nrow(mc5_protocols))) {
  protocol <- mc5_protocols[ip,]
  for(engine in c("supervised_mlp","frozen_bellman_rl")) {
    for(i in seq_len(nrow(mc5_bank))) {
      spec <- mc5_bank[i,]
      final <- list()
      for(arm in c("fija_003","reactiva_recursiva")) {
        theta <- if(engine=="supervised_mlp")
          c(spec$supervised_w,spec$supervised_b) else
          c(spec$rl_w0,spec$rl_w1,spec$rl_b0,spec$rl_b1)
        frozen <- if(engine=="frozen_bellman_rl") theta else NULL
        phase <- mc5_phase(protocol,1)
        obs <- mc5_measure(engine,theta,frozen,phase)
        initial_loss <- obs$loss
        initial_grad <- obs$norm
        nominal_initial <- mc5_measure(engine,theta,frozen,0)$loss
        stopifnot(initial_loss>0,initial_grad>0)
        previous_loss <- NA_real_
        previous_velocity <- 0
        previous_eta <- 0.03
        high_count <- 0L
        min_eta_count <- 0L
        regression_count <- 0L
        mc5_states_r[[length(mc5_states_r)+1L]] <- data.frame(
          protocol=protocol$protocol,engine=engine,seed=spec$seed,
          arm=arm,k=0L,loss=obs$loss,grad_norm=obs$norm,
          loss_ratio=1.0,grad_ratio=1.0,eta_applied=NA_real_,
          theta0=theta[1],theta1=theta[2],
          theta2=if(length(theta)==4)theta[3] else NA_real_,
          theta3=if(length(theta)==4)theta[4] else NA_real_,
          td_rmse=obs$td_rmse,learning_time=0,
          phase_offset=phase,nominal_probe=nominal_initial)
        for(k in seq_len(24L)) {
          # The current objective is known before the decision. An external
          # change is NOT the loss change produced by a learning update.
          previous_post <- obs$loss
          phase <- mc5_phase(protocol,k)
          obs <- mc5_measure(engine,theta,frozen,phase)
          external_jump <- obs$loss-previous_post
          frontier <- f1_env$ml_clasificar_frontera_en_linea(
            loss_actual=obs$loss,loss_anterior=previous_loss,
            grad_norm=obs$norm,velocidad_parametrica=previous_velocity,
            config=mc5_cfg)
          if(frontier$evento_frontera=="frontera_gradiente_alto")
            high_count <- high_count+1L
          if(frontier$evento_frontera=="frontera_retroceso")
            regression_count <- regression_count+1L
          if(arm=="fija_003") {
            eta <- 0.03
            action <- "mantener_eta_fija"
          } else {
            decision <- f1_env$ml_calcular_eta_adaptativa(
              evento_frontera=frontier$evento_frontera,
              regimen=frontier$regimen,eta_actual=previous_eta,
              config=mc5_cfg)
            eta <- as.numeric(decision$eta_sugerida)
            action <- as.character(decision$accion)
            if(eta<=1e-5+1e-14)min_eta_count <- min_eta_count+1L
          }
          before <- theta
          old <- obs
          # Independent R analytic gradient and Euler; the real C23 step
          # is executed by the F5 consumer and verified field by field.
          theta <- theta-eta*old$grad
          obs <- mc5_measure(engine,theta,frozen,phase)
          displacement <- sqrt(sum((theta-before)^2))
          norm_before <- sqrt(sum(before^2))
          norm_after <- sqrt(sum(theta^2))
          mc5_receipts_r[[length(mc5_receipts_r)+1L]] <- data.frame(
            protocol=protocol$protocol,engine=engine,seed=spec$seed,
            arm=arm,k=k,event=as.character(frontier$evento_frontera),
            regime=as.character(frontier$regimen),action=action,
            eta_proposed=eta,eta_applied=eta,accepted=1L,
            loss_before=old$loss,loss_after=obs$loss,
            grad_before=old$norm,grad_after=obs$norm,
            theta_displacement=displacement,
            theta_norm_before=norm_before,theta_norm_after=norm_after,
            effective_step=1.0,
            field_evaluations=if(engine=="supervised_mlp")1L else 0L,
            td_rmse_before=old$td_rmse,td_rmse_after=obs$td_rmse,
            field_evaluations_known=as.integer(engine=="supervised_mlp"),
            phase_offset=phase,external_loss_jump=external_jump,
            update_loss_delta=obs$loss-old$loss)
          mc5_states_r[[length(mc5_states_r)+1L]] <- data.frame(
            protocol=protocol$protocol,engine=engine,seed=spec$seed,
            arm=arm,k=k,loss=obs$loss,grad_norm=obs$norm,
            loss_ratio=obs$loss/initial_loss,
            grad_ratio=obs$norm/initial_grad,eta_applied=eta,
            theta0=theta[1],theta1=theta[2],
            theta2=if(length(theta)==4)theta[3] else NA_real_,
            theta3=if(length(theta)==4)theta[4] else NA_real_,
            td_rmse=obs$td_rmse,learning_time=as.numeric(k),
            phase_offset=phase,
            nominal_probe=mc5_measure(engine,theta,frozen,0)$loss)
          mc5_metrics_r[[length(mc5_metrics_r)+1L]] <- data.frame(
            protocol=protocol$protocol,engine=engine,seed=spec$seed,
            arm=arm,k=k,delta_loss=obs$loss-previous_post,
            theta_displacement=displacement,
            energy_proxy=obs$loss+0.1*obs$norm^2)
          previous_loss <- old$loss
          previous_velocity <- displacement
          previous_eta <- eta
        }
        final[[arm]] <- list(loss=obs$loss,initial=initial_loss,
          high=high_count,atmin=min_eta_count,regressions=regression_count,
          lasteta=previous_eta,nominal_initial=nominal_initial,
          nominal_final=mc5_measure(engine,theta,frozen,0)$loss)
      }
      baseline <- final[["fija_003"]]
      adaptive <- final[["reactiva_recursiva"]]
      delta <- baseline$loss-adaptive$loss
      mc5_eval_r[[length(mc5_eval_r)+1L]] <- data.frame(
        protocol=protocol$protocol,engine=engine,seed=spec$seed,
        comparable=1L,baseline_final=baseline$loss,
        adaptive_final=adaptive$loss,difference=delta,
        relative=delta/abs(baseline$loss),
        baseline_loss_ratio=baseline$loss/baseline$initial,
        adaptive_loss_ratio=adaptive$loss/adaptive$initial,
        baseline_high_gradient=baseline$high,
        adaptive_high_gradient=adaptive$high,
        adaptive_eta_at_min=adaptive$atmin,
        baseline_regressions=baseline$regressions,
        adaptive_regressions=adaptive$regressions,
        baseline_eta_last=baseline$lasteta,
        adaptive_eta_last=adaptive$lasteta,
        baseline_nominal_initial=baseline$nominal_initial,
        adaptive_nominal_initial=adaptive$nominal_initial,
        baseline_nominal_final=baseline$nominal_final,
        adaptive_nominal_final=adaptive$nominal_final,
        nominal_difference=baseline$nominal_final-adaptive$nominal_final,
        equivalence_tested=0L)
    }
  }
}
mc5_states_r <- do.call(rbind,mc5_states_r)
mc5_receipts_r <- do.call(rbind,mc5_receipts_r)
mc5_metrics_r <- do.call(rbind,mc5_metrics_r)
mc5_eval_r <- do.call(rbind,mc5_eval_r)

# Independent reconstruction of the validated legacy M03 regime/frontier
# precedence, including five-state sign-window and type-7 90th quantile.
# It is RETROSPECTIVE: no M03 outcome is fed to a past decision.
mc5_metrics_r$m03_regime <- rep(NA_character_,nrow(mc5_metrics_r))
mc5_metrics_r$m03_frontier <- rep(NA_character_,nrow(mc5_metrics_r))
mc5_metrics_r$m03_sign_changes <- rep(NA_integer_,nrow(mc5_metrics_r))
mc5_metrics_r$m03_energy_quantile90 <- rep(NA_real_,nrow(mc5_metrics_r))
mc5_groups <- unique(mc5_states_r[c("protocol","engine","seed","arm")])
for(i in seq_len(nrow(mc5_groups))) {
  g <- mc5_groups[i,]
  sel <- mc5_states_r$protocol==g$protocol &
         mc5_states_r$engine==g$engine &
         mc5_states_r$seed==g$seed & mc5_states_r$arm==g$arm
  states <- mc5_states_r[sel,]
  states <- states[order(states$k),]
  stopifnot(identical(as.integer(states$k),0:24))
  ds <- c(NA_real_,diff(states$loss))
  signs <- c(0L,sign(diff(states$loss)))
  threshold <- as.numeric(stats::quantile(
    states$loss+0.1*states$grad_norm^2,probs=0.90,type=7))
  for(k in 1:24) {
    d <- ds[k+1L]
    grad <- states$grad_norm[k+1L]
    theta_cols <- c("theta0","theta1","theta2","theta3")
    t_new <- as.numeric(unlist(states[k+1L,theta_cols],use.names=FALSE))
    t_old <- as.numeric(unlist(states[k,theta_cols],use.names=FALSE))
    disp <- sqrt(sum((t_new-t_old)^2,na.rm=TRUE))
    reg <- "indeterminado"
    if(d< -1e-4 && grad>1e-2)reg <- "descenso_dirigido"
    if(abs(d)<=1e-4 && grad<=1e-2)reg <- "estabilizacion_meseta"
    if(abs(d)<=1e-4 && grad>1e-2)reg <- "meseta_con_presion"
    if(d>1e-4)reg <- "retroceso_local"
    if(disp<=1e-4 && abs(d)<=1e-4)reg <- "estabilizacion_parametrica"
    changes <- 0L
    if(k>=4L) {
      ss <- signs[(k-3L):(k+1L)]
      changes <- sum(ss[-1L]!=0 & ss[-length(ss)]!=0 &
                     ss[-1L]!=ss[-length(ss)])
      if(changes>=2L)reg <- "oscilacion"
    }
    frontier <- "sin_frontera"
    if(reg=="retroceso_local" || d>1e-4)frontier <- "frontera_retroceso"
    if(reg=="oscilacion")frontier <- "frontera_oscilacion"
    if(reg=="meseta_con_presion")frontier <- "frontera_meseta_presion"
    if(reg=="estabilizacion_parametrica")
      frontier <- "frontera_estabilizacion_parametrica"
    if(grad>=0.5)frontier <- "frontera_gradiente_alto"
    energy <- states$loss[k+1L]+0.1*grad^2
    if(energy>=threshold && reg!="descenso_dirigido")
      frontier <- "frontera_energia_alta"
    idx <- which(mc5_metrics_r$protocol==g$protocol &
      mc5_metrics_r$engine==g$engine &
      mc5_metrics_r$seed==g$seed & mc5_metrics_r$arm==g$arm &
      mc5_metrics_r$k==k)
    stopifnot(length(idx)==1L)
    mc5_metrics_r$m03_regime[idx] <- reg
    mc5_metrics_r$m03_frontier[idx] <- frontier
    mc5_metrics_r$m03_sign_changes[idx] <- changes
    mc5_metrics_r$m03_energy_quantile90[idx] <- threshold
  }
}

mc5_equal <- function(a,b,reference,field,atol=1e-11,rtol=1e-10) {
  stopifnot(length(a)==1L,length(b)==1L)
  if(is.na(a)&&is.na(b))return(invisible(TRUE))
  if(is.numeric(a)&&is.numeric(b)) {
    if(!is.finite(a)||!is.finite(b)||
       abs(a-b)>atol+rtol*max(abs(a),abs(b)))
      stop("ML-MC-F5 mismatch ",reference," / ",field,
           ": C23=",a," R=",b,call.=FALSE)
  } else if(!identical(as.character(a),as.character(b))) {
    stop("ML-MC-F5 mismatch ",reference," / ",field,
         ": C23=",a," R=",b,call.=FALSE)
  }
  invisible(TRUE)
}
mc5_compare <- function(c,r,section,keys) {
  stopifnot(identical(names(c),names(r)),nrow(c)==nrow(r))
  kc <- do.call(paste,c(c[keys],sep="|"))
  kr <- do.call(paste,c(r[keys],sep="|"))
  stopifnot(!anyDuplicated(kc),!anyDuplicated(kr),setequal(kc,kr))
  idx <- match(kr,kc)
  for(i in seq_len(nrow(r))) {
    for(field in names(r))
      mc5_equal(c[[field]][idx[i]],r[[field]][i],kr[i],field)
  }
  data.frame(section=section,key=kr,status="PASS")
}
mc5_parity <- rbind(
  mc5_compare(mc5_states_c,mc5_states_r,"state",
              c("protocol","engine","seed","arm","k")),
  mc5_compare(mc5_receipts_c,mc5_receipts_r,"receipt",
              c("protocol","engine","seed","arm","k")),
  mc5_compare(mc5_metrics_c,mc5_metrics_r,"metrics",
              c("protocol","engine","seed","arm","k")),
  mc5_compare(mc5_eval_c,mc5_eval_r,"paired",
              c("protocol","engine","seed")))
stopifnot(nrow(mc5_parity)==2646L)

# Predeclared protocol checks: a total M02 delta may include a context jump.
# The update-only loss delta must remain distinguishable from that jump.
mc5_jumps <- aggregate(
  abs(mc5_receipts_r$external_loss_jump)>1e-10,
  by=mc5_receipts_r[c("protocol","engine","seed","arm")],sum)
for(i in seq_len(nrow(mc5_jumps))) {
  expected <- c(regular=0L,periodic=7L,`switch`=1L)[[mc5_jumps$protocol[i]]]
  stopifnot(mc5_jumps$x[i]==expected)
}
stopifnot(all(mc5_receipts_r$update_loss_delta<=1e-10))

# Regular is the unchanged F3/F4 regression fixture. Dynamic targets must
# never silently replace the stationary verification benchmark.
mc5_prior_f3 <- file.path(mc5_root,"build","mc_f3_evaluation_c.csv")
if(file.exists(mc5_prior_f3)) {
  prior <- mc5_csv(mc5_prior_f3)
  sup <- mc5_eval_r[mc5_eval_r$engine=="supervised_mlp" &
                    mc5_eval_r$protocol=="regular",]
  for(i in seq_len(nrow(sup))) {
    j <- match(sup$seed[i],prior$seed)
    stopifnot(!is.na(j))
    mc5_equal(prior$baseline_final[j],sup$baseline_final[i],
              sup$seed[i],"F3 baseline regression")
    mc5_equal(prior$adaptive_final[j],sup$adaptive_final[i],
              sup$seed[i],"F3 adaptive regression")
  }
}
mc5_prior_f4 <- file.path(mc5_root,"build","mc_f4_evaluation_c.csv")
if(file.exists(mc5_prior_f4)) {
  prior <- mc5_csv(mc5_prior_f4)
  regular <- mc5_eval_r[mc5_eval_r$protocol=="regular",]
  for(i in seq_len(nrow(regular))) {
    j <- which(prior$engine==regular$engine[i] &
               prior$seed==regular$seed[i])
    stopifnot(length(j)==1L)
    mc5_equal(prior$baseline_final[j],regular$baseline_final[i],
              regular$seed[i],"F4 original baseline")
    mc5_equal(prior$adaptive_final[j],regular$adaptive_final[i],
              regular$seed[i],"F4 original adaptive")
  }
}

write.csv(mc5_parity,file.path(mc5_evidence,"08-paridad-r-c23.csv"),
          row.names=FALSE)
writeLines(capture.output(sessionInfo()),
           file.path(mc5_evidence,"07-sesion-r.txt"))

# Six-row independent synthesis: every seed is retained in the main bank.
mc5_summary <- do.call(rbind,lapply(c("regular","periodic","switch"),function(p) {
  do.call(rbind,lapply(c("supervised_mlp","frozen_bellman_rl"),function(e) {
    q <- mc5_eval_r[mc5_eval_r$protocol==p & mc5_eval_r$engine==e,]
    r <- mc5_receipts_r[mc5_receipts_r$protocol==p &
                        mc5_receipts_r$engine==e,]
    ra <- r[r$arm=="reactiva_recursiva",]
    data.frame(protocol=p,engine=e,paired=nrow(q),
      fixed_lower_final=sum(q$difference<0),
      adaptive_lower_final=sum(q$difference>0),
      fixed_lower_nominal=sum(q$nominal_difference<0),
      adaptive_lower_nominal=sum(q$nominal_difference>0),
      external_jumps=sum(abs(r$external_loss_jump)>1e-10),
      within_step_increases=sum(r$update_loss_delta>1e-10),
      adaptive_mean_eta=mean(ra$eta_applied),
      adaptive_regressions=sum(ra$event=="frontera_retroceso"))
  }))
}))
write.csv(mc5_summary,file.path(mc5_evidence,"10-sintesis-contextos.csv"),
          row.names=FALSE)

# A single four-panel figure, reproducible using only base R graphics.
# Seed 21 is a declared visual exemplar, not the only analyzed seed.
png(file.path(mc5_evidence,"09-dinamica-motores-contextos.png"),
    width=1700,height=1120,res=155)
old_par <- par(mfrow=c(2,2),mar=c(4.5,4.4,3.2,1.1),oma=c(1,0,2,0))
pal <- c(regular="#087E8B",periodic="#8A3FFC",`switch`="#E17C2F")
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  d <- mc5_states_r[mc5_states_r$engine==engine & mc5_states_r$seed==21,]
  plot(0:24,rep(NA_real_,25),type="n",ylim=range(d$nominal_probe),
       xlab="Actualización confirmada k",ylab="Pérdida en prueba nominal fija",
       main=paste("Prueba invariante:",engine))
  graphics::grid()
  for(p in names(pal))for(arm in c("fija_003","reactiva_recursiva")) {
    z <- d[d$protocol==p & d$arm==arm,]
    lines(z$k,z$nominal_probe,col=pal[p],lwd=2,
          lty=if(arm=="fija_003")1 else 2)
  }
  legend("topright",legend=c("Regular","Periódico","Cambio","Fija","Adaptativa"),
         col=c(unname(pal),"black","black"),lty=c(1,1,1,1,2),
         lwd=c(2,2,2,1.5,1.5),cex=.7,bty="n")
}
z <- mc5_receipts_r[mc5_receipts_r$protocol=="periodic" &
  mc5_receipts_r$engine=="supervised_mlp" &
  mc5_receipts_r$seed==21 & mc5_receipts_r$arm=="fija_003",]
plot(z$k,z$external_loss_jump,type="b",pch=16,col="#8A3FFC",
     ylim=range(c(z$external_loss_jump,z$update_loss_delta)),
     xlab="Actualización k",ylab="Cambio de pérdida",
     main="Cambio externo vs. efecto de actualizar")
graphics::grid()
lines(z$k,z$update_loss_delta,type="b",pch=1,col="#087E8B")
abline(h=0,lty=3)
legend("topright",legend=c("Salto externo","Paso del motor"),
       col=c("#8A3FFC","#087E8B"),lty=1,pch=c(16,1),cex=.78,bty="n")

z <- mc5_receipts_r[mc5_receipts_r$seed==21 &
  mc5_receipts_r$arm=="reactiva_recursiva",]
plot(1:24,rep(NA_real_,24),type="n",ylim=range(z$eta_applied),
     xlab="Actualización k",ylab="Tasa aplicada",
     main="Intervención adaptativa real · semilla 21")
graphics::grid()
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  for(p in names(pal)) {
    s <- z[z$engine==engine & z$protocol==p,]
    lines(s$k,s$eta_applied,col=pal[p],lwd=2,
          lty=if(engine=="supervised_mlp")1 else 2)
  }
}
legend("topright",legend=c("Regular","Periódico","Cambio","MLP","Bellman"),
       col=c(unname(pal),"black","black"),lty=c(1,1,1,1,2),
       lwd=c(2,2,2,1.5,1.5),cex=.72,bty="n")
mtext("ML-MC-F5 · Dos motores × tres contextos · Observación ≠ intervención",
      outer=TRUE,cex=1.07)
par(old_par)
dev.off()

# Supplemental single M03 map: six rows per engine, all 24 accepted updates.
# Colors are observational labels, not hard-coded scenario membership.
mc5_regime_palette <- c(
  descenso_dirigido="#087E8B",oscilacion="#8A3FFC",
  retroceso_local="#E17C2F",estabilizacion_meseta="#61A36D",
  meseta_con_presion="#D2AA1F",estabilizacion_parametrica="#61A36D",
  indeterminado="#9CA3AF")
png(file.path(mc5_evidence,"11-mapa-regimenes-m03.png"),
    width=1680,height=760,res=150)
old_par <- par(mfrow=c(1,2),mar=c(7.5,9,3.5,1.3),oma=c(0,0,2,0))
for(engine in c("supervised_mlp","frozen_bellman_rl")) {
  rnames <- character(6)
  m <- matrix(NA_real_,nrow=6,ncol=24)
  rownum <- 0L
  for(p in c("regular","periodic","switch")) {
    for(arm in c("fija_003","reactiva_recursiva")) {
      rownum <- rownum+1L
      rnames[rownum] <- paste(p,if(arm=="fija_003")"fija" else "adapt.")
      d <- mc5_metrics_r[mc5_metrics_r$protocol==p &
        mc5_metrics_r$engine==engine & mc5_metrics_r$seed==21 &
        mc5_metrics_r$arm==arm,]
      d <- d[order(d$k),]
      stopifnot(identical(as.integer(d$k),1:24))
      m[rownum,] <- match(d$m03_regime,names(mc5_regime_palette))
    }
  }
  graphics::image(1:24,1:6,t(m),
    col=unname(mc5_regime_palette),
    breaks=seq(0.5,length(mc5_regime_palette)+0.5,by=1),
    xlab="Actualización confirmada k",ylab="",
    axes=FALSE,main=paste("M03 retrospectivo:",engine))
  axis(1,at=c(1,4,8,12,16,20,24))
  axis(2,at=1:6,labels=rnames,las=2,cex.axis=.78)
  box()
  legend("bottom",inset=c(0,-0.56),xpd=NA,
    legend=c("descenso","oscilación","retroceso","meseta","presión",
             "estab. param.","indeterminado"),
    fill=unname(mc5_regime_palette),ncol=4,cex=.7,bty="n")
}
mtext("ML-MC-F5 · M03 detecta signos observados; no identifica por sí solo la causa",
      outer=TRUE,cex=1.05)
par(old_par)
dev.off()

writeLines(c(
  "ML-MC-F5 independent R-C23 dynamic-context oracle PASS",
  "states=900 receipts=864 M02=864 M05_pairs=18 parity_records=2646",
  "protocols=regular,periodic,switch (predeclared; zero, alternating, one-time shift)",
  "engines=supervised_mlp,frozen_bellman_rl",
  "R_source=historical ML.DSNeuralRNAS meta-control + G1.1-R RL",
  "R_math=independent analytic identity-MLP gradient and Euler",
  "RL_target=constant, RL_loss=frozen-full-target-MSE, TD_RMSE=not_gradient",
  "external_loss_jump=pre_current_objective - post_previous_objective",
  "update_loss_delta=post_current_objective - pre_current_objective",
  "M02_delta_loss=includes both context jump and within-step change",
  "nominal_probe=unchanging reference objective at shift=0",
  "comparison=within same engine AND protocol; cross-engine absolute losses NOT COMPARABLE",
  "atol=1e-11 rtol=1e-10 equivalence_statistics=NOT_TESTED",
  paste0("R_policy_dir=",f1_r_dir),paste0("R_Bellman_source=",mc5_rl_file)
),file.path(mc5_evidence,"06-oraculo-r-c23.log"))

cat("ML-MC-F5 independent R-C23 dynamic-context oracle PASS:",
    "states=900 receipts=864 M02=864 pairs=18\n")
print(mc5_summary,row.names=FALSE)
cat("Evidencia:",mc5_evidence,"\n")
