# PinkRoseLittlePixel2DEngine V6.2 Upgrade Pack Bridge

This drop-in vendors the full upgrade pack under `third_party/` without modifying any vendor source files.

## Vendored libraries

| Engine area | Vendor folder | Companion DSL/runtime role |
|---|---|---|
| Screens / overlays | `third_party/gscreen89` | Widget/screen runtime |
| Screen DSL | `third_party/screenlang` | Ren'Py-like screen parser/cooker |
| Menus | `third_party/gmenu89` | Focus, menu items, sliders, toggles |
| Menu DSL | `third_party/lumi_script` | Declarative menu flow scripts |
| Inventory DSL | `third_party/luvscript` | Gameplay/inventory scripting |
| Inventories | `third_party/gkinv` | Slots, grids, stacks and containers |
| World items | `third_party/pbb_item_system` | Pickups, drops, item effects |
| Projectiles | `third_party/pbb2d` | Projectile pool, weapons and patterns |
| NPC vision | `third_party/gv2d` | FOV, LOS, memory and debug rays |

## Engine-side integration

New engine-owned files:

```text
src/prlp2d_upgrade_pack_bridge.h
src/prlp2d_upgrade_pack_bridge.c
```

The bridge is called from `src/prlp2d_runner.c` during:

```text
prlp2d_app_init()       -> prlp2d_upgrade_pack_init()
prlp2d_update_fixed()  -> prlp2d_upgrade_pack_tick()
prlp2d_vs2d_frame()    -> prlp2d_upgrade_pack_render()
prlp2d_app_shutdown()  -> prlp2d_upgrade_pack_shutdown()
```

The bridge publishes status into the existing `flagstore` using keys such as:

```text
upgrade_pack.ready
upgrade_pack.ready_count
upgrade_pack.status
upgrade_pack.inventory.medkits
upgrade_pack.items.world_active
upgrade_pack.projectiles.active
upgrade_pack.projectiles.spawned
upgrade_pack.vision.detected
upgrade_pack.vision.suspicion
```

It also draws a small top-right overlay through `gscreen89` so the pack is visibly alive in the render path.

## Build changes

`sources_common.txt` now includes all new vendor `.c` files plus `src/prlp2d_upgrade_pack_bridge.c`.

`includes_common.txt` now includes all new vendor include folders.

`build_linux_smoke.sh` and `build_headless_gcc.sh` were kept simple but upgraded to write a response file for the linker. This avoids giant shell strings as the engine grows.

## Verification performed

```text
bash build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/projectile_regression_upgrade_pack.ppm
./build/PinkRoseLittlePixel2DEngine_headless --no-save --frames 600 --preview build/soak_upgrade_pack.ppm
```

Expected boot log:

```text
G2 upgrade pack bridge ready
PinkRoseLittlePixel2DEngine headless smoke OK.
PinkRoseLittlePixel2DEngine projectile regression: spawned=7 hits=5 owner_ignored=0
```

## Vendor rule

All vendor folders are copied as-is. The integration lives only in engine files and build manifests.
