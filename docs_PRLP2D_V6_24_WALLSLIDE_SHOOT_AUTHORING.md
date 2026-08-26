# PinkRoseLittlePixel2DEngine v6.24 — Wallslide Shoot Authoring

Goal: preserve the DDSL2-authored wallslide/walljump rules, but allow Mega Man X-style shooting while wallsliding.

## Issue

In v6.23, the generic shoot rule executed before wallslide facing rules:

```text
if key_press shoot then shoot projectile
...
if ISWallSliding and ISonLeftWall then face 1
if ISWallSliding and ISonRightWall then face -1
```

So if the actor was holding into the wall, the projectile could inherit the old/input-facing direction and spawn into the wall. It looked like the actor could not shoot during wallslide.

## Fix

The shoot rule now runs after the wallslide-facing rules:

```text
if ISWallSliding and ISonLeftWall then face 1
if ISWallSliding and ISonRightWall then face -1
if key_press shoot then shoot projectile
```

No special builtin wallslide/walljump is used here. This remains pure authoring over generic actions.

## Contract

- Left wallslide: hold left against left wall, actor faces right, shot travels right.
- Right wallslide: hold right against right wall, actor faces left, shot travels left.
- Walljump still requires `ISWallSliding`.

## Files changed

- `game/scripts/actor_motion.ddsl2`
- `docs_G2_V6_24_WALLSLIDE_SHOOT_AUTHORING.md`
