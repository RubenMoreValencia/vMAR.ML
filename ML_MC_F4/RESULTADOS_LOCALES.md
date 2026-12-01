# ML-MC-F4 — Acta de contraste nativo preliminar

Estado: **C23 ejecutado en el entorno de preparación; AppleClang y RStudio
R–C23 pendientes en la computadora del investigador**. La comprobación
matemática local no sustituye el oráculo histórico independiente R.

El consumidor integrado ejecutó seis comparaciones estrictas M05, 12
trayectorias y **300 estados M01, 288 aplicaciones reales y 288 métricas
descriptivas M02**. La inspección matemática independiente de las 300 filas
reprodujo la pérdida, la norma del gradiente y, cuando correspondía, TD-RMSE
con error absoluto máximo aproximado de `4.44e-16`.

| Contexto | Semilla | Fija final | Adaptativa final | Fija/inicial | Adaptativa/inicial |
|---|---:|---:|---:|---:|---:|
| Supervisado MSE | 21 | 0.126310 | 0.749268 | 0.1370 | 0.8129 |
| Supervisado MSE | 37 | 0.028858 | 0.414133 | 0.0513 | 0.7362 |
| Supervisado MSE | 51 | 0.232016 | 1.397938 | 0.1346 | 0.8108 |
| RL Bellman MSE | 21 | 0.175799 | 0.351803 | 0.4592 | 0.9190 |
| RL Bellman MSE | 37 | 0.177855 | 0.342696 | 0.4790 | 0.9230 |
| RL Bellman MSE | 51 | 0.137081 | 0.268445 | 0.4696 | 0.9197 |

**Interpretación provisional:** en los dos objetivos matemáticos la
política reactiva-recursiva finalizó con una pérdida proporcionalmente
mayor que el control fijo. El fenómeno no prueba un comportamiento
general; ambos objetivos presentan gradientes y escalas distintos. Las
repetidas decisiones de reducción de tasa constituyen un mecanismo
observado y verificable que puede investigarse sin reajustar esta prueba.

No interpretar las pérdidas absolutas de filas supervisadas y RL como
directamente comparables. La columna `Fija/inicial` o `Adaptativa/inicial`
es la métrica descriptiva transversal: **dentro de cada contexto**, valores
menores indican mayor reducción relativa del objetivo definido.

Limitación instrumentativa explícita: la API RL retorna éxito de la
actualización pero no expone el número de evaluaciones del campo. Los
recibos contienen `field_evaluations_known=0`, no un recuento inventado.

Los estados supervisados de las tres semillas reproducen la condición
congelada F3, sin alterarla. Este estudio no evalúa aprendizaje de una
política RL desplegada sobre pacientes ni otro entorno físico: compara
la actualización diferencial de un objetivo Bellman fijo con un MSE
supervisado bajo meta-control C23.
