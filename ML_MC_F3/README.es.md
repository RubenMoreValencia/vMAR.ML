# ML-MC-F3 — Intervención nativa auditada

## Pregunta experimental

¿Puede una política adaptativa modificar **efectivamente** la dinámica de un
motor de aprendizaje vMAR respecto a una tasa fija, con cambios de parámetros
y pérdidas verificados en cada actualización?

Este hito ejecuta los contratos ya contrastados en F1/F2 sobre **vMAR.MLP**,
motor real del ecosistema compilado en C23 y apoyado en el integrador original
de vMAR. La biblioteca vMAR.ML se mantiene independiente: únicamente el
consumidor enlaza las tres bibliotecas.

| Variable | Protocolo congelado |
| --- | --- |
| Motor | vMAR.MLP M0, red 1-1, activación identidad |
| Datos | x=(-1,0,1), y=(-0.6,0.2,1), MSE |
| Integración | Euler de vMAR, paso 1, gradiente exacto C23 |
| Brazo control | Tasa fija 0.03 |
| Brazo meta-control | Reactiva, recursiva, base 0.03 |
| Semillas y condiciones | 21, 37, 51; banco CSV congelado |
| Presupuesto | 24 actualizaciones por brazo |
| Resultados | 150 estados M01, 144 recibos, 3 pares M05 |

Los estados observados antes de cada actualización determinan la frontera y
la propuesta de tasa. El consumidor solicita entonces al motor C23 una
actualización real. El adaptador recoge la aceptación, tasa utilizada,
parámetros y pérdidas antes/después; solo un cambio confirmado se incorpora
a la traza M01. M05 evalúa pares sellados del mismo experimento.

## CLion / Terminal de macOS

Los repositorios vMAR, vMAR.MLP y vMAR.ML deben ser hermanos. Desde vMAR.ML:

    bash ML_MC_F3/scripts/run_clion_MC_F3.sh

Se ejecutan las pruebas anteriores M01–M05/F2, CMake/CTest, la nueva prueba
del contrato interventivo y el consumidor real. Archivos en build/:

- mc_f3_states_c.csv: 151 líneas, incluida la cabecera.
- mc_f3_receipts_c.csv: 145 líneas, incluida la cabecera.
- mc_f3_evaluation_c.csv: 4 líneas, incluida la cabecera.

## RStudio R: oráculo independiente

    setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
    stopifnot(file.exists("build/mc_f3_receipts_c.csv"))
    source("ML_MC_F3/reference/run_in_RStudio_MC_F3.R", encoding="UTF-8")

Las políticas originales se ejecutan desde ML.DSNeuralRNAS/R, almacenado
por separado. R calcula independientemente el gradiente analítico de MSE y
los estados de Euler y compara todos los registros C23. La correspondencia
reclamada es para este modelo lineal M0; no equipara automáticamente los
entrenadores neuronales completos de R y C.

## Integridad posterior a la prueba R

    bash ML_MC_F3/scripts/sha256_MC_F3.sh \
      "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"

El script exige resultados independientes R previos; de otro modo falla.
Genera un manifiesto SHA-256 de 19 archivos fuente y evidencia.

## Interpretación científica

El diseño conserva los resultados aunque el meta-control resulte inferior,
superior o equivalente descriptivamente. No se alteran retrospectivamente
semillas, umbrales ni recompensas. La comparación M05 es descriptiva,
no causal ni una prueba de equivalencia estadística. La figura de RStudio
presenta pérdidas por par y tasas **realmente aplicadas** por el motor.

El contrato de callbacks y recibos está en include/vmar_ml/meta_execution.h.
El adaptador comprueba los parámetros reales antes y después. Si falla un
callback, vMAR.ML no puede revertir una mutación irregular que haya causado
el motor externo; esta responsabilidad está declarada expresamente.
