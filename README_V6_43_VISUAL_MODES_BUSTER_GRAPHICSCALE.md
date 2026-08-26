# PinkRoseLittlePixel2DEngine v6.43 — Visual Modes + Charged Buster Repair + GraphicsScale89

## 1. Visual inspection modes

`game/config/GeneralConfig.cfg` now supports:

```ini
[Debug]
VisualMode = withsprite
VisualOverlay = 1
VisualHotReload = 1
```

Accepted modes:

- `withsprite`: render sprite pixels plus collision box and visual-frame/anchor overlays.
- `withoutsprite`: suppress sprite pixels, render physical bodies/colliders, and keep the visual target frame/feet anchor overlay.

The value is hot-reloaded every 30 frames when `VisualHotReload=1`.
CLI override:

```sh
--visual-mode withsprite
--visual-mode withoutsprite
```

The overlay uses cyan/white physical boxes, a magenta visual-frame box and a yellow foot-anchor marker.

## 2. Charged buster repair

The official DDSL2 store path incorrectly encoded all integers as booleans (`v ? 1 : 0`). Therefore `buster_charge_frames` could never exceed `1`, and conditions such as `> 89` / `> 137` could never select medium or big charged shots.

v6.43 stores exact integer values. A dedicated audit holds shoot long enough for medium and big tiers and requires:

```text
small=2 medium=1 big=1 charge=0
```

Run:

```sh
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --buster-audit
```

## 3. GraphicsScale89

New vendor: `third_party/GraphicsScale89`.

It is C89, integer/Q16 only, no heap, and contains no renderer/filesystem dependency. Scaling remains visual only and never changes collision geometry.

GFO authoring:

```text
graphic_scale 2
graphic_scale 2 3
graphic_scale_percent 150
graphic_scale_percent 150 75
graphic_size 96 64
```

DDSL2/word actions use the same names:

```text
if frame_lt 1 then graphic_scale_percent 200
if frame_lt 1 then graphic_size 96 64
if frame_lt 1 then graphic_scale_reset
```

When the action is issued by a physical actor with a `visual_child`, scaling is applied to the visual child, not the collision box.

Modes:

- factor/ratio: `2x`, `3x`, etc.
- percentage: `150%`, `75%`, etc.
- target size: stretch every current animation frame to a requested logical pixel size.

The same `GS89_Spec` is used for every frame of an animation. Feet anchoring resolves after scaling, so visual scale does not move the collider or break floor contact.

## Validation highlights

- engine clean build: PASS
- normal 1000-frame smoke: gameplay parity retained
- charged buster audit: small=2, medium=1, big=1
- visual mode CLI: both modes verified
- visual mode INI hot reload: `withsprite -> withoutsprite` verified in one process
- GraphicsScale89 strict C89 compile: PASS
- GraphicsScale89 ASan+UBSan: PASS
- DDSL2 200% scale: visual box 98x106 -> 196x212 screen pixels, foot error 0
- DDSL2 target `96x64`: visual box 192x128 screen pixels at current 2x camera/render ratio, foot error 0
- `actor_motion.ddsl2` restored byte-for-byte after temporary validation rules
