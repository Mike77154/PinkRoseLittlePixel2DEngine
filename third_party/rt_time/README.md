# rt_time v4

`rt_time` quedó endurecido como **runtime de tiempo determinista** para motores y loops headless.

## Objetivo de diseño

- C89-friendly
- sin heap (`malloc`, `realloc`, `free`)
- sin `float` / `double`
- API pública basada en enteros / fixed-point
- stepping reproducible con backend real, callback inyectado o fuente manual
- separación explícita entre **host_time** y **sim_time**
- fixed timestep gobernado por acumulador con `max_updates_per_frame`

## Qué resuelve esta versión

### 1) Representación estable

Tipos públicos mínimos:

- `rt_time_tick_t`
- `rt_time_delta_t`
- `rt_time_frame_t`

Tiempo lógico y deltas usan `rt_time_fixed`.

Build por defecto:

- `Q32.32`

Build opcional:

- `Q16.16` definiendo `RT_TIME_FIXED_SHIFT=16`

### 2) Fuente de tiempo monotónica / inyectable

La fuente se modela con `rt_time_source`:

```c
rt_time_source src;
src.get_counter = my_counter;
src.counter_hz = 1000000u;
src.counter_bits = 64u;
src.regression_policy = RT_TIME_REGRESSION_HOLD;
src.user = my_user;
```

Backends soportados:

- callback real
- `rt_time_step_counter(...)` para samples inyectados
- `rt_time_step_delta(...)` para stepping offline/replay
- `rt_time_manual_source` para reloj manual fijo

Helpers manuales:

```c
rt_time_manual_source manual;
rt_time_source src;

rt_time_source_manual_init(&src, &manual, 1000u, 32u);
rt_time_source_manual_advance(&src, &manual, 16u);
```

### 3) Delta seguro

Cada step expone:

- `raw_delta`
- `clamped_delta`
- `scheduled_delta`
- `anomaly_flags`

Políticas y detección:

- regresión de reloj
- wrap
- clamp mínimo
- clamp máximo
- salto excesivo
- sample rechazado

Flags principales:

- `RT_TIME_STATUS_REGRESSION`
- `RT_TIME_STATUS_WRAP`
- `RT_TIME_STATUS_CLAMPED`
- `RT_TIME_STATUS_MIN_CLAMPED`
- `RT_TIME_STATUS_MAX_CLAMPED`
- `RT_TIME_STATUS_EXCESSIVE_DELTA`
- `RT_TIME_STATUS_REJECTED_SAMPLE`
- `RT_TIME_STATUS_MAX_UPDATES_HIT`
- `RT_TIME_STATUS_SLEEP_SKIPPED`

### 4) Fixed timestep real

El `step` principal ya gobierna el fixed timestep:

- `target_step`
- `accumulator`
- `updates_to_run`
- `residual_time`
- `max_updates_per_frame`

La librería conserva sólo el **residuo fraccional** cuando pega `max_updates_per_frame`.
Eso evita spiral of death y mantiene el invariante:

- `residual_time < target_step`

Los pasos lógicos descartados se acumulan en:

- `dropped_sim_steps`

### 5) Separación de dominios de tiempo

Dominios expuestos:

- `host_time`: tiempo observado del host / source
- `sim_time`: tiempo lógico fijo programado

Compatibilidad histórica:

- `rt_time_now()` sigue siendo tiempo continuo escalado de compatibilidad
- `rt_time_get_sim_time()` devuelve el tiempo lógico fijo

### 6) Frame pacing / governance

Cada `rt_time_step_result` trae:

- `updates_to_run`
- `residual_time`
- `sleep_hint`
- `pacing_result.should_sleep`
- `pacing_result.under_run`
- `pacing_result.over_run`
- `pacing_result.catch_up`
- `pacing_result.over_budget`

### 7) Timers de runtime

Los timers siguen siendo fixed-only y sin heap.
Ahora soportan dominio explícito:

- `RT_TIME_DOMAIN_SIM`
- `RT_TIME_DOMAIN_HOST`

API relevante:

- `rt_timer_start(...)`
- `rt_timer_tick(...)`
- `rt_timer_expired(...)`
- `rt_timer_restart(...)`

### 8) Pausa / escalado

Soportado:

- `rt_time_pause_sim(...)`
- `rt_time_resume_sim(...)`
- `rt_time_set_scale(...)`
- `rt_time_set_scale_ratio(...)`

Pausar la simulación no detiene `host_time`.

### 9) Step result explícito

`rt_time_step(...)` devuelve una estructura rica:

