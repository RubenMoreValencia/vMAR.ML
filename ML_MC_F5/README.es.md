# ML-MC-F5 · Un estudio integrado de sensibilidad contextual del meta-control

**Estado del hito: CERRADO (fuentes y protocolo reproducibles).** El investigador reportó AppleClang/CTest **17/17 PASS** en el consumidor, **11/11 PASS** en el núcleo, oráculo independiente R–C23 **PASS** (900 estados, 864 recibos, 864 registros M02/M03 y 18 pares M05), y verificación SHA-256 **31/31 OK**. Los registros y figuras originales permanecen en `evidencia/ML_MC_F5/` de su Mac; las cifras de la auditoría se transcriben en [el acta](../docs/ML_MC_F5_CIERRE_AUDITADO.md).

## Pregunta científica

> ¿Bajo qué condiciones matemáticas y dinámicas una decisión de meta-control favorece, limita o modifica la evolución del aprendizaje, y qué información observacional permite explicar esas diferencias?

F5 **no cambia** las políticas originales de F2–F4 ni persigue un valor favorable. Expone dos motores C23 reales a tres contextos matemáticos predeclarados, conserva el mismo presupuesto y las mismas semillas, y separa explícitamente el cambio externo del objetivo de la mejora o retroceso causado por una actualización.

## Diseño único: 2 × 3 × 2 × 3

| Dimensión | Condiciones |
| --- | --- |
| Motores | `vMAR.MLP` (MSE supervisado de tres pares); `vMAR.MLP.RL` (MSE de objetivos Bellman completos, red objetivo congelada, cuatro transiciones) |
| Contextos | `regular`, `periodic`, `switch` |
| Políticas | `fija_003` (η = 0,03) y `reactiva_recursiva` (política **histórica** R–C23, sin modificación) |
| Semillas/estados iniciales | 21, 37, 51, exactamente los de F3/F4 |
| Presupuesto | 24 actualizaciones reales aceptadas por brazo; Euler M0 C23 y RL `vmar_mlp_rl_train_batch` C23 |

Son **36 trayectorias**, **18 pares M05 estrictos dentro de cada motor y contexto**, **900 estados M01**, **864 recibos**, **864 cálculos M02** y **864 clasificaciones retrospectivas M03**. No se equiparan las pérdidas absolutas de los motores.

### Contextos matemáticos congelados

El archivo `cases/01_protocolos_dinamicos.csv` fija la función externa \(d_k\):

1. **Regular:** \(d_k=0\) para todo \(k\). Replica los resultados estacionarios F4 y permite la prueba de regresión F3/F4.
2. **Periódico:** \(d_k=0.35\,(-1)^{\lfloor(k-1)/3\rfloor}\). Cambia el objetivo cada tres actualizaciones; tiene **siete** cambios externos dentro de 24 pasos. Se explora la respuesta a forzamiento alternante; **no** se presupone oscilación endógena del optimizador.
3. **Cambio de régimen:** \(d_k=0\) si \(k\le12\), \(d_k=0.70\) si \(k\ge13\). Existe un solo cambio externo predeclarado en el paso 13; las etiquetas de régimen M03 se miden, no se imponen.

La misma regla actúa sobre la definición matemática original de cada motor:

- **Supervisado:** \(y_i(k)=y_i^{(F4)}+d_k\); la pérdida y el gradiente se calculan sobre esas etiquetas.
- **Bellman:** \(r_i(k)=r_i^{(F4)}+d_k\); las transiciones, acciones, observaciones, factor de descuento γ = 0,9 y red objetivo quedan iguales. Se evalúa la pérdida completa con su **semi-gradiente nativo**. `TD-RMSE` se mide pero **no** se declara gradiente.

Se aplica el **mismo calendario exógeno** a ambos brazos de cada par. La variación del contexto no depende de las decisiones del controlador. Esto permite distinguir sensibilidad al contexto sin inventar superioridad general ni causación clínica.

## Instrumentación interpretativa: tres pérdidas diferentes

F5 registra el objetivo vigente antes y después de cada actualización **y** una prueba fija de referencia (`nominal_probe`, siempre con \(d=0\)):

1. `external_loss_jump = loss_before(k, nuevo contexto) − loss_after(k−1, contexto anterior)`.
2. `update_loss_delta = loss_after(k, contexto vigente) − loss_before(k, contexto vigente)`.
3. `nominal_probe(k)`: pérdida sobre la definición original de F4 sin forzamiento, evaluada de manera **solo lectora** sobre los parámetros aprendidos.

