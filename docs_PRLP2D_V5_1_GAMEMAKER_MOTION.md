# PinkRoseLittlePixel2DEngine v5.1 - GameMaker-like Motion Patch

This patch changes the player/script motion model from single-frame `move = "x1 y0"` steps into persistent GameMaker-style instance motion variables.

## Reference behavior copied conceptually from GameMaker

GameMaker offers two practical motion routes:

1. Direct position changes: `x += 1`, `y += 0`, or direct `x`, `y` assignment.
2. Velocity/vector motion: `hspeed`, `vspeed`, or `speed` + `direction`.

PinkRoseLittlePixel2DEngine now mirrors this split while keeping world2d as the collision authority and gxlib2d as the transform/camera/render helper.

## New / improved DDSL2 commands

### Direct position

```ddsl2
x = 100
y = 80
position = "100 80"
move = "x1 y0"
xadd = 1
yadd = -1
```

Use these for warps, nudges, knockback, grid motion, or scripted correction. They are intentionally consumed as one-step deltas where applicable.

### Velocity variables

```ddsl2
hspeed = 2
vspeed = 0
```

`hspeed` and `vspeed` persist like GameMaker instance variables until a script changes them. A player controller should usually clear them first each step:

```ddsl2
hspeed = 0
vspeed = 0
if key.hold.left = 1 then hspeed = -2
if key.hold.right = 1 then hspeed = 2
if key.hold.up = 1 then vspeed = -2
if key.hold.down = 1 then vspeed = 2
```

### Speed + direction

```ddsl2
speed = 3
direction = 0
```

Direction convention:

```txt
0   = right
90  = up
180 = left
270 = down
```

Setting `speed` or `direction` updates the derived `hspeed/vspeed`, following GameMaker's practical model.

### Acceleration / impulse

```ddsl2
accel_direction = 0
accel = 1
```

or:

```ddsl2
accel_x = 1
accel_y = 0
```

Acceleration is a one-step impulse in v5.1. Gravity and friction are intentionally left for a later patch.

## Runtime pipeline

```txt
DDSL2 / GFO Step
  -> set x/y, hspeed/vspeed, speed/direction, accel
  -> PinkRoseLittlePixel2DEngine motion phase computes subpixel fixed motion
  -> world2d receives integer collision deltas and resolves slide/collisions
  -> gxlib2d transform/camera uses visual smoothing
  -> visual_stack2d draws the final sprite
```

## Why this reduces takatakataka

The old player controller used direct `move = "x±N y0"` every frame. Even at speed 1, that feels like a small grid snap.

v5.1 adds:

- persistent velocity variables
- fixed-point subpixel accumulators
- visual interpolation (`visual_x_fp`, `visual_y_fp`)
- camera smoothing (`camera_smooth`, default 8)
- world2d collision remains deterministic

## Camera command

```ddsl2
camera_smooth = 8
```

Lower values are tighter; `1` is hard camera lock. Higher values are smoother but laggier.
