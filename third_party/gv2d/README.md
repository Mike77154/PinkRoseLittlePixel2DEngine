# Giffy Vision 2D Fixed

A small, pure 2D perception module for game AI. It is target-agnostic: the sensor sees generic `gv2d_target` records, not a hardcoded player.

## Design goals

- Caller-owned memory only.
- Fixed-point integer math only.
- No dependency on a renderer, physics engine, tilemap engine, or actor system.
- No runtime trig calls.
- C89-style declarations and headers.
- Works with any target list supplied by the caller.
- Optional line-of-sight callback.
- Optional tile-grid raycast helper.
- Optional memory/suspicion helper.
- Optional debug primitive stream using a caller-supplied buffer.

## Folder layout

```txt
include/gv2d/
  gv2d.h            umbrella include
  gv2d_config.h     fixed-point config and base types
  gv2d_fixed.h      fixed-point and vector helpers
  gv2d_types.h      sensors, targets, world callbacks, query output
  gv2d_cone.h       range and cone tests
  gv2d_sensor.h     full sensor query
  gv2d_los.h        optional grid line-of-sight helper
  gv2d_memory.h     optional last-seen/suspicion helper
  gv2d_debug.h      optional debug primitive stream
src/
  gv2d_*.c
examples/
  tilemap_demo.c
tests/
  test_gv2d.c
```

## Core idea

A sensor has:

```txt
origin
forward direction
range
cone width stored as tan(total_fov / 2)
optional near 360 range
optional peripheral cone
optional world raycast callback
```

Targets are generic:

```c
typedef struct gv2d_target {
    int id;
    unsigned long mask;
    gv2d_vec2 center;
    gv2d_fx radius;
    unsigned int flags;
} gv2d_target;
```

The query writes detections into a buffer you provide:

```c
gv2d_hit hits[16];
gv2d_query query;
int n;

n = gv2d_sensor_query(&sensor, targets, target_count, &world, hits, 16, &query);
```

No storage is created inside the library.

## Minimal use

```c
#include "gv2d/gv2d.h"

#define MASK_ACTOR 0x01UL

static gv2d_fx fx(long n) { return gv2d_fx_from_int(n); }

void run_vision(void)
{
    gv2d_sensor sensor;
    gv2d_target targets[2];
    gv2d_hit hits[2];
    gv2d_query query;
    int found;

    gv2d_sensor_defaults(&sensor);
    sensor.owner_id = 10;
    sensor.detect_mask = MASK_ACTOR;
    sensor.flags = GV2D_SENSOR_SKIP_DISABLED;
    sensor.origin = gv2d_vec2_make(fx(2), fx(3));
    sensor.forward = gv2d_vec2_make(GV2D_FX_ONE, 0);
    sensor.range = fx(8);
    sensor.fov_tan = GV2D_TAN_FOV_90;

    targets[0].id = 20;
    targets[0].mask = MASK_ACTOR;
    targets[0].center = gv2d_vec2_make(fx(6), fx(3));
    targets[0].radius = 0;
    targets[0].flags = 0u;

    targets[1].id = 30;
    targets[1].mask = MASK_ACTOR;
    targets[1].center = gv2d_vec2_make(fx(-1), fx(3));
    targets[1].radius = 0;
    targets[1].flags = 0u;

    found = gv2d_sensor_query(&sensor, targets, 2, 0, hits, 2, &query);
}
```

## Optional line of sight

Provide a `gv2d_world` callback:

```c
gv2d_world world;
world.user = my_world_ptr;
world.raycast_blocked = my_raycast_blocked;
world.target_filter = 0;

sensor.flags |= GV2D_SENSOR_REQUIRE_LOS;
```

Callback shape:

```c
int my_raycast_blocked(
    void *user,
    gv2d_vec2 from,
    gv2d_vec2 to,
    int owner_id,
    int target_id
);
```

Return non-zero when something blocks the sight ray.

## Tile-grid helper

The included `gv2d_grid_raycast_blocked` is a simple Bresenham helper for row-major byte maps.

```c
gv2d_grid grid;
gv2d_world world;

grid.cells = map;
grid.width = MAP_W;
grid.height = MAP_H;
grid.solid_mask = 1u;
grid.tile_size = GV2D_FX_ONE;
grid.out_of_bounds_blocked = GV2D_TRUE;
grid.ignore_start_tile = GV2D_TRUE;
grid.ignore_end_tile = GV2D_TRUE;

world.user = &grid;
world.raycast_blocked = gv2d_grid_raycast_blocked;
world.target_filter = 0;
```

## Fixed-point format

By default the package uses `GV2D_FX_SHIFT = 8`, meaning 1 world unit is `256` raw units.

You may override it at compile time:

```sh
cc -DGV2D_FX_SHIFT=16 ...
```

The cone test does not need normalized direction vectors. It compares cross/dot using `tan(total_fov / 2)`, so scaling the forward vector does not change the angle result.

## Build

```sh
make
make test
./build/tilemap_demo
```

Or compile the source files directly into your engine.

## Debug rendering

`gv2d_debug_sensor` and `gv2d_debug_hit_ray` write abstract primitives into a caller-owned array. Your engine decides how to draw them.

```c
gv2d_debug_prim prims[32];
gv2d_debug_stream stream;

gv2d_debug_stream_init(&stream, prims, 32);
gv2d_debug_sensor(&stream, &sensor, 0x01UL);
```

## Typical AI loop

```txt
1. Build/update sensor from the agent transform.
2. Call gv2d_sensor_query with any target array.
3. Feed best hit into gv2d_memory_update_from_query.
4. Your state machine decides patrol / investigate / chase.
5. Draw debug primitives when needed.
```

