# PinkRoseLittlePixel2DEngine v6.15 BARE RUNNER PROFILER

## Intent

This build intentionally discards the previous game script stack and rebuilds from a clean `game/` folder while keeping visual assets. The runner was replaced with a generic C89 harness: no `mmx_guard`, no topdown-specific guard, no genre-specific physics hardcoding.

## What was reset

- `game/` was removed and rebuilt from scratch.
- Only `game/assets/` was preserved from the previous build.
- Fresh scripts were authored for every DSL role:
  - `main.rpy` for boot/load order.
  - `.gfo` for object definitions.
  - `.ddsl2` for actor/projectile behavior and opt-in physics.
  - `.fpi` with classic `:conditions:actions` syntax for enemy AI.
  - `.luv` for pickup/inventory semantics.
  - `.bhud` for HUD declarations.
  - `.nakama` for camera behavior.
  - `.lumi` for menu declaration.
  - `.tlptl` for doors.
  - `.atln` for cutscene stub.
  - `.skyhigh.dsl` for control scheme.
  - `.hbx` for hitbox/hurtbox descriptions.
  - `.grav` for named physics constants.

## Runner rules

The runner is generic. It exposes reusable verbs:

- `entity`
- `solid`
- `input`
- `opt-in gravity`
- `opt-in ground friction`
- `opt-in air friction`
- `wall slide`
- `wall jump`
- `dash`
- `projectile lifetime`
- `pickup effects`
- `camera follow`
- `rect renderer`
- `profiling`

Game feel is configured from `game/scripts/actor_motion.ddsl2`, not from a hardcoded MMX function.

## Build flags

- Runner: `-O2`
- Vendor libraries: `-O0` for compile-time sanity in this sandbox.
- Full vendor source list is still compiled and linked through `sources_common.txt`.

## Current measured benchmark

Command:

```sh
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 6000 --preview build/v615_6000.ppm
```

Observed in sandbox:

```text
frames=6000
seconds=0.560000
fps=10714.29
ms_per_frame=0.0933
rss_kb=5048
projectiles_spawned=5
projectile_hits=0
pickups_taken=1
```

The important part is not the absolute FPS number, because headless rect rendering is not the same as Win32 presentation. The important part is that the previous per-frame script-load/parsing behavior is gone and frame cost is stable.

## Current limitation

This pass compiles/links the vendor source list and profiles the new generic runtime slots. It does not honestly exercise every single vendor API function at runtime yet. The file `build/library_integration_order.md` lists the 50-system integration order. The next pass should turn each listed slot into a real API call smoke where the vendor library exposes a safe public function.
