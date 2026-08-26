# PinkRoseLittlePixel2DEngine v6.7 - DDSL2 key event argument syntax

This build keeps DDSL2 v6.6 and adds runner-side authoring sugar for key predicates:

```ddsl2
if key_press F then shoot = 1
if key_hold LEFT then hspeed = -move_speed
if key_release SPACE then jump_released = 1
if key_press any then last_input = 1
if key_release * then any_released = 1
```

The runner migrates these forms before executing DDSL2:

```text
key_press F     -> key_press_f
key_hold LEFT   -> key_hold_left
key_release *   -> key_release_any
```

This avoids a giant hand-authored table in scripts. The input bridge already publishes raw keys by name, and v6.7 also publishes aggregate wildcard keys:

```text
key_press_any
key_hold_any
key_release_any
```

Supported key names follow the existing raw key table:

```text
a-z, 0-9,
left, right, up, down,
space, enter, escape,
shift, ctrl, alt, tab, backspace,
f1-f12,
any / * / wildcard
```

Player script migrated examples:

```ddsl2
if key_hold A or key_hold LEFT then hspeed = -move_speed
if key_press F and cooldown_ready_attack and ammo_magazine > 0 then shoot = 1
if key_press Q and cooldown_ready_parry then parry_frames = 8
if key_press I then toggle_vision_debug = 1
if key_press P then toggle_hitbox_debug = 1
```

Vendor libs remain unchanged; this is engine bridge syntax sugar plus script migration.
