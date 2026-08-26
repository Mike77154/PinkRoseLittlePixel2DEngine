# Notas para binding con DSL/runner

pbb2d está pensado para conectarse con una capa superior sin absorberla.

## Eventos como frontera limpia

La cola de eventos puede alimentar un DSL:

```txt
PBB2D_EVENT_SPAWN       -> on projectile_spawn
PBB2D_EVENT_WORLD_HIT   -> on projectile_world_hit
PBB2D_EVENT_OBJECT_HIT  -> on projectile_object_hit
PBB2D_EVENT_BOUNCE      -> on projectile_bounce
PBB2D_EVENT_PIERCE      -> on projectile_pierce
PBB2D_EVENT_EXPLODE     -> on projectile_explode
PBB2D_EVENT_RELEASE     -> on projectile_release
```

Ejemplo conceptual:

```txt
on projectile_object_hit where projectile.team == PLAYER:
    spawn_fx "hit_spark" at event.x event.y
    play_sound "hit"
```

v0.4 agrega `event.severity` y `event.tag_mask`, útiles para filtrar eventos antes de mandarlos al DSL.

## Qué exponer al DSL

Recomendado:

```txt
spawn projectile type_id owner x y dir_x dir_y
spawn batch projectiles
kill projectiles by_owner owner_id
kill projectiles by_team team
kill projectiles by_tag tag_mask
kill projectiles by_category category_bits
kill projectiles in_radius x y radius
set projectile_def fields
set projectile tags
read stats
read type_stats
read draw_items
read events
emit radial/spread/spiral/wave/line
```

No recomendado:

```txt
editar active_indices directamente
editar active_pos directamente
mutar slot_index manualmente
hacer malloc desde callbacks
```

## Binding de tags

Sugerencia simple:

```txt
TAG_0  player_visible
TAG_1  enemy_visible
TAG_2  reflectable
TAG_3  parryable
TAG_4  magic
TAG_5  fire
TAG_6  ice
TAG_7  electric
```

El core no impone nombres. Tu DSL puede mapear texto a bits.

## Binding de categorías

```txt
PROJECTILE -> PBB2D_COLLISION_CATEGORY_PROJECTILE
ACTOR      -> PBB2D_COLLISION_CATEGORY_ACTOR
HURTBOX    -> PBB2D_COLLISION_CATEGORY_HURTBOX
WORLD      -> PBB2D_COLLISION_CATEGORY_WORLD
SENSOR     -> PBB2D_COLLISION_CATEGORY_SENSOR
CUSTOM0..3 -> slots del engine
```

Modelo mental:

```txt
collision_category = qué soy
collision_mask     = contra qué puedo pegar
```

## Broadphase desde runner

El runner puede construir un spatial grid externo y conectarlo al adapter:

```txt
runner spatial grid
├─ tiles sólidos
├─ hurtboxes activas
├─ sensors
└─ buckets por layer/tag

pbb2d hooks.broadphase
├─ trace_world(query)
└─ query_object(query)
```

Así el DSL decide reglas de gameplay, pero el costo de colisión queda en C/engine.

## Mantener determinismo

Para que runs/replays sean reproducibles:

```txt
usa fixed point
usa pbb2d_rng_range con seed controlada
no uses float en callbacks críticos
procesa eventos en orden de poll
no recorras contenedores externos con orden no determinista
mantén stable-remove solo si necesitas orden estable explícito
```

## Capas sugeridas

```txt
DDSL/runner
├─ commands: spawn, batch_spawn, kill, set_def, emit_pattern
├─ events: spawn, hit, bounce, release
└─ queries: stats, type_stats, draw_items, projectile fields

pbb2d
├─ core
├─ weapon
├─ emitter
├─ collision helpers
└─ broadphase adapter contract

engine
├─ world collision
├─ object collision
├─ damage
└─ render/audio/fx
```
