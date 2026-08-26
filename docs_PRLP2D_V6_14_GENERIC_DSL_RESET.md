# PinkRoseLittlePixel2DEngine v6.14 Generic DSL Reset

This build removes genre-specific runtime guards from the fixed update loop.
There is no MMX/topdown movement injection in the runner path.

## New rule

The runner provides generic primitives only:

- `hspeed`, `vspeed`, `hspeed_add`, `vspeed_add`
- `phys2d = 0/1`
- collision probes: `is_on_floor`, `is_by_wall`, `is_by_wall_left`, `is_by_wall_right`
- timers/cooldowns
- projectile spawning
- HBX enable/disable

The game decides everything from DSL.

## Main scripts rebuilt from zero

- `game/scripts/actor_platformer.ddsl2`
- `game/scripts/projectile_life.ddsl2`
- `game/scripts/drone_basic.fpi`
- `game/scripts/turret_basic.fpi`
- `game/scripts/maverick_basic.fpi`
- `game/rooms/rm_dsl_reset_lab.yy`

## Performance changes

- Coarse room: 96 instances reduced to a small reset room.
- Debug draw off by default.
- visual smoothing off by default.
- No per-frame capsule script.
- No hardcoded MMX physics/control/projectile life guards.

## Physics authoring convention

In GFO:

```text
var use_gravity = 1
var use_ground_friction = 1
var use_air_friction = 0
var use_wall_slide = 1
var use_wall_jump = 1
var use_dash = 1
var use_phys_smooth = 0
```

In DDSL2:

```text
if use_gravity = 1 and is_on_floor = 0 then vspeed_add = gravity_step
if use_ground_friction = 1 and is_on_floor = 1 and move_axis = 0 and hspeed > 0 then hspeed = hspeed - ground_friction
```
