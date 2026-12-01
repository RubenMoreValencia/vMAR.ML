# ML-MC-F2 — Núcleo C23 del meta-control adaptativo

Segunda entrega después de `ML-MC-F1`: implementa en C23 los contratos de
**clasificación observacional**, **decisión propuesta** y **evaluación
multicriterio**, conservando intactos M01–M05 de `vMAR.ML`.

Perfil histórico: `legacy_r_meta_control_0_1_0`. Contrato público:
`include/vmar_ml/meta_control.h` (versión 1).

## Cobertura funcional

| Regla | C23 en F2 | Verificación |
| --- | --- | --- |
| Tres políticas y ocho eventos más respaldo para desconocidos | Sí | 29 decisiones |
| Fronteras en línea y precedencia exacta de reglas R | Sí | 10 estados |
| η local y recursiva, con límites | Sí | 42 decisiones |
| Ranking de dos perfiles y frente de Pareto descriptivo | Sí | 5 brazos |
| Grilla histórica de configuraciones | Sí | 18 combinaciones |
| Rechazos, atomicidad, errores de tipo y números no finitos | Sí | Prueba C23 de contratos |
| Aplicación sobre pesos de un motor | **No, pendiente MC-F3** | Requiere adaptador y recibo |

Que una tasa sea sugerida **no implica** que fue utilizada en el aprendizaje.
Un ranking descriptivo **no demuestra** mejora causal; el origen de cada
brazo tiene que garantizar comparabilidad y trazabilidad.

## Secuencia habitual de pruebas

### 1. CLion / Terminal de macOS

Desde `vMAR.ML`:

```bash
bash ML_MC_F2/scripts/run_clion_MC_F2.sh
```

La ejecución detiene la secuencia si fallan CMake, CTest, Make o emisión.
Los cinco CSV se escriben en `build/`; ningún archivo R externo se copia.

### 2. RStudio R

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/mc_f2_decisions_c.csv"))
source("ML_MC_F2/reference/run_in_RStudio_MC_F2.R", encoding = "UTF-8")
```

El script localiza las fuentes históricas R de `ML.DSNeuralRNAS` mediante la
ruta conocida, la variable `ML_DSNEURALRNAS_R_DIR` o selector de archivo.
Ejecuta las funciones originales de R y compara **sus resultados calculados**
con los datos de la biblioteca C23, registro por registro. Solo entonces
reporta un oráculo independiente `PASS`.

### 3. Evidencia de integridad en Terminal de macOS

Después de obtener `PASS` en RStudio:

```bash
bash ML_MC_F2/scripts/sha256_MC_F2.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
```

Se espera `104` casos de paridad R–C23; `20` archivos con SHA-256, incluido
el código original R y la figura de tasas propuestas. La gráfica se ubica en
`evidencia/ML_MC_F2/09-secuencias-eta-propuesta.png`.

## Interfaz pública y límites

`vmar_ml_mc_classify_online(...)`: observación sin efectos.

`vmar_ml_mc_decide(...)`: propuesta con evento, acción, factor, referencia
de η y tasa resultante, con almacenamiento del receptor.

`vmar_ml_mc_grid_legacy(...)` y `vmar_ml_mc_rank(...)`: análisis de
configuraciones y resultados empíricos comparables. No ejecutan ensayos.

Ejemplo operativo: `examples/c/03_meta_control.c`; imprime de manera
explícita `engine_application=NOT_PERFORMED`.

**Próximo hito MC-F3:** incorporar un adaptador verificable para un motor
concreto, capturar `eta_aplicada` y hashes/instantáneas de pesos antes y
después, y hacer la comparación pareada con semillas, estados iniciales y
presupuesto iguales. Ninguna política gana por definición.
