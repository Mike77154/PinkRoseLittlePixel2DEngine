# PinkRoseLittlePixel2DEngine v6.19 LIB API WIRING

Objetivo: reemplazar los puentes mínimos por uso real de las librerías núcleo del engine, sin meter lógica de género en el runner.

## Cambios principales

- `RPYL` ahora es el boot oficial: `game/main.rpy` usa `label start:` y comandos registrados con `rpyl_register_command()`.
- `DDSL2` ahora evalúa reglas con el runtime oficial: las reglas cómodas `if key_hold walkleft then accel_x -1` se traducen a un source interno DDSL2 oficial (`if key_hold_walkleft == 1 then accel_x = -1`).
- `FPI` ahora usa `third_party/fpi_core`: carga con `fpi_create()` / `fpi_load_script()` y ejecuta con `fpi_tick_ex()`.
- `word_conditions` usa GKIN/GK89 para `place_meeting`, `place_free`, `ISOnFloor`, `ISonWall`, `ISonLeftWall`, `ISonRightWall`. Si no puede espejar una consulta, cae a AABB del runner.
- `word_actions` queda conectado a GX2D: cada acción sincroniza `gx2_transform2d`, y el desplazamiento final usa `gx2_transform2d_move()`.

## Estado real

| Sistema | Estado v6.19 |
|---|---|
| RPYL | runtime oficial usado para boot |
| DDSL2 | runtime oficial usado para reglas; compat translator conserva sintaxis cómoda |
| FPI | parser/runtime oficial usado para enemigos |
| GKIN/GK89 | usado para condiciones de colisión/world probe |
| GX2D | usado para transform y movimiento de entidad |
| Fallbacks | conservados para seguridad, pero el smoke v6.19 reporta `rpyl=1 ddsl2=1 fpi=1 gkin_fallback=0` |

## Resultado de benchmark Linux/headless

```text
PinkRoseLittlePixel2DEngine v6.19 LIB API wiring headless/profiler OK
frames=6000 seconds=1.540000 fps=3896.10 ms_frame=0.2567 rss_kb=14504
projectiles=5 hits=0 pickups=0 preview=build/v619_preview.ppm
official: rpyl=1 ddsl2=1 fpi=1 fpi_ticks=429 gkin_queries=48000 gkin_fallback=0 gx2d_writes=24525 ddsl_emits=12525 ddsl_rules=17 ddsl_src=826
```

## Nota de rendimiento

El salto de v6.18 a v6.19 baja el FPS headless porque ahora `place_free`/`ISOnFloor`/`ISonWall` pasan por GKIN/GK89 oficial. En el smoke de 6000 frames se hicieron 48000 consultas GKIN. Aun así queda arriba de 3000 fps headless en Linux, pero ya hay un punto claro para optimizar después: espejar entidades a un `gk89_world` persistente por frame en vez de reconstruir el mundo GKIN por consulta.

## Recomendación siguiente

v6.20 debería optimizar GKIN:

1. Crear espejo `gk89_world` una sola vez por frame.
2. Mapear `PRLP2DEntity.id -> gk89 id`.
3. Reusar el mundo en todas las condiciones.
4. Mantener la misma sintaxis DSL pública.
