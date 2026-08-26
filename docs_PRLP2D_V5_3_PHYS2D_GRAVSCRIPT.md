# PinkRoseLittlePixel2DEngine V5.3 - Giffy Phys2D + GravScript Integration

This build vendors **giffy_phys2d** and **gravscript** without removing any existing PinkRoseLittlePixel2DEngine libraries.

## Runtime roles

```txt
DDSL2/GFO/FPI       gameplay, objects, AI, scripting
Giffy Phys2D        optional motion layer: target velocity, acceleration, Q16.16 body state
GravScript          declarative physics profile: world, materials, zones, rules
world2d             collision, solids, move_and_slide
hadron              AABB diagnostics
GXLib2D             transforms/camera projection
visual_stack2d      rendering
```

## New files

```txt
third_party/giffy_phys2d/
third_party/gravscript/
game/physics/default.grav
```

## New DDSL2 commands

### Load a physics profile

```ddsl2
load_physics = "physics/default.grav"
```

Aliases:

```txt
physics
gravscript
```

### Enable Phys2D motion for the current object

```ddsl2
phys2d = 1
```

Aliases:

```txt
phys_enable
physics_motion
```

### Drive acceleration

```ddsl2
phys_accel = 0.35
```

`phys_accel` controls how quickly the real body velocity approaches the scripted target velocity.

### Target velocity, GameMaker-like

```ddsl2
hspeed = 2
vspeed = 0
```

When `phys2d = 0`, these act like normal immediate GameMaker velocity variables.

When `phys2d = 1`, these become **target velocity**. The `giffy_phys2d` body eases toward that target using `phys_accel`.

### Speed / direction, GameMaker-like

```ddsl2
speed = 2
direction = 0
```

Direction follows GameMaker convention:

```txt
0   = right
90  = up
180 = left
270 = down
```

## Default player controller

`game/scripts/player_control.ddsl2` now starts with:

```ddsl2
phys2d = 1
phys_accel = 0.35
max_speed = 3

hspeed = 0
vspeed = 0
```

Then input sets target velocity.

## Important design rule

`giffy_phys2d` does **not** replace `world2d`.

```txt
giffy_phys2d proposes motion
world2d clamps it against collision
runner syncs the corrected result back into both systems
```

That means no existing collision system was removed.

## Smoke test

Verified with:

```sh
./build_linux_smoke.sh
```

Expected runtime log includes:

```txt
GravScript physics profile loaded
PinkRoseLittlePixel2DEngine headless smoke OK.
```
