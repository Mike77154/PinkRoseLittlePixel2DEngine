# PinkRoseLittlePixel2DEngine V6.1 Projectile / Ammo / Life Rules

This patch expands V6.0 without removing any library.

## Added behavior

- `f` fires a reloadable projectile from `game/scripts/player_control.ddsl2`.
- Ammo is separated from health via NUMSYS value `ammo_magazine`.
- HUD `ammo_text` now binds `player.ammo_magazine`, not `player.health`.
- Player starts with 15 bullets and 45 reserve ammo.
- Projectile damage is 12.
- Zombie health is 60, so 5 bullets destroy it.
- If player health reaches 0, player is reset to spawn with health/ammo restored.
- HBX hit attackers now receive per-entity `hbx_hit`, so `projectile_step.ddsl2` can destroy the projectile after impact.

## Fixed in the projectile audit

- Removed the extra manual GFO `create` tick after `gfo_spawn()`. The runtime already calls `create`, so the duplicate pass was loading combat boxes twice and producing unstable entity state.
- Fixed DDSL2 dotted cooldown lookup for `cooldown_ready.attack`; missing cooldowns now use the same normalized key path as `cooldown_ready_attack`.
- Soft-destroy now kills the attached GFO instance before clearing components, so projectiles stop ticking after impact or lifetime expiry.
- Projectiles store owner metadata on spawn and HBX ignores exact-owner hits, protecting shots that begin near the player body.
- Projectile spawn names now use bounded formatting.
- HBX `traits` parsing now preserves the full trait tail instead of only the first word.
- Added `--test-projectiles` / `--projectile-test` headless regression mode.

## Main editable files

- `game/scripts/player_control.ddsl2`
- `game/scripts/projectile_step.ddsl2`
- `game/objects/player.gfo`
- `game/objects/projectile.gfo`
- `game/combat/projectile.hbx`
- `game/hud/main.bhud`
- `src/prlp2d_runner.c`
- `third_party/ddsl2/src/runtime.c`

## Fire line

```ddsl2
if key.press f and cooldown_ready.attack and ammo_magazine > 0 then shoot = 1, image_alpha = 220, shoot_projectile = "projectile 8 0 12 90 26 0", num_sub = "ammo_magazine 1", cooldown_frames = "attack 12", timer_frames = "muzzle_flash_off 4"
```

## Projectile regression

```sh
./build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/projectile_regression.ppm
```

Expected summary:

```txt
PinkRoseLittlePixel2DEngine projectile regression: spawned=7 hits=5 owner_ignored=0
PinkRoseLittlePixel2DEngine headless smoke OK. Preview: build/projectile_regression.ppm
```

## Authority rule preserved

- `world2d` owns map/body position.
- `HBX` owns combat hits.
- `NUMSYS` owns health/ammo gameplay values.
- `TimeClocker` owns cooldown/timer windows.
