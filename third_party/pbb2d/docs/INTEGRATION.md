# Integración con un engine 2D

## Responsabilidades

```txt
pbb2d
├─ pool de proyectiles
├─ movimiento fixed-point
├─ vida/warmup/distancia
├─ respuestas básicas
├─ eventos/stats/profiler por tipo
├─ weapons
└─ emitters

engine
├─ renderer
├─ tilemap
├─ broadphase/narrowphase
├─ enemigos/hurtboxes
├─ daño real
├─ audio/FX/cámara
└─ scripting/DSL
```

## Hooks legacy

### `trace_world`

El engine recibe el segmento anterior/actual del proyectil y decide si chocó contra mundo.

```c
int trace_world(void *user, const PBB2D_Projectile *p,
                pbb2d_fp from_x, pbb2d_fp from_y,
                pbb2d_fp to_x, pbb2d_fp to_y,
                PBB2D_WorldHit *hit);
```

Llena:

```txt
hit.x / hit.y
hit.normal_x / hit.normal_y
hit.material
hit.category_bits
hit.layer_bits
```

Si usas tiles axis-aligned, normales típicas son `(+1,0)`, `(-1,0)`, `(0,+1)`, `(0,-1)` en fixed point.

### `query_object`

El engine decide si el proyectil tocó un enemigo, jugador, hurtbox, escudo, etc.

```c
int query_object(void *user, const PBB2D_Projectile *p,
                 const int *ignore_ids, int ignore_count,
                 PBB2D_ObjectHit *hit);
```

`ignore_ids` ayuda con piercing/hit memory.

### `apply_effect`

Aquí aplicas daño real, knockback, estados, hitstop, parry o lo que corresponda.

## Broadphase adapter v0.4

Para engines con `spatial grid`, buckets por tile, quadtree fijo o listas por layer, usa el adapter nuevo:

```c
PBB2D_Hooks hooks;
pbb2d_memzero(&hooks, sizeof(hooks));
hooks.user = game;
hooks.broadphase.user = game;
hooks.broadphase.trace_world = game_grid_trace_world;
hooks.broadphase.query_object = game_grid_query_object;
```

Firma:

```c
int game_grid_trace_world(void *user,
                          const PBB2D_Projectile *p,
                          const PBB2D_BroadphaseQuery *query,
                          PBB2D_BroadphaseHit *hit);

int game_grid_query_object(void *user,
                           const PBB2D_Projectile *p,
                           const PBB2D_BroadphaseQuery *query,
                           PBB2D_BroadphaseHit *hit);
```

El query trae listo lo que normalmente necesita un broadphase:

```txt
from/to
swept_aabb
projectile_id/type/owner/team
team_mask/layer_mask
category_bits/mask_bits/tag_mask
ignore_ids/ignore_count
world_mask/hit_mask
```

El engine debe devolver el primer hit relevante y llenar:

```txt
object_id / object_type
material
team
category_bits
layer_bits
tag_mask
x / y
normal_x / normal_y
```

Si hay adapter, el core lo prefiere sobre `trace_world`/`query_object` legacy. Eso te deja migrar por partes: primero mantienes los hooks viejos y luego conectas buckets sin cambiar la API del gameplay.

## Renderer

Opción directa:

```c
for (i = 0; i < pbb2d_count_active(&ctx); ++i) {
    p = pbb2d_get_active_const(&ctx, i);
    if (p != 0) draw_projectile(p);
}
```

Opción compacta v0.4:

```c
PBB2D_DrawItem items[256];
int n;

n = pbb2d_collect_draw_items(&ctx, items, 256, layer_mask, tag_mask);
for (i = 0; i < n && i < 256; ++i) {
    draw_projectile_item(&items[i]);
}
```

## Capas, equipos, categorías y tags

Metadatos disponibles:

```txt
shape
collision_flags
layer_mask
team_mask
team
hit_mask
world_mask
collision_category
collision_mask
tag_mask
owner_id
target_id
```

El core no impone política fuerte: tu engine decide cómo interpretar esos bits.

Sugerencia práctica:

```txt
collision_category = qué soy
collision_mask     = contra qué puedo pegar
tag_mask           = etiquetas gameplay/render/DSL
layer_mask         = capa amplia de engine
team/team_mask     = facciones o afinidad
```

## Eventos para engine/runner

Puedes usar `hooks.on_event` para reacción inmediata, o leer la cola al final del frame:

```c
pbb2d_set_event_min_severity(&ctx, PBB2D_EVENT_SEVERITY_INFO);
while (pbb2d_poll_event(&ctx, &ev)) {
    dsl_dispatch_projectile_event(&ev);
}
```

Eventos recomendados para gameplay:

```txt
SPAWN      crear sprite/sonido
WORLD_HIT  chispa contra tile
OBJECT_HIT daño, hitstop, sonido
BOUNCE     sonido de rebote
PIERCE     contador/efecto especial
SPLIT      patrón secundario
EXPLODE    área/partículas
RELEASE    cleanup externo
```

Para bullet hell pesado, sube `PBB2D_MAX_EVENT_QUEUE` o filtra con `PBB2D_EVENT_QUEUE_MIN_SEVERITY` / `pbb2d_set_event_min_severity`.
