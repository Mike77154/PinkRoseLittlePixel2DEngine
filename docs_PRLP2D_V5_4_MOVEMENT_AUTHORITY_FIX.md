# PinkRoseLittlePixel2DEngine V5.4 - Movement Authority Fix

## Bug fixed

V5.3 allowed `giffy_phys2d` to integrate position with `gp2_world_step()` before `world2d` resolved collision. Near walls this produced a tug-of-war:

```txt
Phys2D position -> world2d clamp -> Phys2D residual -> wall suction
```

## New authority rule

```txt
DDSL2/GFO = desired motion
giffy_phys2d = velocity smoothing only
world2d = authoritative position/collision
gxlib2d = transform/camera
visual_stack2d = render
```

## Player setup

`phys2d`, `phys_accel`, and `max_speed` moved to `game/objects/player.gfo` in `*create`:

```txt
phys2d(1)
phys_accel_milli(350)
max_speed(3)
```

`game/scripts/player_control.ddsl2` now only sets per-step desired velocity:

```txt
hspeed = 0
vspeed = 0
if key.hold.left = 1 then hspeed = -2
if key.hold.right = 1 then hspeed = 2
if key.hold.up = 1 then vspeed = -2
if key.hold.down = 1 then vspeed = 2
```

## Collision behavior

When `world2d` blocks an axis, PinkRoseLittlePixel2DEngine now clears that axis velocity and target velocity for Phys2D. This prevents residual push into walls.


Note: GFO invokers use integer arguments, so fractional Phys2D acceleration is configured with `phys_accel_milli(350)` for 0.350 px/step^2. DDSL2 still accepts `phys_accel = 0.35`.
