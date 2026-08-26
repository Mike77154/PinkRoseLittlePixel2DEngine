# 2D_projectboltbullet_core v0.4 giffany

`2D_projectboltbullet_core` es un núcleo agnóstico para proyectiles 2D en C89. El prefijo real del código es `pbb2d_`, porque los identificadores de C no deben iniciar con número.

La v0.4 mantiene el diseño original: sin renderer, sin SDL, sin física pesada y sin memoria dinámica. El engine manda: la librería mueve proyectiles, mantiene pools, emite eventos, aplica respuestas básicas y delega colisiones/daño por hooks.

## Objetivos

- C89 estricto.
- Sin `malloc`, `free`, `calloc` ni `realloc`.
- Fixed point puro, Q8.8 por defecto.
- Pool fijo configurable por macros.
- Active-list opcional para actualizar solo proyectiles vivos.
- Sin dependencia de renderer, tiles, enemigos, escenas o engine concreto.
- Hooks para mundo, objetos, daño, explosiones, targets y eventos.
- Core de proyectiles, armas y emisores/patrones.
- Wrappers de memoria para portar fuera de libc si el engine lo necesita.

## Carpetas

```txt
include/
  2D_projectboltbullet_core.h
  pbb2d_config.h
  pbb2d_mem.h
  pbb2d_fixed.h
  pbb2d_events.h
  pbb2d_broadphase_adapter.h
  pbb2d_core.h
  pbb2d_collision.h
  pbb2d_weapon.h
  pbb2d_emitter.h
src/
  pbb2d_fixed.c
  pbb2d_events.c
  pbb2d_core.c
  pbb2d_collision.c
  pbb2d_weapon.c
  pbb2d_emitter.c
  pbb2d_mem.c
  pbb2d_broadphase_adapter.c
tests/
  pbb2d_newborn_test.c
  pbb2d_weapon_cache_test.c
  pbb2d_core_v03_test.c
  pbb2d_weapon_v03_test.c
  pbb2d_emitter_v03_test.c
  pbb2d_core_v04_test.c
  pbb2d_stress_test.c
examples/
  pbb2d_null_demo.c
  pbb2d_profile_demo.c
docs/
  API.md
  INTEGRATION.md
  PERFORMANCE.md
  DSL_BINDING_NOTES.md
```

## Compilar

```sh
make
./demo
```

Prueba estricta recomendada:

```sh
make check
```

`make check` compila y ejecuta:

```txt
demo normal
demo scan sin active-list
newborn test normal
newborn test scan
weapon cache test normal
weapon cache test scan
core v0.3 regression normal/scan/stable
weapon v0.3 regression
emitter v0.3 regression
core v0.4 normal/scan/stable
stress test con PBB2D_MAX_PROJECTILES=1024
stress test con PBB2D_MAX_PROJECTILES=4096
```

Build con sanitizers, cuando tu compilador los soporte:

```sh
make check_sanitized
```

## Uso mínimo

```c
#include "2D_projectboltbullet_core.h"

PBB2D_Context core;
PBB2D_ProjectileDef lemon;

pbb2d_context_init(&core, 0);
pbb2d_def_clear(&lemon);

lemon.type_id = 1;
lemon.move_type = PBB2D_MOVE_LINEAR;
lemon.speed = PBB2D_FP_FROM_INT(6);
lemon.damage = 1;
lemon.life = 80;
lemon.shape = PBB2D_SHAPE_AABB;
lemon.w = PBB2D_FP_FROM_INT(8);
lemon.h = PBB2D_FP_FROM_INT(8);
lemon.tag_mask = PBB2D_TAG_0;
lemon.collision_category = PBB2D_COLLISION_CATEGORY_PROJECTILE;
lemon.collision_mask = PBB2D_COLLISION_CATEGORY_WORLD | PBB2D_COLLISION_CATEGORY_HURTBOX;
lemon.on_world = PBB2D_RESPONSE_DESTROY;
lemon.on_object = PBB2D_RESPONSE_DESTROY;

pbb2d_set_def(&core, 1, &lemon);
pbb2d_spawn_type(&core, 1, 10, 0, 32 << 8, 32 << 8, PBB2D_FP_ONE, 0);
pbb2d_update(&core);
```

## Mejoras v0.4

```txt
core
├─ pbb2d_mem.h con wrappers pbb2d_memzero/memcopy/memset
├─ pbb2d_broadphase_adapter.h para grid/tile/object buckets externos
├─ severity en eventos y filtro de cola por PBB2D_EVENT_QUEUE_MIN_SEVERITY
├─ collision_category / collision_mask más formales
├─ tag_mask en defs/proyectiles/eventos/draw-items
├─ pbb2d_spawn_batch()
├─ draw iterator compacto: PBB2D_DrawItem + pbb2d_collect_draw_items()
├─ profiler por tipo: PBB2D_TypeStats
├─ helpers count/kill por tag y categoría
└─ tests v0.4 normal, scan sin active-list y stable-remove

weapon
└─ PBB2D_WEAPON_REQUIRE_FULL_VOLLEY para impedir escopetas/salvas parciales

emitter
└─ spiral real: spiral_step ahora curva el ángulo dentro de la salva
```

