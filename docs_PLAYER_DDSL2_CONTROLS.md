# PinkRoseLittlePixel2DEngine input contract: GameMaker-like keys

The runner exposes these DDSL2 variables every fixed step:

- `key.hold.left` / `key.down.left`: true while held.
- `key.pressed.left` / `key.press.left`: true for exactly one fixed step when the key changes from up to down.
- `key.released.left` / `key.release.left`: true for exactly one fixed step when the key changes from down to up.
- `key.frames.left`: number of fixed steps the key has been held.

The same names exist for:

- `left`
- `right`
- `up`
- `down`
- `action`
- `cancel`
- `debug`

Example DDSL2 controller:

```txt
if key.hold.left = 1 then move = "x-2 y0"
if key.hold.right = 1 then move = "x2 y0"
if key.hold.up = 1 then move = "x0 y-2"
if key.hold.down = 1 then move = "x0 y2"
if key.pressed.action = 1 then say = "pressed"
if key.released.action = 1 then say = "released"
```

GFO can execute external DDSL2 scripts per lifecycle:

```ini
[player]
*step
load_script("scripts/player_control.ddsl2")
```

Aliases supported by the GFO invoker:

- `load_script("path.ddsl2")`
- `script_file("path.ddsl2")`
- `execute_script("path.ddsl2")`
- `exec("path.ddsl2")`

`main.rpy` may prototype without `.yy` rooms:

```renpy
label start:
    object "objects/player.gfo"
    object "objects/zombie.gfo"
    spawn "player" "player" 80 120
    spawn "zombie" "zombie_0" 300 120
```

`.yy` rooms stay optional for complex layouts.
