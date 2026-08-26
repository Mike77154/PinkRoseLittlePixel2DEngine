# PinkRoseLittlePixel2DEngine Projectile Audit Fix Report

## What was broken

The projectile path had multiple state problems stacked together:

1. `gfo_spawn()` already executed the object's `create` lifecycle, but the runner executed `create` again immediately after spawn.
2. `player_control.ddsl2` used `cooldown_ready.attack`, while the DDSL2 fallback for first-time cooldown checks only recognized the underscored normalized form.
3. Soft-destroy cleared engine components but did not kill the attached GFO runtime instance.
4. Shots could start inside/near the player HBX without explicit owner metadata.
5. Some formatting/parsing paths were loose compared with the engine's fixed-buffer standard.

## What was changed

- Removed duplicate GFO `create` execution in `prlp2d_spawn_object()`.
- Fixed DDSL2 cooldown-ready lookup after key normalization.
- Added GFO kill during soft entity destroy.
- Added projectile owner metadata and exact-owner HBX ignore.
- Added bounded projectile/object auto-name helper.
- Added headless projectile regression mode: `--test-projectiles` / `--projectile-test`.
- Adjusted player fire line to lowercase `f` and safe spawn offset `26`.
- Kept projectile damage at `12` and zombie health at `60`, so five hits still destroy the zombie.
- Preserved all third-party libraries; no libs were removed.

## Tests run

```sh
./build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/projectile_regression.ppm
```

Result:

```txt
PinkRoseLittlePixel2DEngine projectile regression: spawned=7 hits=5 owner_ignored=0
PinkRoseLittlePixel2DEngine headless smoke OK. Preview: build/projectile_regression.ppm
```

## Notes

Only non-fatal unused-helper warnings remain in the GCC build. They were left intact because they are engine/library helpers and the audit requirement was to avoid removing libraries.
