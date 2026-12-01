# vMAR.ML — Síntesis científica y técnica del meta-control (ML-MC-F1–F5)

**Autoría científica del ecosistema:** Rubén Alexander More Valencia · DSNeuralRNAS / vMAR · 2026.

**Estado:** fases ML-MC-F1–F5 verificadas con la secuencia histórica de contrastes, según los resultados y manifiestos entregados por el investigador. El núcleo M01–M05 y la interfaz FFI original mantienen su independencia; el meta-control interventivo es una ampliación C23 identificada, no una sustitución silenciosa de la semántica observacional.

## Resumen

Se formaliza la transición de `ML.DSNeuralRNAS` en R hacia una capacidad de **meta-control de dinámica de aprendizaje** en `vMAR.ML` C23. La estrategia conserva las reglas históricas como oráculo, separa observación, decisión, aplicación y evaluación, y registra no solo recomendaciones de tasa, sino sus efectos en dos motores C23. El contraste final F5 utiliza dos motores (supervisado y Bellman de objetivos congelados), tres contextos matemáticos (estacionario, forzamiento periódico y cambio único), dos políticas (tasa fija y reactiva-recursiva) y tres condiciones iniciales. Se verificaron 36 trayectorias, 18 pares M05, 900 estados M01, 864 aplicaciones y 864 registros M02/M03; el oráculo independiente R–C23 y los 31 SHA-256 de integridad finalizaron en `PASS`/`OK`, según los registros remitidos por el investigador. Dentro de este banco, la tasa fija obtuvo menor pérdida final y nominal en los 18 pares. La evidencia muestra **intervención efectiva y una limitación contextual de la política reactiva-recursiva**, no inutilidad general del meta-control.

**Palabras clave:** sistemas dinámicos, meta-aprendizaje, control adaptativo, paridad R–C23, observabilidad, aprendizaje supervisado, Bellman, trazabilidad.

## 1. Problema científico y distinciones conceptuales

El núcleo M01–M05 documenta procesos de aprendizaje, pero **observar o clasificar una frontera no equivale a actuar**. Por eso el traslado de la teoría R a C23 exigió verificar, como contratos separados:

1. **Observación:** datos reales del motor en instantes explícitos; pérdida, norma de gradiente, parámetros, tasa y procedencia.
2. **Clasificación y decisión:** reglas y precedencias históricas para diagnosticar un evento y proponer una acción de meta-control.
3. **Intervención:** un adaptador del motor recibe la tasa y realiza una actualización efectiva, verificando su aceptación y resultado.
4. **Evaluación retrospectiva:** pares comparables bajo semilla, arquitectura, definición de pérdida, objetivo y presupuesto declarados.
5. **Explicación dinámica:** separar cambios producidos por el algoritmo de cambios exógenos de la función objetivo, sin atribuir causalidad automática a correlaciones entre fronteras y resultados.

Esta distinción recupera una tesis metodológica del ecosistema DSNeuralRNAS: el aprendizaje se estudia como **evolución observada y contextualizada de estados**, mientras que la política de intervención constituye una capa diferente, explícita y auditable.

## 2. Secuencia de correspondencia y contratos F1–F5

| Hito | Pregunta y aporte | Implementación/artefactos | Validación reportada | Frontera de interpretación |
| --- | --- | --- | --- | --- |
| **F1 — Auditoría R** | ¿Qué reglas de meta-control existían realmente? | Matriz de correspondencia, ecuaciones de tasas y acciones, banco congelado y experimento R de cuatro brazos | Oráculo R fuente: 110 comprobaciones PASS | No existía intervención C23 ni paridad de meta-control |
| **F2 — Decisión C23** | ¿Puede C23 reproducir clasificación, tasas, secuencias y puntuaciones originales? | `meta_control.h/.c`, banco de decisiones/fronteras/secuencias/rankings | Oráculo R–C23 PASS: 104 comprobaciones | Proponer η no equivale a aplicarla |
| **F3 — Aplicación real** | ¿El adaptador actualiza los parámetros de un motor nativo y registra qué ocurrió? | `meta_execution.h/.c`, consumidor de `vMAR.MLP`, 3 pares, 150 estados, 144 recibos | CTest 11/11 y consumidor 16/16; R–C23 PASS; 19 SHA OK | Un motor y un objetivo supervisado, sin generalización |
| **F4 — Cruce de motores** | ¿Cómo se comportan las mismas reglas ante funciones objetivo diferentes? | `vMAR.MLP` + `vMAR.MLP.RL`, 6 pares, 300 estados, 288 recibos y 288 registros M02 | Consumidor C23 17/17; R–C23 PASS; 23 SHA OK | Solo comparar pérdidas **dentro** de un motor |
| **F5 — Sensibilidad contextual** | ¿Qué cambia bajo evolución regular, periódica y con cambio de régimen? | 36 trayectorias, 18 pares, 900 M01, 864 recibos, 864 M02/M03; salto exógeno y sonda fija | C23 17/17 + núcleo 11/11; R–C23 PASS; 31 SHA OK | Los cambios de objetivo son exógenos y el banco es finito |

