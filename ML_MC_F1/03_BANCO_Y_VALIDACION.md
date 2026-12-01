# ML-MC-F1 / Entregable 3 - Banco reproducible y protocolo de validacion

**Objetivo:** establecer casos de contrato y resultados esperados antes de
escribir una version C23 del meta-control adaptativo. No confundir un PASS
del banco estatico o de los tests M01-M05 con una paridad **meta-control**.

## 1. Inventario del banco matematico congelado

| Archivo | Registros | Contrato probado |
| --- | ---: | --- |
| `cases/01_decisions.csv` | 29 | Tres politicas, ocho eventos originales, fallback desconocido, saturacion por min/max |
| `cases/02_frontiers_online.csv` | 10 | Regimen, frontera, precedencia, valor inicial ausente y umbrales |
| `cases/03_sequences.csv` | 42 | Tres politicas, modos local/recursivo, siete decisiones encadenadas |
| `cases/04_rank_indicators.csv` | 5 | Cohorte multicriterio sintetica y baseline de referencia |
| `cases/05_rank_expected.csv` | 5 | Score historico, score ampliado, rangos y Pareto |
| `cases/06_meta_grid.csv` | 18 | Generacion historica de grilla y orden de expansion |
| `cases/07_rejection_cases.csv` | 6 | Errores previstos en configuracion y llamada del R original |

**Total:** 115 filas de contrato distribuidas en siete archivos.
Las formulas estan en `01_MATRIZ_EQUIVALENCIA_R_C23.md`. Los CSV son
fixtures *frozen*; no se regeneran para optimizar un resultado observado.

El calculador `reference/build_f1_bank.py` utiliza solo la biblioteca
estandar de Python y **transcribe las formulas historicas**. Su modo
`--check` verifica que los CSV no se hayan modificado accidentalmente.
No entrena ni usa paquetes de aprendizaje externos.

## 2. Banco experimental: una pregunta, tres contrastes

Pregunta principal: **¿Bajo que condiciones una politica basada en la
dinamica modifica efectivamente las trayectorias de entrenamiento y el
desempeno observado frente a tasas fijas y otras politicas?**

| Experimento | Configuracion | Resultado previsto como evidencia | Estado |
| --- | --- | --- | --- |
| EX01 | Datos sinteticos deterministas, 4 brazos `conservadora/reactiva x local/recursivo`, mismos datos, inicializacion, semilla, iteraciones | Traza, eta efectiva, loss, gradiente y ranking R | Script R incluido; no ejecutado en este entorno |
| EX02 | Grilla R original 18 (`3 x 2 x 3`) y baseline fijo, con comparacion pareada declarada | Indicadores por brazo, distribucion de acciones, score y Pareto cuando corresponda | Protocolo listo; ejecucion exhaustiva diferida a F2/F3 |
| EX03 | Motor C23 del ecosistema que acepte cambio de tasa y reporte estado/gradiente, junto con mismo caso R cuando exista equivalencia de algoritmo | Diferencia R-C23 por instante; recibos de aplicacion; control versus fijo | Requiere implementacion y adaptador posteriores |

No se espera predeterminar la politica ganadora. Una ganancia, una perdida,
un empate o un resultado no comparable son observaciones cientificas validas.

## 3. Paso A: CLion, desde la raiz de vMAR.ML

```sh
cd /Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML

bash ML_MC_F1/scripts/run_clion_MC_F1.sh
```

El script realiza:

1. CMake Debug con biblioteca compartida.
2. Compilacion C23 del nucleo M01-M05 (ya existente).
3. CTest y `make check`.
4. `make shared` para conservar el patron de biblioteca/API.
5. Verificacion de integridad matematica de las siete tablas F1.

Deposita los logs en `evidencia/ML_MC_F1/01-04*` y marca explicitamente
`C23 meta-control parity=NOT_TESTED`. **No compila M06 inexistente**.

## 4. Paso B: RStudio R, con el codigo R original fuera del proyecto C

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")

