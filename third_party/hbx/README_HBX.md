# HBX: hitboxes, hurtboxes y pushboxes en C89 + fixed point

Este paquete implementa un núcleo pequeño y determinista para cajas de combate 2D.

## Qué trae

- **Sin heap**: no usa `malloc`, `free`, `realloc` ni asignación dinámica.
- **C89**: API estilo ANSI C.
- **Fixed point Q16.16**: sin `float`, sin `double`.
- **Capacidades fijas por macro**:
  - `HBX_MAX_BODIES`
  - `HBX_MAX_BOXES`
  - `HBX_MAX_PAIRS`
  - `HBX_MAX_EVENTS`
  - `HBX_MAX_HIT_MEMO`
- **Roles**:
  - `HBX_ROLE_HIT`
  - `HBX_ROLE_HURT`
  - `HBX_ROLE_PUSH`
- **Políticas de hit**:
  - `HBX_HITMODE_ON_TOUCH`
  - `HBX_HITMODE_COOLDOWN`
  - `HBX_HITMODE_EVERY_STEP`
  - `HBX_HITMODE_ONCE_PER_ARM`
- **Filtros rápidos**:
  - `layer_bits`
  - `mask_bits`
  - `group`
  - `trait_bits` / `accept_bits`
- **Eventos**:
  - `HBX_EVT_PAIR_BEGIN`
  - `HBX_EVT_PAIR_STAY`
  - `HBX_EVT_PAIR_END`
  - `HBX_EVT_HIT`
  - `HBX_EVT_PUSH`

## Arquitectura

El diseño separa el problema en 3 capas:

1. **Boxes locales**
   - Cada box vive en el espacio local del body.
   - El rectángulo local está en `hbx_rect local_rect`.

2. **Transforms / caja negra matemática**
   - **Interna**: `hbx_pose { x, y, sx, sy, face_x, face_y }`
   - **Externa**: callback `world_rect_fn`.

3. **Semántica de combate**
   - Hit vs Hurt
   - Push vs Push
   - Eventos de begin/stay/end
   - Separación pushbox
   - Memoria de impactos (`ONCE_PER_ARM`)

## Dos formas de usarlo

### 1) Modo standalone

El núcleo hace broad phase + narrow phase con un scan O(n²):

```c
hbx_world_step_internal(&world);
```

Esto sirve para prototipos, juegos pequeños, herramientas, tests y replay determinista.

### 2) Modo híbrido con tu sistema de colisiones

Tu motor hace el broad phase y le pasa sólo pares candidatos a HBX:

```c
hbx_world_begin(&world);

/* tu motor / grid / BVH / árbol dinámico */
for_each_candidate_pair(...) {
    hbx_world_consider_pair(&world, box_a, box_b);
}

hbx_world_end(&world);
```

Así puedes colgarlo de:

- una BVH propia
- un grid uniforme
- sweep and prune
- Box2D/Chipmunk/Godot/Unity como proveedor de pares o overlaps
- un sistema de rollback que ya ordena proxies por frame

## Cómo enchufar transforms externos

Si no quieres usar `hbx_pose`, define `world_rect_fn`:

```c
static int my_world_rect(
    void *user,
    const hbx_world *world,
    hbx_handle body_id,
    hbx_handle box_id,
    const hbx_rect *local_rect,
    hbx_rect *out_world_rect)
{
    /* leer bones, matrices, ECS, sprite mirroring, etc. */
    /* escribir el AABB final en out_world_rect */
    return 1;
}
```

Y pásalo en `hbx_world_desc`.

## Cómo enchufar push externo

Si tu pose vive fuera del subsistema, usa `push_commit_fn`:

```c
static void my_push_commit(
    void *user,
    hbx_world *world,
    hbx_handle body_id,
    hbx_fix dx,
    hbx_fix dy)
{
    /* aplicar corrección a tu ECS / motor / anim system */
}
```

## Limitaciones conscientes del reference core

Este core está hecho para ser estable, portable y fácil de portar a consolas/embedded viejos.
Por eso el backend interno viene **minimalista**:

- narrow phase interno: **AABB vs AABB**
- transform interno: **translate + scale + mirror**
- push solver: **1 pasada, split 50/50 o todo al móvil si el otro es inmóvil**

Si necesitas:

- OBB
- cápsulas
- polígonos convexos
- bones por hitbox
- sweep continuo
- resolver empujes con varias iteraciones

la forma limpia es:

- dejar el core semántico HBX,
- usar tu propio broad/narrow phase,
- y alimentar a HBX con `hbx_world_consider_pair()`.

## Recomendación práctica de integración

### Para fighting games clásicos / beat 'em ups / platform fighters

Usa este core tal cual con:

- `face_x` para mirror
- hurtboxes múltiples por personaje
- pushbox única o por stance
- `HBX_HITMODE_ON_TOUCH` para golpes normales
- `HBX_HITMODE_ONCE_PER_ARM` para swings rearmables
- `trait_bits` / `accept_bits` para strike / projectile / throw / armor / invuln

### Para engines grandes

Usa HBX sólo como **semantic layer**:

- el engine te da pares
- HBX decide si eso es hit, hurt o push
- tu gameplay consume el evento resultante

## Compilación

```sh
gcc -std=c89 -pedantic -Wall -Wextra hbx.c your_game.c -o game
```

## Archivos

- `hbx.h` API pública
- `hbx.c` implementación
- `hbx_demo.c` demo mínima

