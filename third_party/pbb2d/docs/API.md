# API rápida de pbb2d v0.4

## Headers

Incluye todo con:

```c
#include "2D_projectboltbullet_core.h"
```

O por módulo:

```c
#include "pbb2d_mem.h"
#include "pbb2d_fixed.h"
#include "pbb2d_events.h"
#include "pbb2d_broadphase_adapter.h"
#include "pbb2d_core.h"
#include "pbb2d_collision.h"
#include "pbb2d_weapon.h"
#include "pbb2d_emitter.h"
```

## Ciclo mínimo

```c
PBB2D_Context ctx;
PBB2D_Hooks hooks;

pbb2d_memzero(&hooks, sizeof(hooks));
hooks.user = game;
hooks.trace_world = game_trace_world;
hooks.query_object = game_query_object;
hooks.apply_effect = game_apply_effect;
hooks.on_event = game_projectile_event;

pbb2d_context_init(&ctx, &hooks);
pbb2d_set_def(&ctx, 1, &def);
pbb2d_spawn_type(&ctx, 1, owner_id, socket_id, x, y, dir_x, dir_y);
pbb2d_update(&ctx);
```

## Memory wrappers

`pbb2d_mem.h` usa libc por defecto, pero puedes sobrescribir macros desde tu build/engine:

```c
#define PBB2D_MEMZERO(ptr, bytes) my_zero((ptr), (bytes))
#define PBB2D_MEMCOPY(dst, src, bytes) my_copy((dst), (src), (bytes))
#define PBB2D_MEMSET(ptr, value, bytes) my_set((ptr), (value), (bytes))
#include "2D_projectboltbullet_core.h"
```

## Proyectiles

Funciones centrales:

```c
void pbb2d_def_clear(PBB2D_ProjectileDef *def);
int pbb2d_set_def(PBB2D_Context *ctx, int type_id, const PBB2D_ProjectileDef *def);
PBB2D_Projectile *pbb2d_spawn(PBB2D_Context *ctx, const PBB2D_SpawnDesc *desc);
int pbb2d_spawn_batch(PBB2D_Context *ctx, const PBB2D_SpawnDesc *descs, int count, PBB2D_Projectile **out_projectiles);
PBB2D_Projectile *pbb2d_spawn_type(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y);
void pbb2d_release(PBB2D_Context *ctx, PBB2D_Projectile *p, int reason);
void pbb2d_update(PBB2D_Context *ctx);
```

Batch spawn:

```c
PBB2D_SpawnDesc descs[8];
PBB2D_Projectile *out[8];
int made;

/* llena descs con pbb2d_spawn_clear + tu def */
made = pbb2d_spawn_batch(&ctx, descs, 8, out);
```

## Tags, categorías y máscaras

Campos nuevos útiles en `PBB2D_ProjectileDef` y `PBB2D_Projectile`:

```c
def.tag_mask = PBB2D_TAG_0 | PBB2D_TAG_3;
def.collision_category = PBB2D_COLLISION_CATEGORY_PROJECTILE;
def.collision_mask = PBB2D_COLLISION_CATEGORY_WORLD | PBB2D_COLLISION_CATEGORY_HURTBOX;
```

Helpers:

```c
int pbb2d_projectile_has_tag(const PBB2D_Projectile *p, int tag_mask);
int pbb2d_projectile_matches_category(const PBB2D_Projectile *p, int category_bits);
int pbb2d_projectile_can_hit_category(const PBB2D_Projectile *p, int category_bits);
void pbb2d_projectile_set_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask);
void pbb2d_projectile_clear_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask);
```

## Iteración, conteo y limpieza

```c
int n1 = pbb2d_count_by_type(&ctx, projectile_type);
int n2 = pbb2d_count_by_owner(&ctx, owner_id);
int n3 = pbb2d_count_by_owner_type(&ctx, owner_id, projectile_type);
int n4 = pbb2d_count_by_team(&ctx, team);
int n5 = pbb2d_count_by_team_type(&ctx, team, projectile_type);
int n6 = pbb2d_count_by_tag(&ctx, PBB2D_TAG_0);
int n7 = pbb2d_count_by_category(&ctx, PBB2D_COLLISION_CATEGORY_PROJECTILE);

pbb2d_for_each_active(&ctx, callback, user);

pbb2d_kill_by_type(&ctx, projectile_type, PBB2D_RELEASE_KILL);
pbb2d_kill_by_owner(&ctx, owner_id, PBB2D_RELEASE_KILL);
pbb2d_kill_by_owner_type(&ctx, owner_id, projectile_type, PBB2D_RELEASE_KILL);
pbb2d_kill_by_team(&ctx, team, PBB2D_RELEASE_KILL);
pbb2d_kill_by_team_type(&ctx, team, projectile_type, PBB2D_RELEASE_KILL);
pbb2d_kill_by_tag(&ctx, PBB2D_TAG_0, PBB2D_RELEASE_KILL);
pbb2d_kill_by_category(&ctx, PBB2D_COLLISION_CATEGORY_PROJECTILE, PBB2D_RELEASE_KILL);
pbb2d_kill_in_radius(&ctx, x, y, radius, PBB2D_RELEASE_KILL);
```

