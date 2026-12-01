# ML-MC-F1 / Entregable 1 - Matriz de equivalencia funcional R-C23

**Estado:** auditoria documental y de codigo. No implica que exista un modulo C23
de meta-control, ni que se haya ejecutado un oraculo R-C23 de meta-control.

**Fuente historica:** `ML.DSNeuralRNAS` 0.1.0, en particular el libro
*Meta-Aprendizaje por Dinamica* (capitulos 11-15) y los archivos R listados.
**Destino:** `vMAR.ML`, con M01-M05 ya validados dentro de su alcance
observacional/evaluativo. Perfil de correspondencia propuesto:
`legacy_r_meta_control_0_1_0`.

## 1. Matriz trazable

| ID | Fuente R (funcion) | Definicion matematico-funcional | Entradas | Salidas | Estado C23 y accion de correspondencia |
| --- | --- | --- | --- | --- | --- |
| MC-01 | `ml_control_dinamico.R::ml_definir_politica_control` | Politica `pi` con cinco factores, eta base, min y max | tipo, eta_base, limites, factores | configuracion de politica | **No equivalente**: definir contrato de configuracion versionada; M01 puede registrar la politica como metadato |
| MC-02 | `ml_control_dinamico.R::ml_clasificar_accion_control` | `eta_next = clip(eta_reference * factor(event, pi), eta_min, eta_max)` | evento, regimen, eta_reference, politica | accion, factor, eta sugerida, justificacion | **No equivalente**: funcion pura de decision; M03 solo clasifica condiciones, sin accion |
| MC-02P | `ml_control_dinamico.R::ml_generar_plan_control_aprendizaje` | Reproduce una secuencia sugerida de eta para eventos de frontera existentes | fronteras, politica, eta_inicial, modo | plan de decisiones, tramos, referencias de eta | **No equivalente**: no aplica pesos ni modifica una trayectoria de entrenamiento |
| MC-02I | `ml_control_dinamico.R::ml_evaluar_impacto_control` | Resume el plan de acciones propuesto, no el efecto causal de una actualizacion observada | plan diagnosticado | indicadores descriptivos del plan | **No equivalente**: no debe mapearse a intervencion M05 |
| MC-03 | `ml_entrenamiento_adaptativo.R::ml_clasificar_frontera_en_linea` | Precedencia secuencial de reglas sobre `delta_loss`, gradiente y velocidad param. | perdida actual/anterior, norma gradiente, velocidad, umbrales | regimen, evento, severidad | **Parcial**: M03 contiene otra familia de detectores historicos, no se puede equiparar por nombre |
| MC-04 | `ml_entrenamiento_adaptativo.R::ml_calcular_eta_adaptativa` | Modo local: referencia=eta_base. Recursivo: referencia=eta_previa | evento, regimen, eta previa, config | accion y eta sugerida | **No equivalente**: falta transicion pura de tasa de aprendizaje |
| MC-05 | `ml_entrenamiento_adaptativo.R::ml_aprender_variable_adaptativa` | Paso efectivo `theta_next=theta-eta_next*grad(L)` | datos, pesos, gradientes, config, semilla | parametros actualizados, trayectoria, indicadores | **No equivalente**: M01 observa pesos/eta pero no es motor; requiere adaptador del entrenador |
| MC-05C | `ml_entrenamiento_adaptativo.R::ml_comparar_entrenamiento_adaptativo` | Entrena base fija y brazo adaptativo, luego compara indicadores | unidad, datos, config | dos ajustes y tabla comparativa | **Parcial**: M05 compara trazas ya cerradas, no genera los dos entrenamientos |
| MC-06 | `ml_meta_control.R::ml_crear_grilla_meta_control` | Producto cartesiano `3 tipos x 2 modos x 3 umbrales=18` en defaults | dominios, eta, limites, umbrales | grilla con identidades | **No equivalente**: generador/serializador de configuraciones propuesto |
| MC-07 | `ml_meta_control.R::ml_ejecutar_meta_control_adaptativo` | Ejecuta base fija y cada entrenamiento adaptativo; extrae indicadores | unidad, datos, grilla | trayectorias, tabla multi-brazo | **Parcial**: M01/M02/M04 registran y computan; falta coordinacion experimental y aplicacion |
| MC-08 | `ml_meta_control.R::ml_ranquear_meta_control` | Puntuacion ponderada, normalizacion min-max por cohorte, ranking | indicadores, perdida base | score_meta, mejora, orden | **Parcial**: M05 compara dos trayectorias, no clasifica conjuntos ni selecciona politica |
| MC-09 | `ml_optimizacion_meta_control.R::ml_crear_grilla_optimizacion_meta_control` | Grilla ampliada por hiperparametros, 324 combinaciones por defecto | rangos de politica, eta, umbrales, factores | grilla | **No equivalente**: extension experimental sin duplicar entrenamiento |
| MC-09E | `ml_optimizacion_meta_control.R::ml_ejecutar_optimizacion_meta_control` | Ejecuta la grilla ampliada y mide resultados reales | unidad, datos, grilla de optimizacion | ajustes, indicadores y metadatos por brazo | **No equivalente**: requiere orquestacion y adaptador del motor |
| MC-10 | `ml_optimizacion_meta_control.R::ml_ranquear_optimizacion_meta_control` | Puntuacion ampliada que incluye mejora versus base | indicadores y baseline | score_opt y orden | **No equivalente**: evaluador multicriterio opcional |
| MC-11 | `ml_optimizacion_meta_control.R::ml_detectar_pareto_optimizacion_meta` | No-dominancia en seis indicadores (5 minimizados y 1 maximizado) | indicadores de cada configuracion | bandera Pareto | **No equivalente**: funcion pura sobre conjunto de resultados |

