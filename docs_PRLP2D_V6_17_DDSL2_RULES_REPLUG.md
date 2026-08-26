# PinkRoseLittlePixel2DEngine v6.17 DDSL2 Rules Replug

Goal: keep the v6.16 clean/window runner and re-enable DDSL2 as the rule layer.

## No genre hardcode

The runner does not call MMX/topdown guards. It exposes generic verbs only:

- `accel_x N`
- `face N`
- `jump`
- `wall_jump`
- `dash`
- `dash_step`
- `gravity`
- `friction_ground`
- `friction_air`
- `wall_slide`
- `shoot projectile`
- `toggle_hitboxes`

## Rule syntax

```ddsl2
if key_hold walkleft then accel_x -1
if key_hold walkright then accel_x 1
if key_press jump and on_ground then jump
if key_press shoot then shoot projectile
if off_ground then gravity
if on_ground and not_moving then friction_ground
```

## Key aliases / comodines

Aliases are loaded from Skyhigh before DDSL2:

```text
LEFT walkleft
A walkleft
RIGHT walkright
D walkright
SPACE jump
SHIFT dash
F shoot
```

Literal keys also work:

```ddsl2
if key_press F then shoot projectile
if key_hold LEFT then accel_x -1
```

## Important

Physics is opt-in by rule. Gravity/friction/wall slide do not happen unless the DDSL2 script calls them.