```c
typedef struct rt_time_step_result {
    rt_u64                machine_total_ticks;
    rt_time_fixed         real_total_fixed;
    rt_u64                raw_ticks_delta;
    rt_time_fixed         raw_real_delta_fixed;
    rt_time_fixed         sim_real_delta_fixed;
    rt_time_fixed         host_time;
    rt_time_fixed         sim_time;
    rt_time_fixed         raw_delta;
    rt_time_fixed         clamped_delta;
    rt_time_fixed         scheduled_delta;
    rt_time_fixed         accumulator;
    rt_time_fixed         residual_time;
    rt_time_fixed         target_step;
    rt_time_fixed         sleep_hint;
    rt_u32                anomaly_flags;
    rt_u32                updates_to_run;
    rt_u32                max_updates_per_frame;
    rt_time_frame_t       frame_index;
    rt_time_pacing_result pacing_result;
} rt_time_step_result;
```

### 10) Test / replay readiness

Modos cubiertos:

- real callback mode
- test por sample inyectado
- replay por delta inyectado
- manual source mode
- offline deterministic stepping

## API principal recomendada

```c
typedef rt_time_config  rt_time_cfg;
typedef rt_time_context rt_time_ctx;

void           rt_time_config_default(rt_time_cfg* cfg);
rt_time_status rt_time_init_ex(rt_time_ctx* ctx,
                               const rt_time_source* src,
                               const rt_time_cfg* cfg);
rt_time_status rt_time_bind_source(rt_time_ctx* ctx, const rt_time_source* src);
rt_time_status rt_time_step(rt_time_ctx* ctx, rt_time_step_result* out_result);
void           rt_time_pause_sim(rt_time_ctx* ctx);
void           rt_time_resume_sim(rt_time_ctx* ctx);
rt_time_fixed  rt_time_get_host_time(const rt_time_ctx* ctx);
rt_time_fixed  rt_time_get_sim_time(const rt_time_ctx* ctx);
rt_u64         rt_time_get_frame(const rt_time_ctx* ctx);
rt_u32         rt_time_get_flags(const rt_time_ctx* ctx);
```

## Uso típico de main loop

```c
rt_time_source src;
rt_time_context ctx;
rt_time_config cfg;
rt_time_step_result step;

rt_time_config_default(&cfg);
cfg.target_step_fixed = rt_ticks_to_fixed(1u, 60u);
cfg.max_updates_per_frame = 8u;
cfg.regression_policy = RT_TIME_REGRESSION_HOLD;

rt_time_init_ex(&ctx, &src, &cfg);

for (;;) {
    rt_time_step(&ctx, &step);

    while (step.updates_to_run > 0u) {
        simulate_one_tick();
        --step.updates_to_run;
    }

    if (step.pacing_result.should_sleep) {
        /* dormir o yield usando step.sleep_hint */
    }

    render();
}
```

## Timers con dominio explícito

```c
rt_timer timer;

rt_timer_init(&timer);
rt_timer_set_domain(&timer, RT_TIME_DOMAIN_SIM);
rt_timer_start(&timer, &ctx, rt_time_fixed_from_millis(150u), 0);

rt_time_step(&ctx, &step);
if (rt_timer_tick(&timer, &ctx)) {
    on_timeout();
}
```

## Contratos de overflow / wrap

### Contadores de máquina

- contadores sub-64-bit: wrap modular explícito
- contadores 64-bit: regresión detectada explícitamente

### Política de regresión

- `RT_TIME_REGRESSION_CLAMP`: acepta el sample regresivo pero fuerza delta público a `0`
- `RT_TIME_REGRESSION_HOLD`: conserva el último counter aceptado y fuerza delta público a `0`
- `RT_TIME_REGRESSION_REJECT`: igual que hold, pero además marca `RT_TIME_STATUS_REJECTED_SAMPLE`

### Saturación

Cuando hay overflow en acumulación interna:

- enteros `u64`: saturan a `RT_TIME_U64_MAX`
- fixed-point: satura a `RT_TIME_FIXED_MAX`
- se marca `RT_TIME_STATUS_OVERFLOW`

### Frame counter y sim time

- `frame_index` nunca decrece
- `sim_time` nunca decrece
- `updates_to_run <= max_updates_per_frame`
- `residual_time < target_step` cuando `target_step != 0`

## Headless / independencia de renderer

`rt_time` no depende de:

- renderer
- windowing
- input
- audio

Se puede usar en servidor, replay, tests y simulación offline.

## Tests incluidos

La suite cubre:

- compatibilidad raw/pause/scale
- wrap y regresión
- tick/frame totals y phases
- timers continuos legacy
- helper fixed-step legacy
- fixed scheduler con pacing
- `max_updates_per_frame` y descarte de backlog
- políticas `CLAMP` / `HOLD` / `REJECT`
- manual source y timers por dominio host/sim