**Precisión histórica:** F1 certifica la fuente R, no paridad C23 inexistente en esa fase; F2 certifica reglas puras, no su aplicación. Las capacidades nuevas se incorporaron sucesivamente y los oráculos de fases posteriores no reescriben resultados anteriores.

### 2.1. Correspondencia funcional R–C23

La matriz `ML_MC_F1/01_MATRIZ_EQUIVALENCIA_R_C23.md` documenta las funciones históricas `ml_definir_politica_control`, `ml_clasificar_accion_control`, `ml_calcular_eta_adaptativa`, las reglas de frontera, los planes, grillas y rankings. El perfil `legacy_r_meta_control_0_1_0` conserva:

- Los eventos y su precedencia de decisiones R; `regimen` es observación auxiliar y no altera la acción cuando la tabla histórica decide solo por `evento_frontera`.
- La diferencia entre **modo local** (referencia η base) y **modo recursivo** (referencia η anterior).
- Los límites de tasa y factores multiplicativos originales, sin reoptimización ex post.
- La separación entre ranking/descripción de planes y ejecución efectiva en el motor.

No se reclama que todo el catálogo histórico de optimización, Pareto o búsqueda de configuraciones se haya convertido en un único entrenador general del núcleo C23. Las equivalencias deben citar el contrato y el hito realmente demostrado.

## 3. Formalización matemática del ciclo interventivo

Sea \(\theta_k\) el vector de parámetros aceptado en la iteración \(k\), \(L_k(\theta)\) la función objetivo en el contexto vigente y \(g_k=\nabla_\theta L_k(\theta_k)\), o el **semi-gradiente** pertinente cuando el objetivo Bellman se congela en el paso.

**Observación y decisión histórica:**

\[
o_k=(L_k,\|g_k\|_2,\|\theta_k-\theta_{k-1}\|_2,\eta_{k-1},\text{metadatos});\qquad
e_k=D(o_k,o_{k-1};\tau);\qquad
\eta_k=\operatorname{clip}\bigl(\eta_{\rm ref,k}\,f_{\pi}(e_k),\eta_{\min},\eta_{\max}\bigr).
\]

En el modo recursivo, \(\eta_{\rm ref,k}=\eta_{k-1}\). La clasificación respeta las reglas históricas de `ml_clasificar_frontera_en_linea`; la decisión de política está implementada por `meta_control.c`.

**Aplicación efectiva:**

\[
\theta_{k+1}=U_{\rm motor}(\theta_k,\eta_k,\mathcal{B}_k),
\]

donde el adaptador solo certifica la aplicación cuando el motor confirma el paso y devuelve estado posterior coherente. Los recibos registran tasa solicitada/efectiva, acción, estado pre/post, aceptación, pérdida, gradiente y desplazamiento. Las llamadas a motores hermanos se sitúan en los consumidores de F3–F5; el núcleo `vMAR.ML` **no incorpora las bibliotecas MLP/RL como dependencias obligatorias**.

**Métricas observacionales:**

\[
\Delta L_k=L_k-L_{k-1},\quad
\Delta\theta_k=\|\theta_k-\theta_{k-1}\|_2,\quad
E_k=L_k+\alpha\|g_k\|_2^2.
\]

