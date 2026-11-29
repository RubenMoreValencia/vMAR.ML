# F3.3 independent STRUCTURAL oracle against historical ML.DSNeuralRNAS R.
# This is not a numerical optimizer/train parity claim and never calls C23.
# Usage: Rscript reference/oracle_base.R \
#   /absolute/path/ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R \
#   build/base_c.csv
# Historical source: commit 556c75ab7539e98ef887c47e88b3f10e5238e9dd.

args <- commandArgs(trailingOnly = TRUE)
if (length(args) != 2L) stop("Expected: <historical base R> <C23 CSV>")
r_source <- normalizePath(args[[1]], mustWork = TRUE)
c_csv <- normalizePath(args[[2]], mustWork = TRUE)

historical <- new.env(parent = baseenv())
sys.source(r_source, envir = historical)

# Independent structural fixture. Each mock integrated variable carries
# heterogeneous dimensionality, clocks and a sequence of channel bitmasks;
# the R historical registry verifies identity, insertion and preservation.
mask_temp <- rep(bitwOr(1L, bitwOr(2L, bitwOr(8L,
                        bitwOr(32L, bitwOr(64L, 256L))))), 3L)
mask_demand <- c(bitwOr(1L, bitwOr(2L,
                        bitwOr(32L, bitwOr(64L, 256L)))),
                 bitwOr(1L, 32L))

make_record <- function(name, p, states, attempts, source, units,
                        observed_clock, learning_clock, diagnostic,
                        presence) {
  structure(list(
    variable = name,
    resultado = list(
      p = as.integer(p), states = as.integer(states),
      attempts = as.integer(attempts), observed_base = "BO_PIURA",
      source = source, units = units,
      observed_clock = observed_clock,
      learning_clock = learning_clock,
      diagnostic = diagnostic,
      presence = as.integer(presence)
    ),
    componentes = NULL, roles = NULL,
    regimenes = NULL, fronteras = NULL
  ), class = c("ml_variable_dinamica_integrada", "list"))
}

base <- historical$ml_crear_base_dinamica_aprendida(
  id_sistema = "sistema_piura", descripcion = "BO/BA heterogeneos"
)
temp <- make_record("temperatura", 1, 3, 3, "sensor_temperatura",
                    "C", "segundos", "k_iter",
                    "M03:legacy_r_0_1_0:run-temp", mask_temp)
demand <- make_record("demanda", 2, 2, 1, "transacciones",
                      "operaciones", "dias", "tiempo_optimizer",
                      NULL, mask_demand)
base <- historical$ml_agregar_variable_base_aprendida(base, temp,
                                                       reemplazar = FALSE)
base <- historical$ml_agregar_variable_base_aprendida(base, demand,
                                                       reemplazar = FALSE)
validation <- historical$ml_validar_base_dinamica_aprendida(base)
if (!isTRUE(validation$ok)) stop("Historical R base rejected the fixture")
if (!identical(names(base$variables), c("temperatura", "demanda"))) {
  stop("Historical R registry did not preserve variable identities and order")
}

duplicate_rejected <- inherits(try(
  historical$ml_agregar_variable_base_aprendida(base, temp,
                                                 reemplazar = FALSE),
  silent = TRUE
), "try-error")
if (!duplicate_rejected) stop("Historical R duplicate rejection failed")

expected <- do.call(rbind, lapply(seq_along(base$variables), function(i) {
  item <- base$variables[[i]]
  r <- item$resultado
  presence <- r$presence
  data.frame(
    index = as.integer(i - 1L),
    system_id = base$id_sistema,
    variable = item$variable,
    p = r$p, states = r$states, attempts = r$attempts,
    observed_base = r$observed_base,
    source = r$source, units = r$units,
    observed_clock = r$observed_clock,
    learning_clock = r$learning_clock,
    diagnostic = if (is.null(r$diagnostic)) "NONE" else r$diagnostic,
    mask_any = Reduce(bitwOr, presence),
    mask_all = Reduce(bitwAnd, presence),
    stringsAsFactors = FALSE
  )
}))
actual <- utils::read.csv(c_csv, check.names = FALSE)
if (!identical(names(expected), names(actual)) ||
    nrow(expected) != nrow(actual)) {
  stop("F3.3 oracle FAIL: table shape/column contract differs")
}
for (name in names(expected)) {
  x <- expected[[name]]
  y <- actual[[name]]
  if (!identical(is.na(x), is.na(y))) {
    stop(sprintf("F3.3 oracle FAIL: missingness differs in %s", name))
  }
  if (is.numeric(x)) {
    if (any(as.numeric(x) != as.numeric(y))) {
      stop(sprintf("F3.3 oracle FAIL: numeric identity in %s", name))
    }
  } else if (!identical(as.character(x), as.character(y))) {
    stop(sprintf("F3.3 oracle FAIL: textual identity in %s", name))
  }
}
cat("R–C23 independent M04 STRUCTURAL oracle PASS, variables=2, dimensions=1+2\n")
