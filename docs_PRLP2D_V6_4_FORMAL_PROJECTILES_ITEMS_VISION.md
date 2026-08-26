# PinkRoseLittlePixel2DEngine v6.4 - Formal Projectiles, Pickups and Zombie Vision

This patch keeps all third_party vendor libraries unmodified and upgrades only engine/bridge/game glue.

## Player projectiles

- `shoot_projectile` now spawns the formal `2D_projectboltbullet` projectile as the visible runtime projectile.
- The old ECS projectile still exists only as an invisible HBX collision proxy so existing damage/regression code is not broken.
- The proxy stores `pbb2d_id` and the formal projectile is rendered by the upgrade bridge.

## Pickups / collectibles

- `pbb_item_system` owns the world pickup runtime.
- `gkinv` owns the player inventory.
- A visible medkit collectible is rendered in the room with an `E` marker.
- Press `E` near the pickup to interact and add a medkit to the inventory.
- Parry moved to `Q` so `E` stays clean as the interaction key.

Runtime flags include:

```text
upgrade_pack.pickups.interact_count
upgrade_pack.pickups.touch_count
upgrade_pack.pickups.last_item
upgrade_pack.pickups.last_gkinv_item
upgrade_pack.pickups.last_qty
upgrade_pack.inventory.medkits
```

## Zombie vision

- The bridge now receives live player and zombie poses from the runner.
- `giffy_vision2d` updates a real sensor from the zombie position/direction against the player target.
- The zombie FPI script now uses `plrvisible=1` before chasing/hurting.
- You can move behind the zombie and inspect the debug cone/raycast overlay.

New FPI conditions:

```text
plrvisible
canseeplr
seeplayer
```

Runtime flags include:

```text
upgrade_pack.vision.detected
upgrade_pack.vision.best_target
upgrade_pack.vision.suspicion
upgrade_pack.vision.zombie_x
upgrade_pack.vision.zombie_y
upgrade_pack.vision.player_x
upgrade_pack.vision.player_y
```

## Controls

```text
F      shoot formal projectile
E      collect/interact with pickup
Q      parry test
Enter  pause menu
Esc    resume from pause, or quit when not paused
Arrows/WASD movement
```

## Validation

Validated with:

```bash
bash build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/v64_proj.ppm
./build/PinkRoseLittlePixel2DEngine_headless --no-save --frames 600 --preview build/v64_soak.ppm
```

Expected projectile regression:

```text
PinkRoseLittlePixel2DEngine projectile regression: spawned>=5 hits>=5 owner_ignored=0
PinkRoseLittlePixel2DEngine headless smoke OK.
```