## Mejoras v0.3 conservadas

```txt
core
├─ slot_index y active_list_pos en cada proyectil
├─ release más directo usando metadata de slot
├─ active-list con swap-remove por defecto
├─ stable-remove opcional con PBB2D_ACTIVE_REMOVE_STABLE=1
├─ shapes formales: point, circle, AABB, custom
├─ layer_mask, team_mask y collision_flags en defs/proyectiles
├─ eventos en hook y cola interna
├─ stats totales y por frame
├─ helpers: count/kill/for_each por owner/team/type/radius
└─ pruebas de stress de pool lleno, release masivo y refill

collision
├─ pbb2d_reflect_velocity()
├─ pbb2d_vec_reflect()
├─ pbb2d_projectile_get_aabb()
└─ pbb2d_projectile_matches_layer()

weapon
├─ fire modes: single, auto, burst, charge, beam_hold, shotgun, radial, pattern
├─ shotgun/pattern/radial por pbb2d_weapon_fire_many()
├─ cooldown, ammo, clip/reload y heat/overheat
├─ random_spread determinista por seed
├─ active cache por arma
└─ callback on_failed_fire

emitter
├─ radial
├─ spread
├─ aimed spread
├─ spiral
├─ ring burst
├─ wave
├─ line
├─ alternate
└─ sequencer por pbb2d_emitter_update()
```

## Movimientos incluidos

```txt
PBB2D_MOVE_LINEAR      recto, diagonal, arriba, abajo, lados
PBB2D_MOVE_ACCEL       aceleración genérica
PBB2D_MOVE_GRAVITY     arco, granada, caída
PBB2D_MOVE_SINE        movimiento ondulado
PBB2D_MOVE_HOMING      teledirigido suave o duro
PBB2D_MOVE_ORBIT       escudo orbital / satélites
PBB2D_MOVE_BOOMERANG   ida y regreso al dueño
PBB2D_MOVE_BEAM        rayo sostenido por hook
PBB2D_MOVE_ATTACHED    hitbox pegada a owner u objeto
PBB2D_MOVE_CUSTOM      control externo por hook
```

## Respuestas de impacto

```txt
PBB2D_RESPONSE_DESTROY
PBB2D_RESPONSE_BOUNCE
PBB2D_RESPONSE_PIERCE
PBB2D_RESPONSE_STICK
PBB2D_RESPONSE_EXPLODE
PBB2D_RESPONSE_SPLIT
PBB2D_RESPONSE_RETURN
PBB2D_RESPONSE_TRANSFORM
PBB2D_RESPONSE_CUSTOM
PBB2D_RESPONSE_KEEP
PBB2D_RESPONSE_IGNORE
```

## Eventos

El core puede avisar eventos por `hooks.on_event` y por cola interna. En v0.4 cada evento trae `severity` y `tag_mask`:

```txt
PBB2D_EVENT_SPAWN
PBB2D_EVENT_UPDATE
PBB2D_EVENT_WORLD_HIT
PBB2D_EVENT_OBJECT_HIT
PBB2D_EVENT_EXPIRE
PBB2D_EVENT_RELEASE
PBB2D_EVENT_SPLIT
PBB2D_EVENT_BOUNCE
PBB2D_EVENT_PIERCE
PBB2D_EVENT_EXPLODE
PBB2D_EVENT_TRANSFORM
PBB2D_EVENT_CUSTOM
```

```c
PBB2D_Event ev;

pbb2d_set_event_min_severity(&core, PBB2D_EVENT_SEVERITY_INFO);
while (pbb2d_poll_event(&core, &ev)) {
    game_handle_projectile_event(&ev);
}
```

## Hooks principales

```c
PBB2D_Hooks hooks;
pbb2d_memzero(&hooks, sizeof(hooks));
hooks.user = game;
hooks.trace_world = game_trace_world;
hooks.query_object = game_query_object;
hooks.apply_effect = game_apply_effect;
hooks.on_event = game_projectile_event;
```

Para motores con spatial grid/quadtree/tile buckets, usa el adapter nuevo:

```c
hooks.broadphase.user = game;
hooks.broadphase.trace_world = game_grid_trace_world;
hooks.broadphase.query_object = game_grid_query_object;
```

Si el adapter está presente, el core lo prefiere sobre los hooks legacy de colisión.
