# ML-MC-F5 — Acta de cierre técnico y científico del banco

**Estado:** cerrado con evidencia comunicada por el investigador, Rubén Alexander More Valencia, y protocolos reproducibles conservados en este repositorio.

**Pregunta:** ¿Bajo qué condiciones matemáticas y dinámicas una decisión de meta-control favorece, limita o modifica la evolución del aprendizaje, y qué información observacional permite explicar esas diferencias?

## 1. Congelación experimental

El protocolo de F5 es un único contraste factorial predeclarado, no una colección de experimentos ajustados después de conocer sus resultados:

| Componente | Contrato congelado |
| --- | --- |
| Motores C23 efectivos | `vMAR.MLP` supervisado; `vMAR.MLP.RL` Bellman con objetivo congelado |
| Contextos | `regular`, `periodic`, `switch` |
| Políticas | `fija_003`, η = 0,03; `reactiva_recursiva` histórica de R y F2–F4 |
| Condiciones iniciales | semillas 21, 37 y 51; pesos explícitos de F3/F4 |
| Presupuesto | 24 actualizaciones aceptadas por brazo |
| Total | 36 trayectorias, 18 pares M05 estrictos dentro de cada motor y contexto |

Los cambios exógenos definidos en `ML_MC_F5/cases/01_protocolos_dinamicos.csv` son:

- Regular: `d[k] = 0`.
- Periódico: `d[k] = 0.35 * (-1)^floor((k-1)/3)`.
- Cambio único: `d[k] = 0` hasta `k=12`, y `d[k] = 0.70` a partir de `k=13`.

Para supervisión se modifica la etiqueta `y_i+d[k]`. Para el problema Bellman se modifica la recompensa `r_i+d[k]`, conservando el descuento, las transiciones y la red objetivo congelada. En consecuencia, los contextos son **perturbaciones exógenas del objetivo**, no oscilaciones endógenas demostradas del optimizador.

## 2. Cadena de verificación CLion → RStudio R → SHA-256

Estos resultados se recibieron en el diálogo técnico del proyecto después de ejecutar el protocolo en la computadora macOS del investigador:

| Etapa | Evidencia comunicada | Estado |
| --- | --- | --- |
| Núcleo `vMAR.ML` | 11 de 11 pruebas CTest; `make check` sin fallos | **PASS** |
| Consumidor C23 `build-mc-f5` | 17 de 17 pruebas CTest, incluida la aplicación real dinámica | **PASS** |
| AppleClang | Identificación `AppleClang 17.0.0.17000604`, compilación nativa y enlace | **PASS** |
| Exportación C23 | 900 estados M01; 864 recibos; 864 métricas M02/M03; 18 pares M05 | **PASS** |
| Oráculo independiente R–C23 | `ML-MC-F5 independent R-C23 dynamic-context oracle PASS: states=900 receipts=864 M02=864 pairs=18` | **PASS** |
| Integridad | `shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt` con 31 entradas `OK` | **PASS** |

Los CSV contienen 901, 865, 865 y 19 líneas respectivamente **incluyendo encabezados**, 2.646 filas de datos combinadas. Los 31 objetos del manifiesto incluyen código C23, archivos de contrato, fuentes R originales independientes, CSV de salida, bitácoras de sesión, paridad y las figuras `09-dinamica-motores-contextos.png` y `11-mapa-regimenes-m03.png`.

**Procedencia de los resultados:** la transcripción anterior deriva de salidas CLion/RStudio y de la comprobación SHA facilitadas por el investigador. Los datos y figuras generados permanecen en la ruta local `vMAR.ML/evidencia/ML_MC_F5/` de su Mac. **Este repositorio no contiene una copia de los archivos binarios ni sustituye sus huellas originales.** Para comprobar el mismo contenido debe ejecutarse el protocolo con las fuentes históricas exactas y conservar un nuevo manifiesto.

Los avisos `vMAR R-C23 optional fixtures: 0/14 available` y `vMAR.MLP R-C23 parity fixture absent` corresponden a *fixtures* opcionales de proyectos hermanos; no sustituyen el oráculo independiente F5, que fue ejecutado y aprobado. Se registran como limitación del ecosistema agregado, no como un fallo del banco F5.

