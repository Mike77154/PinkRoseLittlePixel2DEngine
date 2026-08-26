# Performance

## Pool fijo

No hay memoria dinámica. El costo principal se controla con:

```c
#define PBB2D_MAX_PROJECTILES 512
```

Para bullet hell o bosses pesados, prueba con 1024 o 2048 y mide.

## Active-list

Por defecto:

```c
#define PBB2D_USE_ACTIVE_LIST 1
```

Eso permite actualizar/iterar `active_count` en lugar de recorrer todo el pool.

## Remove rápido

v0.4 conserva swap-remove por defecto:

```c
#define PBB2D_ACTIVE_REMOVE_STABLE 0
```

Ventaja: remover proyectiles es rápido.

Costo: el orden de iteración de activos no es estable.

Si necesitas orden estable para depuración o renderer, compila con:

```sh
-DPBB2D_ACTIVE_REMOVE_STABLE=1
```

## Fixed point

La multiplicación y división usan `PBB2D_FP_WIDE_TYPE` internamente. En plataformas donde `long` sea de 32 bits, conviene configurar explícitamente un tipo más ancho si tus rangos son grandes.

Ejemplo para GCC/MinGW no estricto:

```sh
-DPBB2D_FP_WIDE_TYPE='long long'
```

Ejemplo MSVC:

```txt
/DPBB2D_FP_WIDE_TYPE=__int64
```

## Stats útiles

```c
PBB2D_Stats s;
pbb2d_get_stats(&ctx, &s);
```

Mira especialmente:

```txt
active_count
peak_active_count
frame_updated_count
frame_world_trace_count
frame_object_query_count
frame_world_hit_count
frame_object_hit_count
frame_failed_spawn_count
frame_rejected_spawn_count
event_dropped_count
event_dropped_by_severity_count
```

## Profiler por tipo

v0.4 agrega counters por tipo de proyectil:

```c
PBB2D_TypeStats ts;
pbb2d_get_type_stats(&ctx, projectile_type, &ts);
```

Campos útiles:

```txt
active_count
total_spawn_count
total_release_count
frame_spawn_count
frame_updated_count
frame_world_hit_count
frame_object_hit_count
frame_expired_count
```

Esto ayuda a encontrar el tipo de bala que realmente está quemando CPU o saturando eventos.

## Broadphase

La lib solo llama hooks. El costo real de colisión depende de tu implementación.

Mal patrón:

```txt
cada proyectil × cada objeto × cada frame
```

Mejor patrón:

```txt
projectile swept_aabb
└─ spatial grid / tile bucket / quadtree fijo
   └─ candidatos chicos
      └─ narrowphase real
```

El adapter v0.4 entrega `PBB2D_BroadphaseQuery.swept_aabb`, `category_bits`, `mask_bits`, `tag_mask`, `layer_mask` e `ignore_ids` para que tu grid pueda filtrar antes de comparar hitboxes.

## Draw iterator compacto

Para renderer, evita copiar structs grandes o recorrer todo el pool manualmente:

```c
PBB2D_DrawItem items[256];
int n;

n = pbb2d_collect_draw_items(&ctx, items, 256, layer_mask, tag_mask);
```

`PBB2D_DrawItem` trae solo lo que normalmente necesita el renderer: id/type/owner/team/layer/tag, shape, posición, velocidad, tamaño, radio y fase.

## Event queue

La cola tiene tamaño fijo:

```c
#define PBB2D_MAX_EVENT_QUEUE 64
```

v0.4 permite filtrar por severidad:

```c
#define PBB2D_EVENT_QUEUE_MIN_SEVERITY 2
/* o runtime */
pbb2d_set_event_min_severity(&ctx, PBB2D_EVENT_SEVERITY_INFO);
```

Para bosses con miles de balas, puedes:

```txt
subir PBB2D_MAX_EVENT_QUEUE
filtrar DEBUG/INFO si solo necesitas IMPORTANT/CRITICAL
usar hooks.on_event para telemetría inmediata
vaciar la cola cada frame
```

## Armas all-or-nothing

`PBB2D_WEAPON_REQUIRE_FULL_VOLLEY` evita salvas parciales. Es más consistente para gameplay, pero puede rechazar disparos si `max_active` o el pool no alcanzan.

```c
w->flags |= PBB2D_WEAPON_REQUIRE_FULL_VOLLEY;
```

Si prefieres degradación suave bajo carga, deja la flag apagada.

## Stress

El test de stress llena el pool, intenta spawn extra, libera media población, refillea y mata por owner.

```sh
make check
```

También puedes subir la capacidad:

```sh
cc -std=c89 -Wall -Wextra -Werror -Iinclude -DPBB2D_MAX_PROJECTILES=4096 src/*.c tests/pbb2d_stress_test.c -o stress4096
./stress4096
```
