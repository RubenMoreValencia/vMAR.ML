# ML-MC-F4 — Estudio integrado de decisiones y dinámicas entre motores C23

## Pregunta científica

¿Cómo cambia el efecto **observado** de la política histórica de meta-control
reactiva-recursiva cuando se aplica, sin modificar sus reglas, a dos objetivos
de aprendizaje diferentes del ecosistema vMAR?

F3 está cerrado como antecedente. F4 **conserva** el protocolo supervisado
de F3 y añade un segundo motor que llama realmente a la API pública
`vmar_mlp_rl_train_batch` de `vMAR.MLP.RL` en C23. Los dos motores utilizan
el integrador Euler del núcleo vMAR para el banco controlado; F4 no afirma
una superioridad general de Euler frente a RK4.

| Contrato | Supervisado | RL congelado |
| --- | --- | --- |
| Motor interventivo | `vMAR.MLP` M0 | `vMAR.MLP.RL` C23 |
| Arquitectura | MLP 1→1 identidad | MLP Q 1→2 identidad |
| Datos | tres pares x/y del banco F3 | cuatro transiciones deterministas |
| Pérdida | MSE de regresión | MSE de objetivos completos de Bellman |
| Gradiente | real, sobre MSE | **semi-gradiente** con objetivo congelado en cada paso |
| Métrica adicional | No disponible | TD-RMSE, **no es gradiente** |
| Red objetivo | no procede | congelada durante las 24 actualizaciones |
| Políticas | tasa fija 0,03 versus R reactiva-recursiva | las mismas |
| Semillas | 21, 37, 51 con θ explícito | 21, 37, 51 con θ explícito |
| Presupuesto | 24 actualizaciones cada brazo | idéntico |

Las **seis comparaciones M05** se realizan exclusivamente dentro del mismo
motor, datos, arquitectura, semilla y función objetivo. **Está prohibido
interpretar el MSE supervisado y el MSE de Bellman como una misma escala.**
Entre motores solo se discuten relaciones adimensionales (pérdida / pérdida
inicial; norma del gradiente / norma inicial) y frecuencias/forma de eventos,
sin declarar equivalencia ni superioridad entre dominios.

## Observación, decisión, intervención, evaluación

1. Los dos adaptadores consultan parámetros, pérdida y gradiente reales.
2. `vMAR.ML` clasifica las fronteras F2 y propone una tasa adaptativa.
3. Un adaptador ejecuta un paso auténtico del motor nativo y `vMAR.ML`
   observa y verifica el estado posterior y el desplazamiento de parámetros.
4. M01 conserva las trazas; M02 computa energía descriptiva y desplazamiento
   sobre ellas una vez selladas; M05 compara brazos emparejados **del mismo
   contexto**.

Para RL, el ABI nativo actual confirma éxito de la actualización y tasa
solicitada, pero **no expone el número de evaluaciones del campo**. Se deja
`field_evaluations_known=0`, no se inventa un recuento de evaluaciones.

## CLion / Terminal de macOS

Las carpetas `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` y `vMAR.ML` deben permanecer
hermanas dentro de `vMAR_Proyecto`. Desde la raíz de `vMAR.ML`:

```bash
bash ML_MC_F4/scripts/run_clion_MC_F4.sh
```

Esta ejecución conserva los ensayos de `vMAR.ML`, compila el consumidor
integrado junto con el C23 de `vMAR.MLP.RL`, ejecuta las pruebas y emite:

- `build/mc_f4_states_c.csv` (301 líneas; 300 estados).
- `build/mc_f4_receipts_c.csv` (289 líneas; 288 aplicaciones).
- `build/mc_f4_metrics_c.csv` (289 líneas; 288 cálculos M02).
- `build/mc_f4_evaluation_c.csv` (7 líneas; seis pares M05).

## RStudio R independiente

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/mc_f4_evaluation_c.csv"))
source("ML_MC_F4/reference/run_in_RStudio_MC_F4.R", encoding="UTF-8")
```

El oráculo carga la política histórica original desde `ML.DSNeuralRNAS/R`
(el directorio sigue independiente) y el código histórico Bellman de
`vMAR.MLP.RL/g11r_examples/R/rl.R`. Calcula **independientemente en R**
las pérdidas, semi-gradientes, tasas, parámetros, energía M02 y evaluaciones
pareadas. Comprueba 882 registros (300+288+288+6) con tolerancias explícitas,
genera una figura de cuatro paneles y una tabla de paridad. Reutiliza además
los resultados finales congelados de F3 como control de regresión si están
presentes en `build/`.

## Integridad posterior al PASS en RStudio

```bash
bash ML_MC_F4/scripts/sha256_MC_F4.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
shasum -a 256 -c evidencia/ML_MC_F4/15-sha256.txt
```

El manifiesto exige 23 archivos. El hito no se declarará cerrado mientras
RStudio y la verificación SHA no hayan finalizado satisfactoriamente.

## Interpretación y límites

La muestra sintética es deliberadamente **reducida y reproducible**. El
contraste busca mecanismos y sensibilidad al contexto, no eficacia poblacional
ni generalización clínica. La red objetivo RL es fija y no reproduce todas las
operaciones de un agente Fitted-Q avanzado (replay mutable, cambios de target,
exploración o despliegue de política); precisamente por eso la diferencia de
objetivos matemáticos queda explícita. No se retocan las políticas ni las
semillas según los resultados. El meta-control se puede comportar de forma
favorable, desfavorable o intermedia, y los tres resultados son analizables.
