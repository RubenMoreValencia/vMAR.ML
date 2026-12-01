# ML-MC-F5 · Resultados locales y cierre auditado posterior

**Estado de preparación:** compilación estricta C23 y ejecución directa del consumidor **PASS**. Comprobación matemática complementaria de 900 estados, 864 recibos, M02 y M03: diferencia máxima aproximada de **8,9 × 10⁻¹⁶** en los campos verificados y cero discrepancias de clasificación M03.

**Validación final posterior, reportada por el investigador:** AppleClang/CTest **17/17 PASS**; `vMAR.ML` **11/11 PASS**; oráculo independiente R–C23 **PASS**; SHA-256 **31/31 OK**. Véase [acta de cierre](../docs/ML_MC_F5_CIERRE_AUDITADO.md). Esta confirmación no reemplaza los archivos brutos que el investigador conserva en su carpeta `evidencia/ML_MC_F5/`.

Se ejecutaron **2 motores × 3 protocolos × 3 condiciones iniciales × 2 políticas × 24 actualizaciones**: 36 trayectorias, 900 estados M01, 864 aplicaciones reales, 864 filas de métricas M02 y M03, y 18 pares M05.

## Resultados descriptivos sin ajuste retrospectivo

En los **18 pares**, la tasa fija `0.03` terminó con una pérdida menor que la política histórica `reactiva_recursiva`, tanto en el objetivo vigente al final como en la **prueba nominal fija** (`nominal_probe`, definido siempre por el objetivo original F4). Es una observación de este banco finito y no una afirmación de superioridad general.

| Contexto | Cambio exógeno planificado | Cambios observados por brazo en las tres semillas | Resultados M03 de oscilación, ambos brazos, todas las semillas |
| --- | --- | ---: | ---: |
| `regular` | ninguno | 0 | 0 |
| `periodic` | signo del offset alterna cada 3 pasos | 21 por motor | 58 en supervisado y 54 en Bellman |
| `switch` | cambio único en k=13 | 3 por motor | 18 en supervisado y 18 en Bellman |

En las **864 actualizaciones**, `update_loss_delta` fue no positivo; los saltos observados entre estados pueden ser externos al actualizador. Por eso la variable M02 `delta_loss` se considera **una variación total** y se lee junto a `external_loss_jump` y `update_loss_delta` de los recibos.

El hecho de que el protocolo de un solo cambio también produzca etiquetas M03 `oscilacion` evidencia que **la etiqueta describe cambios de signo de pérdidas en la ventana observacional**, no demuestra por sí sola un mecanismo físico o una oscilación sostenida de la política.

Las tasas medias adaptativas en el banco fueron cercanas a `0.003–0.0042`, frente al valor fijo `0.03`. La propuesta científica es estudiar la relación observada entre reducción sucesiva de tasas, movimiento paramétrico, perturbación del objetivo y resultado nominal, sin postular de antemano una causalidad universal.

## Evidencia y límites del cierre

- Confirmado localmente: C23 compila con `-std=c2x -Wall -Wextra -Wpedantic -Werror`; la API RL original ejecuta actualizaciones efectivas y la política F2/F3 interviene mediante el adaptador; resultados C23, M01–M03 y M05 reproducibles.
- **Secuencia completada en el Mac del investigador:** `bash ML_MC_F5/scripts/run_clion_MC_F5.sh`, `source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R")` y `shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt`. Los comandos se conservan para replicación.
- No se afirma eficacia clínica, validez poblacional, causalidad identificada ni equivalencia de escalas entre la pérdida supervisada y Bellman; el objetivo Bellman usa red objetivo congelada y replay determinista.