La energía \(E_k\) es un **proxy descriptivo de aprendizaje**, no energía física ni función de Lyapunov demostrada. M03 clasifica regímenes y fronteras con precedencias y umbrales explícitos; en F5 se computa retrospectivamente **después de sellar la traza**, sin introducir sus etiquetas futuras en el controlador.

**Comparación M05:** se evalúan pérdidas finales entre dos recorridos congelados solo si el contrato de comparabilidad coincide en datos, arquitectura, objetivo, presupuesto, semilla y contexto. La diferencia \(L_{\rm fija}-L_{\rm adaptativa}\) es descriptiva y su signo no prueba significación estadística ni un efecto clínico.

## 4. El estudio integrado F5: tres contextos, un solo banco

La perturbación externa predeclarada \(d_k\) modifica las etiquetas supervisadas o recompensas RL, manteniendo los demás factores del ensayo:

\[
d_k=\begin{cases}
0 & \text{regular},\\
0.35(-1)^{\lfloor(k-1)/3\rfloor} & \text{periódico},\\
0\ (k\le12),\ 0.70\ (k\ge13) & \text{cambio único}.
\end{cases}
\]

La comparación se construye como producto **2 motores × 3 contextos × 2 políticas × 3 semillas**, con 24 actualizaciones por trayectoria. Para no confundir variación del contexto con intervención, F5 mide:

\[
J_k=L_k(\theta_{k-1})-L_{k-1}(\theta_{k-1}),\qquad
U_k=L_k(\theta_k)-L_k(\theta_{k-1}),\qquad
\Delta L_k=J_k+U_k.
\]

`external_loss_jump` registra \(J_k\); `update_loss_delta`, \(U_k\). `nominal_probe` evalúa todos los estados sobre el **objetivo original fijo** \(L_0\), para hacer visible qué se conserva durante cambios de contexto. El valor final de M05 compara el mismo objetivo vigente dentro de cada par; la sonda nominal responde una pregunta diferente y complementaria.

### 4.1. Hallazgos y datos agrupados

Promedios descriptivos de las **tres semillas por grupo**, calculados a partir del CSV nativo emitido por C23 (las pérdidas supervisadas y Bellman no comparten unidad de escala):

| Motor | Contexto | Pérdida final fija | Pérdida final adaptativa | Sonda nominal final fija | Sonda nominal final adaptativa |
| --- | --- | ---: | ---: | ---: | ---: |
| MLP supervisado | regular | 0.129061 | 0.853780 | 0.129061 | 0.853780 |
| MLP supervisado | periodic | 0.190490 | 0.806381 | 0.133094 | 0.841991 |
| MLP supervisado | switch | 0.285320 | 1.703765 | 0.213788 | 0.853745 |
| Bellman congelado | regular | 0.163579 | 0.320981 | 0.163579 | 0.320981 |
| Bellman congelado | periodic | 0.138332 | 0.238078 | 0.164711 | 0.309642 |
| Bellman congelado | switch | 0.457869 | 0.841783 | 0.132316 | 0.320984 |

Se confirma **18/18 pares** con menor pérdida final y nominal de tasa fija η=0,03. La política reactiva-recursiva presentó tasas medias cercanas a `0.003075–0.004200`. En las 864 actualizaciones, el cambio de pérdida dentro de cada paso fue no positivo. Los incrementos de pérdida entre estados en los contextos no estacionarios pueden proceder de perturbaciones exógenas: 42 saltos periódicos por motor y seis saltos de cambio único por motor (sumando políticas y semillas).

Los regímenes `oscilacion` también aparecen en el protocolo de cambio único; M03 responde a cambios de signo dentro de su ventana, **no** acredita un ciclo oscilatorio persistente. El contraste no permite afirmar que el controlador predice un cambio ni que una frontera identifica causalmente una pérdida de rendimiento.

### 4.2. Qué se puede afirmar y qué no

**Se puede afirmar:** el ciclo observa–decide–aplica–verifica funciona sobre dos motores nativos; las reglas históricas tienen correspondencia validada; F5 distingue los efectos de la actualización del forzamiento externo; en las 18 condiciones declaradas la tasa fija alcanzó menor pérdida final y nominal.

