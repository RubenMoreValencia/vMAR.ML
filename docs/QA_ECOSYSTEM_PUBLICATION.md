# QA — C23 0.1.0 / Python 0.1.0.dev2

2026-12-02, Linux/Clang 17/CMake 3.31.6.

- CTest 11/11 PASS. Los 21 archivos nativos y encabezados coinciden byte por byte con O.5-F56.
- Auditoría Git: las fuentes nativas, cabeceras, Python anterior a dev2, pruebas y bancos científicos coincidían con el `main` remoto.
- Incidencia reproducida: el consumidor Python anterior rechazaba la biblioteca CMake Linux versionada tras resolver el enlace `libvmar_ml.so` a `libvmar_ml.so.0.1.0`.
- Corrección: acepta sufijos `.so` con componentes numéricos; conserva verificación ABI y ruta explícita. Python dev2 añade una prueba con una biblioteca real versionada, un enlace y rechazo de sufijo inválido.
- unittest 8/8 PASS tanto en la biblioteca compilada como en la instalada por CMake.
- Integración con Prototypes e Image PASS. No se modifican algoritmos nativos, ABI ni contratos M01–M05/meta-control.

No se ha ejecutado la nueva corrección en macOS ni CI remota. El archivo de dependencia congelado de Image contiene Python dev1; Image no emplea ese wrapper y consume directamente el núcleo ML.
