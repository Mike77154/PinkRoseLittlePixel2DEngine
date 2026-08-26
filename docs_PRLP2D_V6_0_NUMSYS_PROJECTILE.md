# PinkRoseLittlePixel2DEngine V6.0 - NUMSYS + Scriptable Projectile

Base: V5.9 HBX Combat Boxes.

## What was added

No existing library was removed. V6.0 vendors and integrates:

```txt
third_party/numsys/
```

NUMSYS is the gameplay numeric-values layer:

```txt
health / stamina / infection / armor / ammo.magazine / ammo.reserve / damage
```

`world2d` remains the authority for body position and collision. HBX remains the authority for hit/hurt/push contact. NUMSYS is only the authority for gameplay numbers.

## Runtime flow

```txt
HBX hit event
  -> damage value
  -> NUMSYS health -= damage
  -> ECS health component sync
  -> HUD bind player.health / zombie.health reads NUMSYS first
```

## DDSL2 commands

```ddsl2
num_attach = "health"
num_set = "health 100"
num_add = "health 10"
num_sub = "health 15"
num_max = "health 150"
num_min = "health 0"
num_reset = "health"

health = 100
stamina = 80
infection = 5
ammo_magazine = 15
ammo_reserve = 45
```

DDSL2 receives these variables for the active entity:

```txt
health
health_empty
health_full
health_percent
stamina
infection
armor
ammo_magazine
ammo_reserve
reload_progress
damage
```

## GFO commands

```gfo
num_attach("health")
num_set("health",100)
num_add("health",10)
num_sub("health",25)
num_max("health",150)
```

## Scriptable projectile demo

The player script now uses a reloadable projectile instead of a hardcoded C bullet:

```ddsl2
if key.press busterkey and cooldown_ready.attack then shoot = 1, attack_active = 1, image_alpha = 220, shoot_projectile = "projectile 8 0 12 90 18 0", num_sub = "ammo_magazine 1", hitbox_rearm = "knife", hitbox_enable = "knife 1 6", cooldown_frames = "attack 20", timer_frames = "knife_off 6"
```

Format:

```txt
shoot_projectile = "projectile_type speed direction damage life offset_x offset_y"
```

The projectile behavior lives in editable scripts:

```txt
game/objects/projectile.gfo
game/scripts/projectile_step.ddsl2
game/combat/projectile.hbx
```

`projectile_step.ddsl2`:

```ddsl2
life -= 1
if life <= 0 then instance_destroy = 1
if hbx_hit = 1 then instance_destroy = 1
```

## Notes

- `instance_destroy = 1` is currently a safe soft-destroy: it hides the entity, removes its world2d body, clears HBX boxes/body and parks it offscreen.
- Projectile art is currently a colored rectangle; you can assign a sprite in `projectile.gfo` later without changing C.
- Direction uses the PinkRoseLittlePixel2DEngine/GameMaker-like convention: `0=right`, `90=up`, `180=left`, `270=down`.
