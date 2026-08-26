# GiffyKin89 / GK89 v0.2.0

GiffyKin89 is a tiny **C89 fixed-point 2D collision and movement command layer** for engines that want three script vocabularies at once:

1. **GameMaker-style:** `gk_gm_place_meeting`, `gk_gm_place_empty`, `gk_gm_place_free`, `gk_gm_instance_place`, `gk_gm_collision_rectangle`, `gk_gm_move_contact_solid`, etc.
2. **Construct-style:** `gk_c3_platform_is_on_floor`, `gk_c3_platform_is_by_wall`, `gk_c3_platform_is_falling`, `gk_c3_solid_set_enabled`, Bullet/Custom/8Direction/Tile wrappers, etc.
3. **Neutral GK style:** `gk_meet`, `gk_hit`, `gk_touch_solid`, `gk_is_on_floor`, `gk_can_move`, `gk_move_slide_solid`, etc.

The implementation is deliberately portable:

- C89-compatible.
- No `malloc` / `free` / `realloc`.
- No heap ownership.
- No `float` / `double`.
- Fixed point via `gk89_fix`.
- Static pools configured in `include/gk89_config.h`.
- AABB backend by default, with tilemap helpers and richer probes added in v0.2.

## v0.2 highlights

- Version macros and functions: `GK89_VERSION_STRING`, `gk89_version_string()`.
- New `gk89_probe` result object: one call can return hit id, count, floor/wall/ceiling semantic flags, and normal-ish direction.
- New `gk89_filter`: generic collision filters by type, family, layer, tags and flags.
- New `gk89_vars`: GameMaker-like variables as explicit functions: `gk89_x`, `gk89_y`, `gk89_xprevious`, `gk89_xstart`, `gk89_hspeed`, `gk89_vspeed`, `gk89_speed`, `gk89_direction`, `gk89_gravity`, `gk89_friction`, `gk89_solid`.
- New static `gk89_tilemap`: fixed-size tile collision helper that can bake solid tiles into the world as objects.
- Extended input/output: any-button checks, digital axes, peek events, and event names.
- Optional shortname headers: `gk89_script.h` and `gk89_compat.h`.

## Folder layout

```txt
giffykin89-0.2/
├─ include/
│  ├─ gk89.h                 umbrella include
│  ├─ gk89_config.h          static limits + version macros
│  ├─ gk89_fixed.h           fixed point helpers
│  ├─ gk89_core.h            world, objects, contacts, collision/movement core
│  ├─ gk89_input.h           input state module
│  ├─ gk89_output.h          output/event queue module
│  ├─ gk89_query.h           v0.2 generic filters
│  ├─ gk89_vars.h            v0.2 GM-like variables
│  ├─ gk89_probe.h           v0.2 rich collision probes
│  ├─ gk89_tilemap.h         v0.2 static tilemap helper
│  ├─ gk89_general.h         neutral aliases
│  ├─ gk89_gamemaker.h       GameMaker-style wrappers
│  ├─ gk89_construct.h       Construct-style wrappers
│  ├─ gk89_script.h          optional unprefixed script macros
│  └─ gk89_compat.h          compatibility sugar macros
├─ src/
├─ examples/
├─ docs/
└─ build/
```

## Build

```sh
cd giffykin89-0.2/build
make clean
make
```

Manual compile:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Iinclude -c src/*.c
```

## Minimal example

```c
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_WALL   2

int main(void)
{
    gk89_world world;
    int player;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
        GK89_FROM_INT(16), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), 0u);

    gk89_world_add(&world, OBJ_WALL,
        GK89_FROM_INT(0), GK89_FROM_INT(16),
        GK89_FROM_INT(128), GK89_FROM_INT(16), GK89_FLAG_SOLID);

    if (gk_gm_place_free(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(0))) {
        /* GameMaker-style solid check. */
    }

    if (gk_c3_platform_is_on_floor(&world, player)) {
        /* Construct-style semantic condition. */
    }

    if (gk_is_on_floor(&world, player)) {
        /* Neutral style. */
    }

    return 0;
}
```

## Optional shortnames

Shortnames are not enabled by default. To use scriptier names in a small adapter file:

```c
#define GK89_ENABLE_SHORT_NAMES
#include "gk89_script.h"

if (place_free(&world, player, x, y)) { }
if (is_on_floor(&world, player)) { }
if (c3_is_by_wall(&world, player, GK89_SIDE_RIGHT)) { }
```

## Important scope note

GK89 is a **command vocabulary and fixed-point collision layer**, not a full GameMaker or Construct runtime. Its default backend is AABB/static arrays. Pixel-perfect masks, rotated polygons, exact slope solvers and full editor/runtime behavior are intended to be supplied by the host engine or added later behind this API.