## 3. Resultados medidos, no corregidos retrospectivamente

El oráculo R reportó **6/6 pares con menor pérdida final para `fija_003` en cada contexto** (3 semillas × 2 motores), para un total de **18/18**, y también **18/18** con menor pérdida en la referencia nominal fija. La política reactiva-recursiva no presentó menor pérdida final en ninguno de estos 18 pares.

| Contexto | Motor | Pares | Menor pérdida fija | Menor pérdida adaptativa | Saltos externos contabilizados (ambos brazos) | Incrementos de pérdida *dentro* del paso |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| regular | MLP | 3 | 3 | 0 | 0 | 0 |
| regular | Bellman | 3 | 3 | 0 | 0 | 0 |
| periodic | MLP | 3 | 3 | 0 | 42 | 0 |
| periodic | Bellman | 3 | 3 | 0 | 42 | 0 |
| switch | MLP | 3 | 3 | 0 | 6 | 0 |
| switch | Bellman | 3 | 3 | 0 | 6 | 0 |

La tasa media adaptativa estuvo entre aproximadamente `0.003075` y `0.004200`, por debajo de la tasa fija `0.030000`. El efecto observado es consistente con un controlador conservador que reduce el movimiento paramétrico ante las condiciones definidas. **Esta lectura es interpretativa y no identifica, por sí sola, un efecto causal universal de la tasa.**

La política adaptativa registró retrocesos observacionales en los contextos perturbados, mientras que `within_step_increases=0` en todos los grupos: cada paso no incrementó la pérdida **respecto al objetivo vigente en ese paso**, pero el valor observado podía aumentar al cambiar externamente el objetivo.

La variable `M02.delta_loss` expresa diferencia de estados consecutivos, que puede mezclar dos fenómenos:

\[
\underbrace{L_k(\theta_k)-L_{k-1}(\theta_{k-1})}_{\Delta L_{M02}}=
\underbrace{L_k(\theta_{k-1})-L_{k-1}(\theta_{k-1})}_{\text{cambio exógeno de objetivo}}+
\underbrace{L_k(\theta_k)-L_k(\theta_{k-1})}_{\text{efecto de la actualización}}.
\]

Esta descomposición exacta motiva los campos `external_loss_jump`, `update_loss_delta` y la evaluación `nominal_probe` sobre un objetivo invariable.

La etiqueta M03 `oscilacion` es **retrospectiva y descriptiva**; en un contexto con un único cambio externo puede aparecer debido a la ventana móvil de signos. No basta para afirmar oscilación sostenida ni para asignar causalidad a una decisión de control.

## 4. Alcance y criterio de cierre

**Se cierra F5** porque las reglas, fuentes, motores, ejecuciones reales, cálculos y paridad independiente están documentados y superaron sus verificaciones declaradas. **No se declara** superioridad general de una política, validez poblacional, eficacia clínica, equivalencia de escala entre MSE supervisado y Bellman ni prueba de anticipación del controlador.

F5 permite responder con evidencia a la pregunta «qué modifica»: altera realmente η, el desplazamiento paramétrico y la evolución del objetivo observado. También aporta una condición **limitante** en este banco: la tasa adaptativa resulta demasiado conservadora en comparación con la referencia fija, incluidos los dos forzamientos exógenos. El banco **no ha demostrado condiciones favorables** para esta política; responder a esa parte requeriría otra hipótesis explícita y datos nuevos, no reinterpretar ni reoptimizar retrospectivamente el mismo ensayo.

## 5. Reproducción

Desde la raíz de `vMAR.ML`, con `vMAR`, `vMAR.MLP` y `vMAR.MLP.RL` como carpetas hermanas:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

En RStudio, con el repositorio original `ML.DSNeuralRNAS/R` disponible **en su propia ubicación independiente**:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding = "UTF-8")
```

Después del `PASS`:

```bash
bash ML_MC_F5/scripts/sha256_MC_F5.sh "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt
```

Consultar la [síntesis F1–F5](ML_META_CONTROL_SINTESIS_F1_F5.es.md) y los protocolos congelados de cada carpeta `ML_MC_F*`.
