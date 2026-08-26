# PinkRoseLittlePixel2DEngine V5.6 — DDSL2 Ergonomics Expansion

This release expands PinkRoseLittlePixel2DEngine V5.5 without removing any vendored library.
The goal is to make movement/control scripts read more like compact GameMaker-style logic while staying C89-friendly and compatible with old scripts.

## New DDSL2 syntax

### Boolean conditions

```ddsl2
if key.hold A or key.hold LEFT then hspeed = -move_speed
if key.hold D and place_free_right then hspeed = move_speed
```

Supported operators:

```txt
and
or
&&
||
```

### Comma-separated actions

```ddsl2
if key.press busterkey then shoot = 1, image_alpha = 220
```

This is lowered into multiple actions executed left-to-right.

### Decoupled key checks

Old dotted style is still allowed:

```ddsl2
if key.press.f = 1 then shoot = 1
```

New readable style:

```ddsl2
if key.press F then shoot = 1
if key.hold A then hspeed = -2
if key.release SPACE then image_alpha = 255
```

### Key aliases / user-defined bindings

Aliases can be created as variables and used as key names:

```gfo
*create
var busterkey = F
var interactkey = E
```

```ddsl2
if key.press busterkey then shoot = 1
if key.press interactkey then interact = 1
```

This prepares the engine for menu input profiles and remapping without rewriting gameplay scripts.

### Dynamic per-instance variables

Assignments in self scripts persist on the current entity:

```ddsl2
ammo = 30
ammo -= 1
shoot = 1
```

The runner syncs these variables back into the DDSL2 store before each self-script execution.

### `var` and `let`

Inside DDSL2, `var` and `let` lower to ordinary assignment:

```ddsl2
var combo = 0
let attack_key = F
```

Inside GFO create sections, `var` and `let` are parsed as first-class declarations:

```gfo
*create
var move_speed = 2
var busterkey = F
var ammo = 30
```

### Increment/decrement assignment

Supported in DDSL2 action lists:

```ddsl2
ammo -= 1
combo += 1
```

## Raw key names pushed by the runner

The runner now publishes raw keyboard state to DDSL2 using names like:

```txt
key.hold.a
key.press.f
key.release.space
key.down.left
key.frames.shift
```

Supported raw keys include:

```txt
a-z
0-9
left/right/up/down
space
enter
escape
shift/ctrl/alt
tab
backspace
f1-f12
```

Aliases normalize common names such as `ESC`, `RETURN`, `SPACEBAR`, and `VK_LEFT`.

## Demo player script

`game/objects/player.gfo` now declares per-instance variables:

```gfo
var move_speed = 2
var busterkey = F
var interactkey = E
var shoot = 0
```

`game/scripts/player_control.ddsl2` now demonstrates the new syntax:

```ddsl2
hspeed = 0, vspeed = 0, shoot = 0

if key.hold A or key.hold LEFT then hspeed = -move_speed
if key.hold D or key.hold RIGHT then hspeed = move_speed
if key.hold W or key.hold UP then vspeed = -move_speed
if key.hold S or key.hold DOWN then vspeed = move_speed

if key.press busterkey then shoot = 1, image_alpha = 220
if key.release busterkey then image_alpha = 255
```

## Authority model unchanged

No movement authority was moved away from `world2d`.

```txt
DDSL2 / GFO     -> script intent
Giffy Phys2D    -> velocity smoothing / acceleration
world2d         -> authoritative position + collision
GK89            -> query vocabulary / collision words
GXLib2D         -> transforms + camera
VisualStack2D   -> rendering
```

## Build notes

The Linux/headless smoke build was verified with:

```sh
./build_linux_smoke.sh
```

Expected final output:

```txt
IMGCC0 sprite loaded: spr_player_ext <- assets/sprites/player_ext.png [PNG] 16x16 frames=1
IMGCC0 sprite loaded: spr_zombie_ext <- assets/sprites/zombie_ext.gif [GIF] 64x16 frames=4
IMGCC0 sprite loaded: spr_wall_ext <- assets/sprites/wall_ext.bmp [BMP] 16x16 frames=1
GravScript physics profile loaded
PinkRoseLittlePixel2DEngine headless smoke OK. Preview: build/PinkRoseLittlePixel2DEngine_preview.ppm
```
