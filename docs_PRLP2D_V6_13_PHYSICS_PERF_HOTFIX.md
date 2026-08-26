# PinkRoseLittlePixel2DEngine v6.13 - MMX Physics + Performance Hotfix

This patch fixes the v6.12 playable hotfix issues reported during real playtest:

- The game felt slow/laggy.
- Jump could drift upward forever or feel like gravity was not pulling the actor down.
- Projectile scripts were too expensive for a high-fire-rate action platformer.

## Fixes

### 1. Playable actors no longer use Phys2D smoothing

`player.gfo` and `zero.gfo` now use direct fixed-velocity platformer motion instead of `phys2d(1)`.

Mega Man X-like movement needs immediate response. Phys2D smoothing is still useful for other object types and other genres, but it is not the right authority for dash/jump/wall-kick.

### 2. Runtime platformer gravity guard

Added a C89 runtime guard:

```c
static void prlp2d_mmx_platformer_physics_guard(PRLP2D_App *app);
```

It enforces:

- playable actor `phys2d_enabled = 0`
- gravity when not on floor
- max fall clamp
- upward velocity clamp
- floor landing cancels downward velocity
- emergency anti-infinity reset if y becomes wildly negative

The DSL still authors the movement; this guard prevents broken probes or bad smoothing from making the actor fly forever.

### 3. Projectile life no longer parses DDSL2 per projectile per frame

The projectile GFO no longer calls `load_script("scripts/projectile_step.ddsl2")` every frame.

Added:

```c
static void prlp2d_mmx_projectile_life_guard(PRLP2D_App *app);
```

It decrements projectile life and despawns out-of-bounds shots in C89.

### 4. DDSL2 step script cache

`GFO *step -> load_script()` now caches migrated DDSL2 text by full path, avoiding repeated malloc/read/migrate per frame.

This keeps the authoring model while making the playable loop much lighter.

## Files changed

- `src/prlp2d_runner.c`
- `game/objects/player.gfo`
- `game/objects/zero.gfo`
- `game/objects/projectile.gfo`

## Validation

```bash
./build_headless_gcc.sh
build/PinkRoseLittlePixel2DEngine_headless --root game --frames 600 --preview build/v613_soak.ppm --test-projectiles
```

Result:

```text
PinkRoseLittlePixel2DEngine projectile regression: spawned=21 hits=21 owner_ignored=0
PinkRoseLittlePixel2DEngine headless smoke OK
```