source(
  "ML_MC_F1/reference/run_in_RStudio_MC_F1.R",
  encoding = "UTF-8"
)
```

El script busca primero:

`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/`

Si esa carpeta no existe, permite elegir mediante una ventana el archivo
`ML.DSNeuralRNAS/R/ml_control_dinamico.R`. A partir de esa seleccion carga
los otros cuatro modulos R requeridos **sin copiarlos a C**.

Comprueba decisiones, fronteras, secuencias, grilla, los dos rankings,
Pareto y seis rechazos. Al aprobar, genera:

- `evidencia/ML_MC_F1/05-oraculo-r-contratos.log`.
- `evidencia/ML_MC_F1/06-sesion-r.txt`.
- `evidencia/ML_MC_F1/07-resultados-oraculo-r.csv`.

Para el experimento EX01 real y su diagnostico de hiperparametros, ejecutar
**despues de la validacion R del banco**:

```r
source(
  "ML_MC_F1/reference/run_experiment_in_RStudio_MC_F1.R",
  encoding = "UTF-8"
)
```

Este segundo script ejecuta cuatro entrenamientos con el R original y
guarda `08-diagnostico-hiperparametros-r.csv`,
`09-experimento-r-indicadores.csv`, `10-experimento-r-ranking.csv` y
`11-experimento-r.log`.

**Importante:** EX01 fija expresamente los hiperparametros tanto en la
estructura `unidad$config` como en campos superiores `unidad`, porque la
implementacion adaptativa R historica busca varios valores en este ultimo
nivel. Esta adaptacion afecta solo el **fixture experimental**; no altera
codigo historico de R. Se registra en la evidencia y no se presenta como
equivalencia algoritmica demostrada de C23.

## 5. Paso C: huellas de procedencia, despues de RStudio

```sh
sh ML_MC_F1/scripts/sha256_MC_F1.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
```

Verifica que existan los logs mandatorios de C23 y R, anota SHA-256 de
fixturas, especificaciones, scripts, fuentes R originales y evidencia.

La carpeta `evidencia/ML_MC_F1/` debe identificar si EX01 se ejecuto y
si existe o no la futura emision de un modulo C23 de meta-control.

## 6. Paso D: nueva implementacion C23 (solo tras aprobacion de F2)

El futuro ejecutable C23 emitira CSV con **el mismo esquema de resultados**:

- `build/mc_f2_decisions_c.csv`.
- `build/mc_f2_frontiers_c.csv`.
- `build/mc_f2_sequences_c.csv`.
- `build/mc_f2_ranking_c.csv`.

En F2, un oraculo R separado consumira esos cuatro CSV y contrastara
salidas calculadas **independientemente** desde los modulos R originales.
El umbral inicial de comparacion de `eta` y scores sera:
`atol=1e-12`, `rtol=1e-10`, ajustable solo mediante declaracion de un nuevo
protocolo y evidencia numerica.

Para variables discretas (evento, regimen, accion, id) se exigira
igualdad exacta; para ranking se verificara igualdad de conjuntos,
identidades y orden, salvo reglas de empate previamente publicadas.

No hay oraculo R-C23 completado para el meta-control en esta F1: el
verificador R **siempre informa** `C23 meta-control parity=NOT_TESTED`.

## 7. Criterio de cierre formal de F1

- [ ] Los siete CSV coinciden con el calculador congelado (`--check`).
- [ ] CMake/CTest/make siguen pasando sobre M01-M05 en CLion.
- [ ] Oraculo **R-fuente** del banco PASS en RStudio con salida y sesion.
- [ ] La discrepancia historica de hiperparametros queda registrada.
- [ ] Las huellas SHA-256 incorporan codigo R y evidencia del caso.
- [ ] El informe no declara paridad de entrenamiento ni meta-control C23.

Este criterio no exige resultados favorables, un ranking particular ni
recompensas ajustadas retrospectivamente. Los criterios de comparacion
son publicos, reproducibles y susceptibles de ampliacion experimental.
