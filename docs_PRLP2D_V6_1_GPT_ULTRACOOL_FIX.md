# PinkRoseLittlePixel2DEngine V6.1 GPT Ultracool Fix

This drop-in is based on your `PinkRoseLittlePixel2DEngine_v6_1_projectile_FIXED.zip` patch. Your projectile fix already passed the normal smoke test and the new projectile regression. This pass keeps that work and tightens the remaining engine-lifecycle edges.

## Kept from your projectile fix

- Single GFO `create` lifecycle pass.
- DDSL2 normalized `cooldown_ready.attack` fallback.
- GFO kill during soft entity destroy.
- Projectile owner metadata and owner-hit ignore.
- Bounded projectile/object auto-name helper.
- Projectile regression mode: `--test-projectiles` / `--projectile-test`.
- Projectile smoke result: `spawned=7 hits=5 owner_ignored=0`.

## New fixes in this drop-in

### 1. Soft destroy now fully releases ECS/NUMSYS state

`prlp2d_destroy_entity_soft()` now does the full cleanup chain:

- kills the attached GFO instance;
- destroys attached FPI state;
- hides/moves the entity during teardown;
- destroys world2d body;
- destroys HBX boxes/body;
- clears per-entity script vars;
- clears NUMSYS owner values;
- clears stale `ddsl_self` if the destroyed entity was the active script target;
- calls `ecs_entity_destroy()` so the ECS slot returns to the free stack.

This prevents temporary entities/projectiles from becoming invisible “dead slots” that still consume the fixed ECS pool.

### 2. FPI zombie contact damage is rate-limited

`hurtplayer` now respects the player's HBX invulnerability frames and the FPI slot has a short hurt cooldown. This prevents close-range zombie contact from applying damage every fixed tick during longer runs.

### 3. GFO/DDSL stale-self guards

GFO invokers, handlers, and DDSL script blocks now validate the ECS handle before touching components. `prlp2d_ddsl_target_entity()` also rejects invalid stale entities.

### 4. Safer fixed-buffer formatting

The remaining `sprintf` calls in the runner were converted to `PRLP2D_SNPRINTF` with explicit terminators, keeping the engine aligned with the fixed-buffer style.

### 5. Stricter projectile regression

The headless projectile regression now requires at least five projectile spawns and five hits, not merely one lucky spawn/hit.

## Verification commands

```sh
./build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --no-save --test-projectiles --frames 140 --preview build/projectile_regression_ultracool.ppm
./build/PinkRoseLittlePixel2DEngine_headless --no-save --frames 600 --preview build/fpi_600_ultracool.ppm
```

## Verification result

```txt
Smoke: OK
Projectile regression: spawned=7 hits=5 owner_ignored=0
FPI 600-frame soak: reset_count=0
GCC warnings from runner: 0 after marking old unused helper functions intentionally unused
```

## Files changed

- `src/prlp2d_runner.c`
- `BUILD_STATUS_GPT_ULTRACOOL.txt`
- `docs_G2_V6_1_GPT_ULTRACOOL_FIX.md`
- `PATCH_GPT_ULTRACOOL_V6_1.diff`
