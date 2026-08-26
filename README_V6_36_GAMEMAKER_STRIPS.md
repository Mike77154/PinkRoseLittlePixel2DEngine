# PinkRoseLittlePixel2DEngine v6.36 - GameMaker Strip Import

This release adds automatic GameMaker-style horizontal strip sprite import to the SpriteAsset89 stack.

## Semantics

- A filename ending in `_stripN` is treated as an N-frame horizontal strip.
- Frames are ordered left-to-right.
- Frame width = decoded image width / N.
- Frame height = decoded image height.
- The clean logical alias removes `_stripN`, while the raw filename alias remains routable.
- Explicit `sa89_define_gamemaker_strip()` is also available when the frame count comes from authoring rather than the filename.
- Non-strip images remain normal static SpriteAsset89 assets.

## Demo test

The supplied MMX files are under `game/assets/sprites/mmx_strips/`. The demo player now declares:

    sprite spr_x_walk

AssetRoute89 resolves that logical GameMaker-style name to `spr_x_walk_strip14.png`; SpriteAsset89 decodes the PNG through imgcc0, sees 14 frames, splits it into 49x53 source rectangles and loops the default clip.

The new CLI audit is:

    ./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --sprite-audit

It decodes and validates every discovered `_stripN` asset through the real image provider.

## Uploaded MMX set

- 36 PNG files total
- 35 `_stripN` animations
- 189 animation frames total
- 1 normal static PNG (`spr_x_climb_start.png`)
- audit result: 35/35 strips passed, 0 failed

## Protocol

The new code remains C89, fixed-capacity and does not add heap allocation or floating-point requirements to SpriteAsset89/AssetRoute89.
