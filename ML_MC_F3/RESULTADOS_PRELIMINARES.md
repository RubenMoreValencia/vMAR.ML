# ML-MC-F3 — Acta de resultados locales y validación pendiente

El banco matemático quedó fijado en `cases/01_paired_initial_conditions.csv`:
3 condiciones iniciales, 2 brazos, red MLP 1→1 identidad, 24 actualizaciones
Euler M0 por brazo, pérdida MSE y política histórica reactiva-recursiva.

En el entorno de preparación se confirmó la compilación estricta C23,
`make check` (8/8), biblioteca compartida, y la ejecución real del
consumidor C23 (`vMAR.MLP` + `vMAR` + `vMAR.ML`). Se emitieron **150 estados
M01**, **144 recibos de actualización aplicada** y **3 evaluaciones pareadas
M05**. Una comprobación matemática local, independiente del adaptador y
del motor C, reprodujo las pérdidas, normas y posiciones paramétricas con
error máximo de `4.44e-16`; esta comprobación local **no reemplaza RStudio**.

| Condición | MSE fija final | MSE adaptativa final | Fija − adaptativa |
|---|---:|---:|---:|
| 21 | 0.126309878 | 0.749268460 | −0.622958582 |
| 37 | 0.028857553 | 0.414132998 | −0.385275445 |
| 51 | 0.232015595 | 1.397938460 | −1.165922860 |

**Interpretación:** el motor aplicó realmente las decisiones del
meta-control, pero la configuración adaptativa ensayada tuvo mayor pérdida
final en los tres pares. No debe llamarse mejora, convergencia garantizada,
superioridad causal ni evaluación poblacional. Las semillas funcionan como
identificadores de condiciones iniciales explícitas y no constituyen un
muestreo estadístico amplio.

**Pendiente en la computadora del investigador:** CMake/CTest con AppleClang,
oráculo independiente con los originales R de `ML.DSNeuralRNAS`, figura y
manifiesto SHA-256. Los scripts están incluidos. No se declara aprobado ese
tramo antes de recibir sus resultados de ejecución.

El experimento responde a una pregunta acotada: si es posible verificar una
intervención real, no si una política adaptativa es generalmente mejor.
Extenderlo a redes no lineales, varios datasets y otros motores corresponde
a futuros estudios con sus propios contratos, no a un ajuste retrospectivo
de este banco.
