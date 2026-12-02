# vMAR.ML

**Interoperabilidad con Image — 0.1.0.** Image 0.4.12 utiliza `vmar_ml_norm2` para observar revisiones visuales confirmadas y contrastar distancias. No depende de Image ni cambia M01–M05/meta-control. Véase [contrato](docs/IMAGE_INTEROPERABILITY.md).

**Documentación:** [English](README.md) · Español (este archivo).
**Licencia:** [MIT](LICENSE) — © 2026 Rubén Alexander More Valencia.
**Alcance:** código fuente C23 y consumidor Python experimental; todavía
sin paquete R `.Call`, ruedas binarias públicas ni ABI estable.

Biblioteca científica C23 para observar y evaluar el aprendizaje como proceso
dinámico, dentro del ecosistema DSNeuralRNAS.

## Estado actual: ML-MC-F1–F5 integrado y auditado

`vMAR.ML` incorpora, además del núcleo observacional y evaluativo **M01–M05**,
una extensión **C23 de meta-control** que distingue clasificación, decisión,
intervención efectiva y evaluación. La política original de
`ML.DSNeuralRNAS` en R conserva su identidad y sirve de **oráculo independiente**.
Los adaptadores experimentales aplican tasas reales a dos motores C23 del
ecosistema sin convertirlos en dependencias obligatorias de la biblioteca.

| Etapa | Evidencia comunicada |
| --- | --- |
| **ML-MC-F1–F2** | 110 comprobaciones R originales y 104 verificaciones R–C23 de reglas de decisión: PASS |
| **ML-MC-F3** | Aplicación auténtica a `vMAR.MLP`, recibos, comparación pareada y oráculo independiente: PASS |
| **ML-MC-F4** | Mismo meta-control sobre `vMAR.MLP` y `vMAR.MLP.RL`, seis pares: PASS |
| **ML-MC-F5** | Descenso regular, perturbaciones periódicas y cambio de objetivo: **17/17 CTest** del consumidor, **11/11 CTest** del núcleo, oráculo independiente **R–C23 PASS** y **31/31 SHA-256 OK** |

El banco congelado F5 consta de **36 trayectorias**, **900 estados M01**,
**864 recibos de aplicación**, **864 métricas M02/M03** y **18 pares M05**.
En sus **18 pares**, la tasa fija η = 0,03 obtuvo menor pérdida final y
menor pérdida en una referencia nominal fija que la política histórica
reactiva-recursiva. Esta observación identifica una **limitación contextual**
de la política ensayada, no una jerarquía universal de métodos.

Documentos científicos y de trazabilidad:

- [Síntesis científica y técnica F1–F5](docs/ML_META_CONTROL_SINTESIS_F1_F5.es.md).
- [Síntesis técnica en inglés](docs/ML_META_CONTROL_SYNTHESIS_F1_F5.md).
- [Acta de cierre auditado de ML-MC-F5](docs/ML_MC_F5_CIERRE_AUDITADO.md).
- [Protocolo reproducible de F5](ML_MC_F5/README.es.md).

Con `vMAR`, `vMAR.MLP`, `vMAR.MLP.RL` y `vMAR.ML` como carpetas hermanas,
la secuencia habitual comienza en la terminal de CLion:

```bash
bash ML_MC_F5/scripts/run_clion_MC_F5.sh
```

Después se ejecuta en RStudio `source("ML_MC_F5/reference/run_in_RStudio_MC_F5.R")`
y se verifican las 31 huellas como indica el protocolo. El código Python
`ctypes` existente continúa cubriendo **M01–M05**; la exposición de los
nuevos contratos interventivos a Python/R sigue siendo una funcionalidad
separada por formalizar, sin afectar el cierre C23.

## Referencia histórica: núcleo F3 y desarrollo F4.1–F4.2

Este paquete incorpora el núcleo observacional/evaluativo M01–M05,
verificado progresivamente mediante F3.1–F3.4:

- **M01:** estados confirmados, resúmenes de propuestas, rechazo sin mutación
  de la trayectoria, metadatos de procedencia y retención opcional de θ.
- **M02:** variación de pérdida, norma euclidiana, desplazamiento paramétrico,
  energía descriptiva y reducción relativa.
- **M03:** clasificación del perfil R `legacy_r_0_1_0` con umbrales explícitos,
  precedencia histórica, detección de oscilación y fronteras descriptivas con
  severidad, sin activar controles.
- **M04:** base dinámica aprendida como registro observacional de variables
  heterogéneas, con copia profunda de trazas selladas, identidad BO, unidades,
  relojes separados y máscaras de disponibilidad.
- **M05:** evaluación retrospectiva de dos ejecuciones congeladas, con
  comprobación previa de datos, arquitectura, pérdida, división, integrador,
  presupuesto y semilla; diferencia descriptiva solo si existe comparabilidad.
- **R independiente:** oráculos distintos para M02, M03 y M04, con fuentes R
  históricas originales y comparación contra CSV emitidos en C23.