Sirve para limpiar balas al cambiar de room, cancelar proyectiles de un boss, hacer bombas/parry o limitar proyectiles activos por tipo.

## Draw iterator compacto

Para render no necesitas leer toda la struct interna:

```c
PBB2D_DrawItem items[256];
int visible;

visible = pbb2d_collect_draw_items(&ctx, items, 256, layer_mask, tag_mask);
```

O callback:

```c
int draw_one(void *user, const PBB2D_DrawItem *item)
{
    draw_sprite(user, item->projectile_type, item->x, item->y);
    return 1;
}

pbb2d_for_each_draw(&ctx, draw_one, renderer, layer_mask, tag_mask);
```

## Stats

```c
PBB2D_Stats stats;
pbb2d_get_stats(&ctx, &stats);
```

Campos útiles:

```txt
active_count
peak_active_count
frame_spawn_count
frame_release_count
frame_updated_count
frame_world_trace_count
frame_object_query_count
frame_world_hit_count
frame_object_hit_count
frame_bounce_count
frame_pierce_count
frame_split_count
event_count
event_dropped_count
event_min_severity
event_dropped_by_severity_count
```

Profiler por tipo:

```c
PBB2D_TypeStats type_stats;
pbb2d_get_type_stats(&ctx, projectile_type, &type_stats);
pbb2d_collect_type_stats(&ctx, buffer, buffer_count, 1);
pbb2d_reset_type_profile(&ctx);
```

## Eventos

```c
PBB2D_Event ev;

pbb2d_set_event_min_severity(&ctx, PBB2D_EVENT_SEVERITY_INFO);
while (pbb2d_poll_event(&ctx, &ev)) {
    game_handle_event(&ev);
}
```

`pbb2d_event_name(ev.type)` devuelve un nombre corto para logs. `pbb2d_event_severity_name(ev.severity)` devuelve `none`, `debug`, `info`, `important` o `critical`.

La cola se filtra con `pbb2d_set_event_min_severity`. El hook `hooks.on_event` sigue recibiendo el evento antes del filtro.

## Broadphase adapter

Para motores con buckets externos, usa `hooks.broadphase`:

```c
int grid_query(void *user,
               const PBB2D_Projectile *p,
               const PBB2D_BroadphaseQuery *query,
               PBB2D_BroadphaseHit *hit)
{
    return game_query_spatial_grid(user, query, hit);
}

PBB2D_Hooks hooks;
pbb2d_memzero(&hooks, sizeof(hooks));
hooks.broadphase.user = game;
hooks.broadphase.trace_world = grid_trace_world;
hooks.broadphase.query_object = grid_query;
```

`PBB2D_BroadphaseQuery` trae:

```txt
projectile_id / projectile_type / owner_id
team / team_mask / layer_mask
category_bits / mask_bits / tag_mask
from_x / from_y / to_x / to_y
swept_aabb
ignore_ids / ignore_count
world_mask / hit_mask
```

Si `hooks.broadphase.trace_world` o `hooks.broadphase.query_object` existen, el core los usa antes que los hooks legacy.

## Collision helpers

```c
pbb2d_projectile_get_aabb(p, &min_x, &min_y, &max_x, &max_y);
pbb2d_reflect_velocity(vx, vy, normal_x, normal_y, damping, &out_x, &out_y);
pbb2d_projectile_matches_layer(p, layer_bit);
```

## Weapons

```c
PBB2D_WeaponSystem ws;
PBB2D_Weapon *w;

pbb2d_weapon_system_init(&ws);
w = pbb2d_weapon_get(&ws, 0);
pbb2d_weapon_clear(w);
w->owner_id = 10;
w->cooldown = 8;
w->max_active = 3;
w->level_count = 1;
w->levels[0].projectile_type = 1;

pbb2d_weapon_fire(&ws, &ctx, 0, x, y, dir_x, dir_y);
```

Multi-shot:

```c
w->fire_mode = PBB2D_WEAPON_FIRE_SHOTGUN;
w->shot_count = 5;
w->spread_step = PBB2D_FP_ONE / 8;
pbb2d_weapon_fire_many(&ws, &ctx, 0, x, y, dir_x, dir_y, &first_projectile);
```

All-or-nothing:

```c
w->flags |= PBB2D_WEAPON_REQUIRE_FULL_VOLLEY;
```

Con esa flag, una escopeta de 8 pellets falla si el arma solo puede mantener 3 activos. Sin la flag, el comportamiento legacy permite disparo parcial.

## Emitters

```c
pbb2d_emitter_fire_radial(&ctx, type_id, owner_id, socket_id, x, y, 16, 0, 0, speed);
pbb2d_emitter_fire_aimed_spread(&ctx, type_id, owner_id, socket_id, x, y, target_x, target_y, 5, 8, speed);
pbb2d_emitter_fire_spiral(&ctx, type_id, owner_id, socket_id, x, y, 12, 0, 2, 5, speed);
```

Sequencer:

```c
PBB2D_Emitter e;
pbb2d_emitter_clear(&e);
e.pattern = PBB2D_EMITTER_SPIRAL;
e.type_id = 1;
e.count = 4;
e.phase_step = 2;
e.spiral_step = 5;
e.interval = 5;
e.max_salvos = 12;

pbb2d_emitter_update(&e, &ctx);
```