El delta M02 entre dos estados consecutivos **incluye los efectos del cambio externo y del paso del motor**, si el contexto cambia; nunca se atribuye íntegramente a una intervención. Los recibos separan ambas contribuciones. Las etiquetas `frontera_retroceso` son decisiones del algoritmo histórico y no, por sí solas, un diagnóstico causal. **M03 se ejecuta después del sellado de la traza** y registra `m03_regime`, `m03_frontier`, cambios de signo y el cuantil energético R tipo 7 al 90 %. Es una auditoría descriptiva retrospectiva, nunca una señal de anticipación aplicada al motor.

La comparación M05 final utiliza exactamente el **mismo objetivo final vigente para ambos brazos del mismo par**. Se añade `nominal_difference` para comparar también el resultado sobre la misma prueba nominal inmóvil. En los contextos no estacionarios, el cociente pérdida final/inicial no representa una mejora en un objetivo idéntico: se conserva únicamente como medida descriptiva de la trayectoria.

## Ejecución habitual: CLion → RStudio → evidencia

Carpetas hermanas obligatorias: `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` y `vMAR.ML`. Se conserva **sin modificar** el árbol de F3/F4 y el código R histórico reside en su carpeta independiente.

En la Terminal macOS, desde `vMAR.ML`:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Esta secuencia verifica `vMAR.ML`, ejecuta las pruebas CMake/CTest del consumidor, utiliza los motores C23 originales y emite:

| Archivo | Registros esperados, sin encabezado |
| --- | ---: |
| `build/mc_f5_states_c.csv` | 900 |
| `build/mc_f5_receipts_c.csv` | 864 |
| `build/mc_f5_metrics_c.csv` (M02 + M03 retrospectivo) | 864 |
| `build/mc_f5_evaluation_c.csv` | 18 |

En **RStudio R**, desde la misma raíz:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/mc_f5_evaluation_c.csv"))
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding="UTF-8")
```

El oráculo usa la política histórica **original R** (`ML.DSNeuralRNAS/R`) y las funciones Bellman originales **R** de `vMAR.MLP.RL/g11r_examples/R/rl.R`, con derivadas analíticas propias, pasos Euler y reconstrucción independiente de las reglas M03 heredadas. No carga el motor C23 ni usa salidas C como expectativas. Compara **2.646 registros × todos sus campos**, comprueba los siete cambios periódicos y el cambio único, revisa la regresión F3/F4 cuando está disponible y genera:

- `evidencia/ML_MC_F5/06-oraculo-r-c23.log`
- `evidencia/ML_MC_F5/07-sesion-r.txt`
- `evidencia/ML_MC_F5/08-paridad-r-c23.csv`
- `evidencia/ML_MC_F5/09-dinamica-motores-contextos.png` (cuatro paneles)
- `evidencia/ML_MC_F5/10-sintesis-contextos.csv` (seis filas)
- `evidencia/ML_MC_F5/11-mapa-regimenes-m03.png` (dos mapas temporales de clasificación M03)

Para regenerar y verificar las huellas después del **PASS** en RStudio:

```bash
bash ML_MC_F5/scripts/sha256_MC_F5.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"

shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt
```

## Alcance del análisis y límites científicos

El objetivo es caracterizar las relaciones **observación → clasificación → decisión → aplicación → cambio paramétrico → nueva observación** bajo tres dinámicas declaradas, y compararlas mediante desempeño sobre un objetivo fijo. Se conservan tanto resultados positivos como negativos o intermedios, y no se retocan semillas, recompensas, umbrales ni políticas para favorecer conclusiones.

**Límite explícito:** el contexto periódico y el cambio de régimen son perturbaciones exógenas del **objetivo matemático**, no un cambio causado por el propio algoritmo. La red objetivo RL es congelada; este banco no evalúa una política terapéutica desplegada ni cubre por completo un `FittedQAgent` con exploración y replay mutable. El número de evaluaciones de campo para la API RL permanece **no disponible** (`field_evaluations_known=0`); no se fabrica.

**Resultado cerrado del banco:** los 18 pares mostraron menor pérdida final y menor pérdida nominal con la tasa fija de `0.03` que con la política histórica reactiva-recursiva. Las tasas adaptativas medias estuvieron aproximadamente entre `0.0031` y `0.0042`. Se trata de evidencia de **limitación bajo las condiciones probadas**, no de una demostración de superioridad universal de la tasa fija ni de que el meta-control sea innecesario.

La eventual clasificación de `regimen` y `frontera` es **observacional** y su asociación con el salto externo debe interpretarse junto a `external_loss_jump`. El cierre técnico de F5 no implica superioridad estadística, predictiva ni causal de ninguna política.