Los acoplamientos generales entre variables siguen fuera del núcleo. En el
alcance **original de F3** no existía control interventivo; las fases
**ML-MC-F2–F5** incorporaron posteriormente las decisiones, su aplicación
real y el contraste intermotor. Los motores `vMAR.MLP` y `vMAR.MLP.RL`
continúan siendo dependencias **opcionales de los consumidores**, no del
núcleo autónomo de `vMAR.ML`.

## Compilación

En Linux o macOS con compilador C23 y `make`:

```sh
make check
```

F3.1 y F3.2 ya fueron validadas por el investigador con AppleClang y RStudio.
F3.3 alcanzó **4/4 pruebas CTest** y paridad estructural R según los resultados
presentados por el investigador. F3.4 también logró **5/5 pruebas CTest** y
su oráculo independiente R–C23 aprobó siete casos con salida cero. Se creó
un registro SHA-256 de cuatro líneas; sus valores concretos no se examinaron
directamente desde este entorno.

Para comprobar el oráculo independiente R–C23 con el repositorio histórico
`ML.DSNeuralRNAS` fijado en el commit
`556c75ab7539e98ef887c47e88b3f10e5238e9dd`:

```sh
make oracle R_ORACLE_FILE=/ruta/ML.DSNeuralRNAS/R/ml_componentes_dinamicos.R
```

### Oráculo de F3.2 en RStudio (carpetas separadas)

Desde la Terminal de CLion, en la carpeta `vMAR.ML`:

```sh
make build/emit_regimes
./build/emit_regimes > build/regimes_c.csv
```

En RStudio, establecer primero el directorio de `vMAR.ML` y ejecutar:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
source("reference/run_in_RStudio_F3_2.R", encoding = "UTF-8")
```

Se abrirán **dos diálogos**: elegir los archivos
`ml_regimenes_aprendizaje.R` y `ml_fronteras_correccion.R` de la instalación R
histórica, aunque estén en otra carpeta (`Desktop/SYJ`, por ejemplo). El
resultado, confirmado posteriormente por el investigador, es:

```text
R–C23 independent M03 oracle PASS, rows=14, profile=legacy_r_0_1_0
Codigo de salida: 0
```

El proceso conserva `evidencia/F3_2/05-paridad-r-c23.log` y la información de
la sesión R. Esta paridad F3.2 fue confirmada posteriormente por el
investigador con 14 estados y código de salida cero.

### Oráculo estructural F3.3 en RStudio (una selección de archivo)

En Terminal de CLion, desde `vMAR.ML`:

```sh
make build/emit_base
./build/emit_base > build/base_c.csv
```

En RStudio:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
source("reference/run_in_RStudio_F3_3.R", encoding = "UTF-8")
```

Se abrirá un único selector para elegir el archivo histórico
`/Users/rubenmorevalencia/Desktop/SYJ/ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R`.
El resultado, confirmado posteriormente por el investigador, es:

```text
R–C23 independent M04 STRUCTURAL oracle PASS, variables=2, dimensions=1+2
Codigo de salida: 0
```

Esta prueba contrasta el registro y la procedencia de dos variables con
dimensiones distintas. No prueba equivalencia de algoritmos de entrenamiento
ni demuestra acoplamiento entre variables. Los registros se conservan en
`evidencia/F3_3/` al ejecutar el protocolo. La secuencia completa figura en
`docs/F3_3_VALIDATION.md`.

La lectura C23 de `vmar_mlp_dynamic_step` requiere atención: su
`gradient_norm_before` corresponde al estado anterior, mientras que
`loss_after` describe el estado posterior aceptado. El adaptador deberá
recalcular la norma del gradiente posterior o señalarla como ausente. No
mezclaremos mediciones de tiempos diferentes en un único registro.

Las guías y evidencias están en `docs/F3_1_VALIDATION.md`,
`docs/F3_2_VALIDATION.md`, `docs/F3_3_VALIDATION.md` y
`docs/F3_4_VALIDATION.md`. Las pruebas R no se
declararán aprobadas si no se ejecutan. Este apartado reproduce el protocolo
histórico de F3; la publicación actual se realiza en el repositorio
`RubenMoreValencia/vMAR.ML`.

### F3.4 — Evaluación retrospectiva M05 y oráculo independiente

El archivo público `include/vmar_ml/evaluation.h` introduce
`vmar_ml_evaluate_offline()`. Una diferencia menor de pérdida entre dos
ejecuciones es **descriptiva**, nunca una prueba causal. La referencia R
histórica genera planes y rankings; para no romper el alcance F2, M05 no
reproduce esos mecanismos interventivos. El oráculo comprueba por separado
las reglas observacionales aprobadas y conserva el archivo histórico.

En la **Terminal CLion**, generar las siete comparaciones congeladas:

```sh
make check
make build/emit_evaluation
./build/emit_evaluation > build/evaluation_c.csv
```