**Categorias de estado:** `equivalente` (algoritmo y contrato demostrado),
`parcial` (infraestructura reutilizable, no algoritmo completo),
`no equivalente` (contrato y prueba pendientes). Ningun contrato de esta tabla esta
calificado como equivalente integral en C23 a esta fecha.

## 2. Identidades, factores y acciones historicos

| Evento R | Accion R | Conservadora | Reactiva | Agresiva |
| --- | --- | ---: | ---: | ---: |
| `frontera_gradiente_alto` | `reducir_eta_por_gradiente` | 0.70 | 0.60 | 0.50 |
| `frontera_meseta_presion` | `control_fino_eta` | 0.90 | 0.80 | 0.65 |
| `frontera_retroceso` | `reducir_eta_por_retroceso` | 0.60 | 0.50 | 0.40 |
| `frontera_oscilacion` | `amortiguar_eta` | 0.50 | 0.40 | 0.30 |
| `sin_frontera` | `mantener_o_liberar_eta` | 1.00 | 1.02 | 1.05 |
| `frontera_estabilizacion_parametrica` | `evaluar_parada` | 0.90 | 0.80 | 0.65 |
| `frontera_energia_alta` | `reducir_tension_aprendizaje` | 0.90 | 0.80 | 0.65 |
| `inicio_no_diagnosticable` | `observar` | 1.00 | 1.00 | 1.00 |

Evento **desconocido**: la funcion R deja `accion=mantener_eta`, `factor=1`.
El campo `regimen` se recibe pero **no influye actualmente** en la seleccion
de la accion; la eleccion se realiza por `evento_frontera`. Una extension
C23 mas estricta puede rechazar eventos desconocidos, pero debera declarar un
perfil distinto y no etiquetarlo como paridad `legacy_r_meta_control_0_1_0`.

**Condiciones R de partida:** eta_base=0.03, eta_min=1e-5, eta_max=0.10
en una politica; el generador de meta-grilla usa eta_max=0.08. No confundir.

## 3. Reglas de frontera en linea: precedencia efectiva

Para `dL=L[k]-L[k-1]` y umbrales de la configuracion:

1. Si no hay `dL` finito: `inicio_no_diagnosticable`.
2. Inicializar como `sin_frontera` y `descenso_dirigido`.
3. Si `grad >= tol_grad_alto`: `frontera_gradiente_alto`.
4. Si `abs(dL) <= tol_delta` y `grad > tol_grad_bajo`: `frontera_meseta_presion`.
5. Si `dL > tol_delta`: `frontera_retroceso`.
6. Si `abs(dL) <= tol_delta`, `grad <= tol_grad_bajo` y
   `velocidad <= tol_vel_baja`: `frontera_estabilizacion_parametrica`.

