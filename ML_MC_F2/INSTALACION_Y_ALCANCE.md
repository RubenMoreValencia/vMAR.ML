# Instalación prudente en el proyecto existente

Esta entrega se ha preparado desde las fuentes que Rubén facilitó en
`vMAR_Proyecto.zip` (copia histórica de `vMAR.ML`) y el banco congelado
`ML_MC_F1`. **No se ha modificado automáticamente la copia del Mac.**

Si el repositorio local ha evolucionado desde esa copia, revise primero las
diferencias en `CMakeLists.txt` y `Makefile` antes de sustituirlos. El resto
de los archivos añadidos en F2 tienen nombres nuevos:

- `include/vmar_ml/meta_control.h`
- `src/meta_control.c`
- `tests/test_meta_control.c`
- `tests/emit_meta_control.c`
- `examples/c/03_meta_control.c`
- `ML_MC_F2/` (contratos, ejecutores CLion/RStudio y auditoría)

El `CMakeLists.txt` y el `Makefile` incorporan `src/meta_control.c` en las
bibliotecas estática y compartida, activan una nueva prueba y crean el
emisor del banco. **Conserve sus otros cambios locales** si han aparecido
después del archivo de origen.

## Prueba segura en una carpeta separada

1. Descomprima el paquete completo de fuentes en una carpeta de revisión.
2. Abra esa copia de `vMAR.ML` en CLion; no es necesario reemplazar todavía
   el proyecto principal.
3. Ejecute `bash ML_MC_F2/scripts/run_clion_MC_F2.sh`.
4. En RStudio establezca `setwd()` a esa nueva carpeta, y ejecute
   `ML_MC_F2/reference/run_in_RStudio_MC_F2.R`.
5. Si ambas fases pasan, integre los archivos nuevos en el repositorio
   de desarrollo y contraste los dos archivos de construcción.

El oráculo R solicita la ubicación independiente de
`ML.DSNeuralRNAS/R/ml_control_dinamico.R` si no encuentra la ruta conocida.
No presupone que los dos proyectos estén en una misma carpeta.

## Declaración de evidencia (entorno de preparación)

- Compilador disponible: C23 mediante `cc -std=c2x`, advertencias estrictas.
- Pruebas `make check` y `make shared`: ejecutadas correctamente.
- Emisor C23: 104 casos emitidos; valores comprobados numéricamente contra
  los 104 resultados históricos congelados F1.
- **CMake/CTest y oráculo independiente R: pendientes de ejecutar en CLion y
  RStudio**, porque no estaban disponibles en este entorno de preparación.

La comparación contra expectativas congeladas es una verificación local
útil, pero **no sustituye** al oráculo independiente que ejecuta las
funciones R originales. No se afirma aplicación efectiva de meta-control
al entrenamiento hasta que MC-F3 lo demuestre.
