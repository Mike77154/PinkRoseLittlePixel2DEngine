# PinkRoseLittlePixel2DEngine V5.9 HBX Combat Boxes Layer

V5.9 vendors `hbx_c89_fixedpoint` as a combat semantic layer on top of V5.8.
Nothing from V5.8 was removed.

## Roles

```txt
world2d         = authority for map position, solid collision and slide
giffy_phys2d    = smooth motion / acceleration
hbx             = hitbox, hurtbox, pushbox combat events
giffykin89      = GameMaker/Construct query vocabulary
timeclocker     = cooldowns, active windows, hitstop windows
BVH + gbar89    = HUD / bars / ECG
```

HBX does **not** own the player's world position. The runner syncs ECS/world2d poses into HBX, steps HBX, consumes combat events, then applies gameplay consequences such as damage, knockback and hitstop.

## GFO commands

```gfo
hurtbox("body", -10,-12, 10,12)
pushbox("push", -8,-10, 8,10)
hitbox("knife", 10,-8, 32,8, 14,8,0,4)

hitbox_enable("knife", 1, 6)   # enable for 6 frames
hitbox_enable("knife", 0)
hitbox_rearm("knife")
hit_damage("knife", 14)
hit_knockback("knife", 8,0)
hitstop("knife", 4)
hitbox_frames("knife", 2,4)    # animation-frame box window
parrybox("parry", -14,-14, 18,12)
parry_frames(8)
armor_traits("strike")
load_combat("combat/player.hbx")
load_air("combat/sample_mugen.air")
```

## DDSL2 commands

```ddsl2
hitbox_enable = "knife 1 6"
hitbox_enable = "knife 0"
hitbox_rearm = "knife"
hit_damage = "knife 14"
hit_knockback = "knife 8 0"
hitstop = "knife 4"
hitbox_frames = "knife 2 4"
parry_frames = 8
armor_traits = "strike"
load_combat = "combat/player.hbx"
load_air = "combat/sample_mugen.air"
```

## Published script variables

```txt
hbx_hit
hbx_push
hbx_parry
hbx_damage
hbx_hit_damage
hbx_hitstun
hbx_last_attacker
hbx_last_victim
hitstop_frames
parry_frames_left
```

## Demo

The player loads `game/combat/player.hbx` and the zombie loads `game/combat/zombie.hbx`.
The default player script arms `knife` when `busterkey` is pressed and `cooldown_ready.attack` is true:

```ddsl2
if key.press busterkey and cooldown_ready.attack then shoot = 1, attack_active = 1, image_alpha = 220, hitbox_rearm = "knife", hitbox_enable = "knife 1 6", cooldown_frames = "attack 20", timer_frames = "knife_off 6"
if timer_done.knife_off then attack_active = 0, image_alpha = 255, hitbox_enable = "knife 0", timer_clear = "knife_off"
```

## Combat file formats

### `.hbx` / `.combat`

Line-based minimal format:

```txt
hurtbox body -10 -12 10 12
pushbox push -8 -10 8 10
hitbox knife 10 -8 32 8 14 8 0 4
traits knife strike
frames knife 2 4
enable knife 0
parrybox parry -14 -14 18 12
```

### `.air` MUGEN subset

The bridge recognizes a tiny MUGEN AIR subset:

```txt
Clsn1[0] = 10,-8,32,8   # hitbox
Clsn2[0] = -10,-12,10,12 # hurtbox
```

MUGEN AIR is primarily an animation format and can contain collision boxes as `Clsn1` and `Clsn2`; PinkRoseLittlePixel2DEngine imports those boxes as basic HBX boxes.

## Safety rules

- HBX push events are published/debugged, but do not replace world2d collision.
- Hitboxes default disabled. Use `hitbox_enable` for active frames.
- Hurtboxes and pushboxes default active.
- Hitboxes use `ONCE_PER_ARM`, so `hitbox_rearm` is called whenever an attack starts.
- `debug_draw = 1` draws HBX boxes: red hitboxes, green hurtboxes, yellow pushboxes, blue parry boxes.
