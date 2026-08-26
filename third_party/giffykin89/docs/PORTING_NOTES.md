# GK89 Porting Notes

## Coordinate system

GK89 assumes conventional 2D screen coordinates:

- +X is right.
- +Y is down.
- `vy < 0` means rising/jumping.
- `vy > 0` means falling.

This matches the common interpretation used in many 2D engines.

## Fixed point

The default fixed point format is controlled by `GK89_FIX_SHIFT` in `gk89_config.h`. Default is 8 fractional bits.

```c
#define GK89_FIX_SHIFT 8
```

Use:

```c
GK89_FROM_INT(32)
GK89_TO_INT(value)
```

## Static memory

No allocation happens internally. Change capacities before including GK89:

```c
#define GK89_MAX_OBJECTS 256
#define GK89_MAX_RESULTS 128
#define GK89_MAX_EVENTS 128
#include "gk89.h"
```

## Collision backend

The included backend is AABB-based. To plug this into a more advanced engine, replace or extend these functions in `gk89_core.c`:

```c
gk89_rect_overlap
gk89_hit_at
gk89_hit_rect
gk89_hit_point
gk89_hit_circle
gk89_hit_line
```

## Solids vs walls/floors/ceilings

GK89 follows the useful semantic split:

```txt
solid/jumpthru/slope = what kind of obstacle exists
floor/wall/ceiling   = how the current object is touching it
```

So `GK89_FLAG_SOLID` is an object property, while `gk89_is_on_floor`, `gk89_is_by_wall_left`, and `gk89_is_under_ceiling` are contact interpretations.

## Construct-style contact sampling

`is_on_floor` samples one fixed pixel below the object. `is_by_wall_left/right` samples one fixed pixel horizontally. Jump-thru objects count as floor but not as wall.

## GameMaker-style notes

- `gk_gm_place_meeting` uses the caller's AABB moved to the target position.
- `gk_gm_place_empty` checks no collision with target/all.
- `gk_gm_place_free` checks no collision against solid objects.
- `prec` arguments exist in wrappers for source compatibility, but the included backend is AABB unless you extend it.
- `ordered` list arguments are accepted but not sorted in this version.

## Integrating with an existing engine

Recommended flow:

```c
/* 1. Mirror your engine objects into GK89 objects. */
gk89_obj_set_rect(&world, id, x, y, w, h);

/* 2. Run movement/collision queries. */
if (gk_c3_platform_is_on_floor(&world, player)) { ... }
if (gk_gm_place_meeting(&world, player, x, y, OBJ_WALL)) { ... }

/* 3. Read back position/velocity/events. */
obj = gk89_world_get(&world, player);
engine_x = obj->rect.x;
engine_y = obj->rect.y;
```
