# PinkRoseLittlePixel2DEngine V5.5 - GK89 Command Vocabulary Layer

This build vendors `giffykin89-0.2` as a **query/command vocabulary mirror** for GameMaker-like and Construct-like collision commands.

## Authority rule

`world2d` remains the authoritative body/collision system. `giffykin89` is rebuilt as a mirror from ECS/world2d state before scripts and after motion. It should answer questions, not own final position.

```txt
DDSL2 / GFO / FPI
   -> giffykin89 command vocabulary mirror
   -> giffy_phys2d velocity smoothing
   -> world2d authoritative move_and_slide
   -> gxlib2d transform/camera
   -> visual_stack2d render
```

## Vendored lib

```txt
third_party/giffykin89/
```

Compiled sources are appended to `sources_common.txt`; include path is appended to `includes_common.txt`.

## DDSL2 built-in query variables

When an object runs `load_script(...)`, the engine fills these variables for the current `self` before executing the script:

```txt
is_on_floor / on_floor / floor
is_by_wall / by_wall
is_by_wall_left / by_wall_left
is_by_wall_right / by_wall_right
is_under_ceiling / under_ceiling
is_jumping
is_falling
is_moving
place_free_right
place_free_left
place_free_down
place_free_up
```

Example:

```txt
if is_by_wall = 1 then image_alpha = 230
if place_free_right = 1 then hspeed = 2
```

## DDSL2 query commands

These commands run a query and write the result back to the DDSL2 store under the same key and to flags:

```txt
place_meeting = "x0 y1 solid"
place_empty = "x16 y0 any"
place_free = "x2 y0"
can_move = "x2 y0"
instance_place = "x0 y0 zombie"
is_on_floor = ""
is_by_wall = ""
is_falling = ""
is_jumping = ""
is_moving = ""
```

Example:

```txt
place_meeting = "x0 y1 solid"
if place_meeting = 1 then vspeed = 0
```

## GFO query invokers

GFO can invoke the same query names. Since GFO invokers do not return a value, the result is written to `FlagStore` with the query name.

```txt
place_meeting("x0 y1 solid")
place_free("x2 y0")
instance_place("x0 y0 zombie")
is_on_floor()
is_by_wall()
```

## Target names

```txt
solid / wall -> solid target
any / all    -> any target
player       -> player type
zombie/enemy -> zombie type
trigger      -> trigger/sensor type
```

## Stability notes

- No DLLs are used.
- No existing lib was removed.
- `giffykin89` does not replace `world2d`.
- Movement remains controlled by V5.4 authority fix: Phys2D smooths velocity only, world2d owns final position.
