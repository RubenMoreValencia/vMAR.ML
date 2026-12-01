# ML-MC-F1 / Entregable 2 - Especificacion tecnica del meta-control C23

**Version del contrato propuesto:** `mc_contract_v1`.
**Perfil R de compatibilidad:** `legacy_r_meta_control_0_1_0`.
**Fase:** especificacion previa a implementar el nucleo C23.

## 1. Objetivo y separacion de responsabilidades

Ampliar `vMAR.ML` para **observar -> decidir -> aplicar -> volver a
observar -> evaluar**. El nucleo M01-M05 permanece estable y observacional.
Las decisiones no son parte del significado de M03 y la comparacion de M05
no se convierte implicitamente en seleccion de una politica.

Tres contratos acoplables, sin crear un motor neuronal duplicado:

1. **Decision pura:** dato el estado y una politica, devolver una decision de
   control reproducible sin actualizar pesos.
2. **Aplicacion mediante adaptador:** el motor propietario del entrenamiento
   aplica una decision, reporta la actualizacion efectiva y su evidencia.
3. **Evaluacion experimental:** coordinar resultados de configuraciones
   comparables, obtener indicadores, ranking y soluciones de Pareto.

Las politicas `conservadora`, `reactiva`, `agresiva` y los modos `local`,
`recursivo` son valores del perfil historico; el API futuro debe admitir
perfiles/estrategias adicionales con identificacion explicita.

## 2. Contratos matematicos

**Observacion pre-paso:**

`z_k = (L(theta_k), dL_k, ||grad L(theta_k)||_2,
||theta_k - theta_(k-1)||_2, provenance)`.

**Clasificacion:** `event_k = f_frontier(z_k, thresholds, rule_profile)`.

**Control:**

`eta_ref = eta_base` en modo `local`;
`eta_ref = eta_previous` en modo `recursivo`.

`eta_next = max(eta_min, min(eta_ref * factor(event_k, policy), eta_max))`.

**Aplicacion efectiva por el motor:**

`theta_(k+1) = motor.update(theta_k, grad_k, eta_next, optimizer_state)`.

Para reproducir **exactamente** el algoritmo R de descenso de gradiente:
`theta_(k+1) = theta_k - eta_next * grad_k`. Para otros motores,
`motor.update` puede poseer semantica diferente; se debe especificar,
incluidos momentum, objetivo temporal y estado del optimizador.

**Evaluacion:**

`E_j = (configuration_j, seed_j, dataset_j, trace_j, indicators_j,
ranking_criteria)`; `rank(E_1,...,E_m)` solo sobre criterios declarados y
comparabilidad confirmada. Las comparaciones no se interpretan como prueba
causal sin un diseno experimental que la sustente.

## 3. Modelos de datos publicos propuestos

No se crean aun cabeceras ni simbolos de biblioteca: se fijan campos
normativos para una revision de interfaz C23/FFI posterior. Nombres ingleses
y tipos C portables; textos de salida humanos pueden estar localizados.

### `mc_policy_config_v1`

| Campo | Tipo previsto | Regla |
| --- | --- | --- |
| `struct_size`, `api_version`, `profile_id` | `size_t`, entero, enum/string estable | handshake de compatibilidad, tamano exacto |
| `policy_id`, `eta_mode` | enums versionados | enum valido; sin valores ambiguos |
| `eta_base`, `eta_min`, `eta_max` | `double` | finitos, positivos, `eta_min < eta_max` |
| `factor[8]` | `double[8]` | finitos y positivos; mapa de eventos estable |
| `tol_delta`, `tol_grad_high`, `tol_grad_low`, `tol_velocity_low` | `double` | umbrales finitos, no negativos |
| `rule_profile`, `score_profile` | enum/string versionado | obligatorio para repetir reglas historicas |

### `mc_observation_v1`

| Campo | Tipo previsto | Regla |
| --- | --- | --- |
| `run_id`, `config_id`, `source_engine`, `source_revision` | cadenas copiadas por el receptor | procedencia no vacia |
| `k`, `parameter_count` | `size_t` | estado y dimension identificables |
| `loss`, `previous_loss`, `gradient_norm`, `parameter_velocity` | `double` | finitud y presencia explicita, no cero como valor ausente |
| `eta_previous`, `time_learning` | `double` | unidad semantica identificada |
| `present` | mascara | ausencia distinguible de 0.0 |

El estado observable `k` es **pre-actualizacion** cuando se utiliza para
decidir; M01 puede conservar un estado confirmado **post-actualizacion**.
El adaptador debe declarar la relacion temporal y no desplazar la serie.

### `mc_decision_v1`

`k`, `rule_id`, `event_id`, `regime_id`, `action_id`, `eta_reference`,
`factor`, `eta_proposed`, `reason_code`, `policy_profile`, `provenance`.

**Invariante:** la decision propuesta no equivale a una accion ejecutada.
Para ello se conserva una segunda estructura `mc_application_receipt_v1`:
`decision_id`, `motor_id`, `accepted`, `eta_applied`, `theta_before_hash`,
`theta_after_hash`, `step_id`, `error_code`.

