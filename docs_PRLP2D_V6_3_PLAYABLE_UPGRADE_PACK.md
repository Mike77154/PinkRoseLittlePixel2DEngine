# PinkRoseLittlePixel2DEngine v6.3 - playable upgrade pack

## What changed

This drop keeps every vendored library intact under `third_party/`. Only engine-side glue in `src/` was changed.

### Pink bar / panel
The pink box at the top-right is the `gscreen89` status overlay for the upgrade pack bridge. It is drawn by `screenlang + gscreen89` and shows the readiness/status bar for the 9 vendored libraries.

### Projectiles
The script command `shoot_projectile = "projectile speed direction damage life offset_x offset_y"` now routes each fired shot through the vendored `2D_projectboltbullet` runtime via `prlp2d_upgrade_pack_fire_projectile(...)`.

The existing ECS/GFO/HBX projectile is still spawned for engine collision/render compatibility, but it now receives:

```text
pbb2d_id=<projectboltbullet projectile id>
```

Flags published:

```text
projectile.pbb2d.enabled
projectile.pbb2d.last_id
upgrade_pack.projectiles.game_spawned
upgrade_pack.projectiles.last_id
upgrade_pack.projectiles.last_damage
upgrade_pack.projectiles.last_life
```

### Pause menu
Press `Enter` to toggle the pause menu. While paused, gameplay update is frozen and the vendored `gmenu89` menu receives input:

```text
Enter  = open/close pause
Escape = close pause if open, quit if not paused
Arrow keys = move gmenu89 selection / sliders
```

The pause overlay shows live values from:

```text
gmenu89
lumi_script
gkinv
pbb_item_system
2D_projectboltbullet
giffy_vision2d
```

## Validation run

```bash
bash build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/proj_v63.ppm
./build/PinkRoseLittlePixel2DEngine_headless --no-save --frames 600 --preview build/soak_v63.ppm
```

Observed:

```text
G2 upgrade pack bridge ready
PinkRoseLittlePixel2DEngine projectile regression: spawned=7 hits=5 owner_ignored=0
PinkRoseLittlePixel2DEngine headless smoke OK.
```