La fuente R usa `if` sucesivos, **no** `else if`. Por ello una regla posterior
puede sustituir una anterior. `frontera_oscilacion` y
`frontera_energia_alta` aparecen en la tabla de acciones de R, pero no son
emitidos por este detector *en linea* particular. M03 necesita una tabla de
correspondencia explicita con estos eventos; igualar textos no es suficiente.

## 4. Formula de puntuacion empirica

`N+(x)=(x-min(x))/(max(x)-min(x))`, `N-(x)=1-N+(x)`.
**Excepcion historica:** si una columna es constante, R da `N+=1` y `N-=0`.

`score_meta = 0.35 N-(Lfin) + 0.20 N+(reduccion_rel) +
0.15 N-(gradfin) + 0.15 N-(prop_eta_min) + 0.10 N-(prop_eta_baja) +
0.05 N-(rango_eta)`.

`mejora_vs_base = 1 - Lfin / Lbase` es indicador descriptivo; no es
equivalencia estadistica ni efecto causal.

`score_opt = 0.30 N-(Lfin) + 0.20 N+(mejora_vs_base) +
0.15 N+(reduccion_rel) + 0.10 N-(gradfin) + 0.10 N-(prop_eta_min) +
0.10 N-(prop_eta_baja) + 0.05 N-(rango_eta)`.

El frente de Pareto minimiza `loss_final`, `grad_final`, `prop_eta_min`,
`prop_eta_baja`, `rango_eta` y maximiza `reduccion_rel`. No se debe inferir
dominio en datos ausentes: requiere contrato explicito de faltantes.

## 5. Hallazgos abiertos: importantes para un oraculo fiel

1. `ml_definir_unidad_variable()` almacena `seed`, `iter`, `d_hidden`,
   `activation`, `init_sd` en `unidad$config`; el entrenador adaptativo los
   consulta mediante `ml_extraer_campo_defecto(unidad, ...)` en el **nivel
   superior**. El entrenamiento adaptativo de una unidad creada con ese
   constructor puede emplear valores por defecto (100 iteraciones, 5 ocultas,
   inicializacion sin fijar semilla), aunque la base fija use la configuracion
   declarada. Requiere prueba de reproduccion y decision explicita del perfil
   antes de afirmar comparaciones pareadas; NO se modifica R en F1.
2. `trayectoria$loss` se calcula **antes** de actualizar pesos, mientras que
   las predicciones finales se recalculan **despues** de la ultima
   actualizacion. Deben registrarse ambos instantes sin confundirlos.
3. El parametro `max_configs` en la grilla de optimizacion toma las primeras
   filas cuando se limita. Es reproducible, pero puede sesgar la cobertura
   experimental. La seleccion y su orden deben declararse.
4. La correspondencia exacta de pesos, gradientes y aleatoriedad entre
   motores exige mismo algoritmo, arquitectura, estado inicial, batch, orden
   de operaciones y fuente de numeros aleatorios; de lo contrario solo se
   puede reclamar paridad de **politica pura**, no del entrenamiento completo.

## 6. Fuentes y pruebas localizadas

- `ML.DSNeuralRNAS/R/ml_control_dinamico.R`.
- `ML.DSNeuralRNAS/R/ml_entrenamiento_adaptativo.R`.
- `ML.DSNeuralRNAS/R/ml_meta_control.R`.
- `ML.DSNeuralRNAS/R/ml_optimizacion_meta_control.R`.
- `ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R` (`ml_normalizar_01`).
- `ML.DSNeuralRNAS/R/ml_unidad_variable.R`.
- `ML.DSNeuralRNAS/tests/testthat/test-ml_{entrenamiento_adaptativo,meta_control,optimizacion_meta_control}.R`.
- `vMAR.ML/include/vmar_ml/{trace,metrics,regimes,frontier,base,evaluation}.h`.
- `vMAR.ML/docs/F3_CONSOLIDATED_CLOSURE_2026-11-28.md`.
- Libro `3. ML_DSNeuralRNAS_Book.pdf`, capitulos 11-15 (archivo cientifico del proyecto).

La correspondencia se fundamenta en el codigo fuente inspeccionado; las
pruebas R originales son evidencia historica de ejecucion, no un oraculo
independiente R-C23 del nuevo meta-control.
