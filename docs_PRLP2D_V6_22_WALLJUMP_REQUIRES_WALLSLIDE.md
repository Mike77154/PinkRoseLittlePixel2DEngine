# PinkRoseLittlePixel2DEngine v6.22 - Walljump requires Wallslide

## Goal

Fix the walljump contract without hardcoding a Mega Man X-specific walljump guard in the runner.

The important gameplay rule is:

```text
walljump is only legal while wallslide is being executed
```

Touching any wall is not enough. Being on the floor is not enough. Being in air next to a wall without pressing into the wall is not enough.

## Authored DDSL2 rules

`game/scripts/actor_motion.ddsl2` now builds a derived state from normal conditions:

```text
if ISonLeftWall and ISOffFloor and key_hold walkleft then mark_wallslide
if ISonRightWall and ISOffFloor and key_hold walkright then mark_wallslide
if ISWallSliding and vy > 1.60 then set_vy 1.60
if key_press jump and ISWallSliding then wall_jump
```

This means:

```text
left wall + not floor + hold left  -> ISWallSliding = 1
right wall + not floor + hold right -> ISWallSliding = 1
jump press + ISWallSliding          -> wall_jump
```

## New shared condition word

```text
ISWallSliding
is_wallsliding
wallsliding
```

This is a derived per-frame state. It is reset before DDSL2 rules run and must be marked again by scripts.

## New shared action word

```text
mark_wallslide
set_wallsliding
```

This action marks the current actor as wallsliding for the current rule pass. It does not move or clamp by itself.

## Why this is not hardcoded wallslide

The runner does not decide when wallslide happens. The script decides by combining:

```text
ISonLeftWall / ISonRightWall
ISOffFloor
key_hold KEYORALIAS
```

The runner only exposes a generic derived-state word/action pair so DDSL2 can compose higher-level behavior.

## Build result

```text
PinkRoseLittlePixel2DEngine v6.22 DDSL2 WALLJUMP REQUIRES WALLSLIDE headless/profiler OK
frames=240 seconds=0.160000 fps=1500.00 ms_frame=0.6667 rss_kb=14704
projectiles=5 hits=0 pickups=1
official: rpyl=1 ddsl2=1 fpi=1 fpi_ticks=18 gkin_queries=720 gkin_fallback=0 gx2d_writes=1377 ddsl_emits=897 ddsl_rules=19 ddsl_src=1073 keyoralias_generic=1
```