**No se puede afirmar:** que la tasa fija domine para toda arquitectura o paisaje no convexo; que el meta-control nunca favorezca la estabilidad; que el recuento de regímenes identifique mecanismos físicos; que la RL congelada equivalga a un `FittedQAgent` completo con exploración, *replay* y actualización de red objetivo; ni que el estudio pruebe eficacia clínica. No se debe sumar MSE supervisado y MSE Bellman como si fueran la misma magnitud.

**Pregunta pendiente, sin crear una fase artificial:** para identificar condiciones favorables de meta-control se requeriría un diseño nuevo con otra clase matemática de paisaje o restricciones explícitas de estabilidad, definido **antes** de mirar resultados. El cierre F5 no necesita reabrirse ni retocar tasas, semillas o umbrales.

## 5. Arquitectura pública e interoperabilidad

| Capa | Papel | Interfaz / estado |
| --- | --- | --- |
| `vMAR.ML` M01–M05 | Observación, trazas, métricas, regímenes, base aprendida, evaluación retrospectiva | Núcleo C23; FFI 1.0 y Python `ctypes` existentes de F4 |
| `meta_control.h/.c` | Diagnóstico en línea y cálculo puro de tasa/acción histórica | API **C23** adicional validada en F2 |
| `meta_execution.h/.c` | Contrato de aplicación/recibo sobre adaptador del motor | API **C23** adicional validada en F3–F5 |
| Consumidores `ML_MC_F3/F4/F5` | Integración con `vMAR.MLP` y `vMAR.MLP.RL` y bancos congelados | Ejemplos y ejecutables externos al kernel; repos hermanos requeridos |
| Python/R de terceros | Consumo de capa pública | El `ctypes` publicado previamente cubre M01–M05; **no debe presumirse** exposición Python automática de las nuevas funciones interventivas ni un nuevo paquete R `.Call` |

Así, el repo se puede publicar como **fuente reproducible C23** bajo MIT conservando una diferencia importante: la existencia de símbolos C23 de meta-control **no garantiza** un ABI transversal estabilizado ni distribución de ruedas binarias. La extensión futura de bindings deberá declararse y probarse por separado, sin convertirla en condición para preservar F1–F5.

## 6. Evidencias y método de reproducción

La auditoría F5 se encuentra resumida en [ML_MC_F5_CIERRE_AUDITADO.md](ML_MC_F5_CIERRE_AUDITADO.md). Cada carpeta `ML_MC_F1` a `ML_MC_F5` conserva contratos, fuentes, banco, guías, scripts de CLion/RStudio y SHA-256. Las fuentes R originales **no se incorporan como copia al repositorio**: se seleccionan desde el proyecto externo `ML.DSNeuralRNAS/R`, preservando independencia del oráculo. F4/F5 también utiliza la referencia R propia de `vMAR.MLP.RL`.

```bash
# Terminal de CLion, desde vMAR.ML y con los repositorios hermanos disponibles
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

```r
# Consola de RStudio R
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R", encoding = "UTF-8")
```

```bash
bash ML_MC_F5/scripts/sha256_MC_F5.sh "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
shasum -a 256 -c evidencia/ML_MC_F5/15-sha256.txt
```

Los archivos `build/`, `build-mc-f*/`, `evidencia/` y entornos virtuales son artefactos **locales de ejecución** excluidos del código fuente versionado; deben conservarse externamente si se requiere reproducir exactamente el manifiesto de 31 huellas original.

## 7. Contribución y conclusión integradora

La contribución técnica es una separación verificable entre **diagnóstico matemático, decisión de política y efecto motor real**. La contribución científica es mostrar por qué la variación de pérdida observada debe descomponerse cuando cambia el objetivo y por qué la clasificación de fronteras, aunque informativa, no demuestra por sí misma mecanismos causales. La evidencia disponible caracteriza una limitación específica de la política reactiva-recursiva: su tasa reducida produjo menor avance final en este banco frente a una tasa fija que también descendió dentro de cada paso. Esta observación **abre** posibilidades de explicación y contraste contextual sin reescribir el resultado.

En la filosofía vMAR, el control no se declara correcto por actuar, ni incorrecto por un único indicador; se evalúa con **trazas, parámetros, contexto, recibos y comparabilidad explícita**. Esa es la base consolidada para extender el ecosistema y para discutir sus aportes en trabajos científicos.