En **RStudio**, usando las dos carpetas ya conocidas y sin escribir rutas
manuales del módulo R:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ML")
stopifnot(file.exists("build/evaluation_c.csv"))
source("reference/run_in_RStudio_F3_4.R", encoding = "UTF-8")
```

Seleccione `ml_evaluacion_politicas_control.R` en
`Desktop/SYJ/ML.DSNeuralRNAS/R/`. El script conserva las pruebas y la sesión
en `evidencia/F3_4/`. Consulte la secuencia completa, los comandos CMake,
CTests, los SHA y los criterios de aceptación en `docs/F3_4_VALIDATION.md`.

## Cierre consolidado F3 y preparación de F4

El alcance funcional M01–M05 de F3 se considera **cerrado según las
evidencias reportadas por el investigador**. El documento
`docs/F3_CONSOLIDATED_CLOSURE_2026-11-28.md` registra las pruebas realizadas,
los límites de correspondencia R–C23 y las verificaciones que todavía
serán necesarias para publicar una biblioteca con ABI estable.

La especificación F4 se conserva en
`docs/F4_TECHNICAL_SPEC_2026-11-28.md`. **F4.1 ya incorpora código C23**
para construir una biblioteca dinámica y una interfaz FFI versionada con
identificadores seguros y datos copiados. En este entorno Linux pasaron las
seis suites C23 y una prueba de enlace dinámico. **Posteriormente el
investigador confirmó en su Mac:** CTest 7/7, Make 6/6, instalación CMake,
símbolos FFI, oráculo M05 PASS y ocho archivos registrados por SHA-256.
El consumidor R (F4.3) continúa pendiente.

Desde la Terminal CLion:

```sh
make check
make shared
make build/example_ffi_smoke
./build/example_ffi_smoke
```

Se espera `ffi_abi=1.0 features=31 run=ffi-demo states=1` si el ejemplo
termina correctamente. La interfaz FFI actual exige llamadas serializadas:
su registro de recursos aún no es seguro para concurrencia.

La secuencia exacta **CLion Terminal → RStudio → SHA-256** está en
`docs/F4_1_VALIDATION.md`. El script
`reference/run_in_RStudio_F4_1.R` permite seleccionar el módulo R original
desde `Desktop/SYJ/ML.DSNeuralRNAS/R/`, sin mover carpetas y sin alterar
las evidencias anteriores.

### Primer ejemplo C23 ejecutable

```sh
make build/example_evaluate_frozen
./build/example_evaluate_frozen
```

El código en `examples/c/01_evaluate_frozen.c` crea dos ejecuciones
sintéticas congeladas, las compara descriptivamente y libera sus recursos.
`examples/c/02_ffi_smoke.c` incluye además un primer consumidor C de la
capa FFI. `examples/README.md` detalla ambos ejemplos C y los dos ejemplos
Python ya ejecutables con una biblioteca nativa compatible.

### F4.2 — Consumidor Python en desarrollo

El directorio `python/src/vmar_ml/` contiene la interfaz `ctypes` para
M01–M05, sin recalcular algoritmos C23. Valida ABI, tamaños de estructuras,
versiones y máscaras; conserva el dato ausente como `None`, diferente de
`0.0`, y gestiona la liberación de recursos. En Linux/Python 3.12 pasó
siete pruebas de integración reales y dos ejemplos. El investigador
confirmó también macOS/Python 3.13.0 con siete `unittest`, siete `pytest`,
ambos ejemplos y el oráculo independiente R–C23 M05. Falta generar el
manifiesto SHA-256 de F4.2 para cerrar el registro documental.

La secuencia completa —**CLion Terminal → Python → pruebas → RStudio →
SHA-256**— figura en `docs/F4_2_VALIDATION.md`. El archivo
`reference/run_in_RStudio_F4_2.R` conserva el oráculo R histórico en
su carpeta independiente de `Desktop/SYJ/`.

### Revisión de la publicación

`docs/F4_PUBLICATION_AUDIT_2026-11-29.md` es el registro histórico de la
preparación F4. El repositorio público
`https://github.com/RubenMoreValencia/vMAR.ML` ya existe y conserva la
licencia **MIT**, guías y fuentes. La integración F1–F5 es una actualización
de **código fuente**; no significa que existan paquetes nativos universales
en PyPI o CRAN.

Antes de publicar se deberá completar
`docs/PUBLICATION_READINESS.md`: versionado y compatibilidad ABI,
documentación de API, referencias científicas, paquetes Python/R, pruebas
de instalación y evidencias reproducibles. **No se han publicado nuevos
paquetes binarios universales ni una distribución PyPI/CRAN.**

La secuencia de revisión y comprobación de **F4.0** —Terminal CLion, cinco
pruebas C23, ejemplo de uso, RStudio con el módulo histórico en su carpeta
separada y nuevas huellas SHA-256— está en
`docs/F4_0_REVIEW_VALIDATION.md`. Sus registros se guardarán en
`evidencia/F4_0/` para no alterar los respaldos cerrados de F3.