### `mc_experiment_arm_v1`

`arm_id`, `config_id`, `seed`, `initial_parameter_fingerprint`,
`data_fingerprint`, `architecture_id`, `loss_id`, `optimizer_id`,
`budget`, `trace_id`, `measurement_clock`, `outcome_metrics`.

**Invariante:** un score no sustituye la comprobacion de comparabilidad.
Las tasas de cambio de eta se calculan sobre las decisiones **aplicadas**
y no solo sobre las sugeridas.

## 4. Operaciones candidatas (sin ABI comprometido)

| Interfaz candidata | Entrada | Salida | Efecto |
| --- | --- | --- | --- |
| `mc_policy_defaults` | perfil, tipo | configuracion | puro |
| `mc_classify_online` | observacion, umbrales | evento y regimen | puro |
| `mc_decide` | politica, observacion o evento, eta previa | decision | puro |
| `mc_grid_generate` | dominios declarados, orden | lista de configuraciones | puro |
| `mc_score_arms` | cohortes comparables, perfil de score | puntuaciones y orden | puro |
| `mc_pareto_arms` | indicadores, sentidos de optimizacion | frente no dominado | puro |
| `mc_apply_with_adapter` | decision, callbacks del motor, estado | recibo de aplicacion | **interventivo** |

No interpretar estos nombres como funciones actualmente publicadas en
`vMAR.ML`; son contratos de diseno.

## 5. Contrato del adaptador de motor

El motor entrega las operaciones conceptuales:

- `observe_before_update`: perdida, gradiente, parametros, instante y presencia.
- `apply_learning_step`: aplica el `eta_proposed` o devuelve un error explicito
  si no es compatible, sin simular una intervencion.
- `observe_after_update`: nuevo estado, tasa efectivamente usada, aceptacion,
  evaluaciones y referencias del optimizador.
- `snapshot_or_reset`: establece un estado inicial reproducible para cada
  brazo de la comparacion.

`vMAR.MLP`, `vMAR.MLP.RL` u otros motores C23 solo se integraran despues
de verificar que sus interfaces reales ofrecen estas operaciones. Si un
motor no permite controlar la tasa o capturar el gradiente, el resultado
sera **observacional**, no un control efectivo.

## 6. Semantica de scoring y Pareto

Los dos scores historicos se definen en el Entregable 1 y sus resultados
numericos en los CSV 04-05. Son **dependientes del conjunto de brazos**:
agregar una configuracion puede cambiar la normalizacion y la posicion
relativa de las anteriores. Registrar siempre los identificadores completos.

Para el perfil R, normalizacion de columna constante: 1 en sentido
creciente y 0 en sentido invertido. En la evolucion del API se puede ofrecer
otro tratamiento, pero mediante un perfil distinto; no romper el oraculo.

Faltantes, infinitos, empates y tolerancias se deben resolver antes de
publicar funciones de ranking C23. F1 **no afirma** equivalencia de ese
comportamiento en todos los casos posibles.

## 7. Validez, propiedad de memoria y robustez

- Sin arreglos prestados despues del retorno: entradas inmutables durante la
  llamada; resultados de propiedad explicita del receptor o el llamante.
- Atomicidad: si la decision falla no debe producir un recibo `accepted` ni
  alterar el estado neuronal.
- Reproducibilidad: IDs, configuracion, orden, semilla, estado inicial y
  fingerprints se conservan junto con cada trayectoria.
- Aritmetica: tolerancia relativa/absoluta documentada; ninguna saturacion
  silenciosa de valores no finitos en el perfil C23 estricto.
- Paralelismo: simultaneidad solo cuando el motor/adaptador garantiza
  aislamiento; ningun estado global compartido entre brazos sin contrato.
- Exploracion: admitir grillas, nuevas politicas y resultados no esperados;
  no modificar configuraciones retrospectivamente para favorecer resultados.
- ABI futura: `struct_size`, feature handshake, API semantica y cadenas
  versionadas; C23, biblioteca compartida y ejemplos de Python sin depender
  del motor de ML de terceros.

## 8. Criterios de aceptacion de las fases posteriores

**MC-F1 (esta entrega):** matriz, contratos y banco congelado reproducibles.
No declara paridad R-C23 ni efecto experimental probado.

**MC-F2 (futuro, tras aprobacion):** implementacion C23 de reglas **puras**
con pruebas estrictas y R-C23 de 29 decisiones, 10 fronteras, 42 pasos de
secuencia, 18 combinaciones y 5 brazos multicriterio; incluir rechazos.

**MC-F3 (futuro):** integracion de un motor vMAR que **aplique** decisiones,
con trazas de pesos y tasas reales y comparaciones pareadas por semilla y
estado inicial. No se exige que una politica adaptable supere a la fija.

**MC-F4 (solo si se requiere):** publicacion FFI/API consumible desde Python
con ejemplos y documentacion bilingue, conservando M01-M05 y la paridad.

Esta secuencia es una ruta funcional de cuatro hitos maximos, no una
microfragmentacion indefinida. Las extensiones de investigacion se agregan
como experimentos dentro de un mismo hito salvo cambio de contrato.
