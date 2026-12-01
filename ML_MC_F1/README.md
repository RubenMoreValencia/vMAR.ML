# ML-MC-F1 - Contratos del meta-control adaptativo R -> C23

Paquete de **diagnostico, especificacion y banco reproducible**, preparado
para incorporarse al proyecto `vMAR.ML` sin alterar los modulos M01-M05.
Su proposito es recuperar cientificamente el meta-control originalmente
implementado en `ML.DSNeuralRNAS` (R), reutilizando los motores propios del
ecosistema vMAR, con integracion Python/FFI prevista para fases posteriores.

Licencia de la entrega: **MIT**, en continuidad con el repositorio principal.
Las fuentes R originales no se duplican dentro de este paquete.

## Los tres entregables

1. [Matriz de equivalencia funcional](01_MATRIZ_EQUIVALENCIA_R_C23.md):
   origen R, formulas, entradas, salidas, reglas, cobertura C23 y divergencias.
2. [Especificacion C23](02_ESPECIFICACION_TECNICA_C23.md):
   configuraciones, decisiones, recibos de ejecucion, adaptadores y ranking.
3. [Banco y procedimiento de validacion](03_BANCO_Y_VALIDACION.md):
   siete CSV congelados, scripts, pruebas y protocolo CLion -> RStudio.

## Comprobacion rapida

Desde la raiz del repositorio `vMAR.ML`, con Python 3 estandar:

```sh
python3 ML_MC_F1/reference/build_f1_bank.py --check
```

En CLion/macOS:

```sh
bash ML_MC_F1/scripts/run_clion_MC_F1.sh
```

En RStudio R (manteniendo las fuentes R en su carpeta original):

```r
source("ML_MC_F1/reference/run_in_RStudio_MC_F1.R", encoding = "UTF-8")
source("ML_MC_F1/reference/run_experiment_in_RStudio_MC_F1.R", encoding = "UTF-8")
```

Despues de RStudio:

```sh
sh ML_MC_F1/scripts/sha256_MC_F1.sh \
  "/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R"
```

**Estados de evidencia**:

- Matriz y contratos: redactados para revision.
- Banco de formulas: verificable con Python estandar (`--check`).
- C23 actual: solo regresion de M01-M05, no implementacion de M06.
- Oraculo R contra banco y experimento piloto R: requieren ejecucion en RStudio.
- Paridad de meta-control R-C23: **pendiente de MC-F2**.

La compatibilidad numerica por politica no implica que dos motores diferentes
compartan gradientes, aleatoriedad, configuraciones efectivamente aplicadas
ni la misma trayectoria de pesos. Esta distincion es un contrato central.
