# PinkRoseLittlePixel2DEngine v6.5 — Formal projectiles + DDSL2 debug toggles

## What changed

- `F` now fires formal `2D_projectboltbullet` projectiles only.
- The old visible/damaging ECS projectile is no longer spawned by the player shot path.
- Formal projectiles now resolve collision against:
  - physics solids/world walls;
  - HBX hurtboxes when available;
  - transform AABB fallback for health entities.
- On object impact, the formal projectile applies damage and releases itself with `ProjectBoltBullet`.
- On wall impact, the formal projectile self-destructs.
- `I` toggles zombie vision debug via DDSL2.
- `P` toggles HBX/entity debug via DDSL2.
- Default hitbox debug is now off at startup.

## Controls

```text
F      formal projectile shot
E      pickup/interact
Q      parry
Enter  pause menu
I      toggle zombie cone/raycast vision debug
P      toggle HBX / entity debug
Esc    close pause / quit
```

## Visual debug legend

- Large square around zombie: GV2D sensor range debug.
- Smaller square: near/peripheral sensor area.
- Pink/blue bar: forward and peripheral axis indicator.
- Gray/green line toward player: raycast / LOS result.
- Blue square: player target center.
- Red square: zombie vision origin.

