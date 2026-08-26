# PinkRoseLittlePixel2DEngine v6.23 WALLSLIDE FACING AUTHORING

This patch keeps wallslide and walljump authored in DDSL2. It does not use the optional builtin wallslide/walljump module.

## Change

When wallslide is active, actor facing is forced away from the contacted wall:

```text
if ISWallSliding and ISonLeftWall then face 1
if ISWallSliding and ISonRightWall then face -1
```

The rules are placed after normal movement facing rules so wallslide orientation wins only while the derived `ISWallSliding` state is active.

## Contract

- Left wall + off floor + hold left => `mark_wallslide`
- Right wall + off floor + hold right => `mark_wallslide`
- While `ISWallSliding`, left wall faces right and right wall faces left.
- Walljump still requires `ISWallSliding`.
- No builtin wallslide/walljump calls are used in `actor_motion.ddsl2`.
