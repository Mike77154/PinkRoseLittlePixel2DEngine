# PinkRoseLittlePixel2DEngine v6.35 - Sprite Render Fix

v6.35 fixes the missing-sprite regression introduced by the v6.34 Sprite Asset Stack integration.

## Root causes fixed

1. `SpriteAsset89` had an image provider but the engine never installed a real render provider.
2. `.gfo` parsed `sprite ...` but the sprite path was not copied/bound to spawned `PRLP2DEntity` instances.
3. The imgcc0 adapter returned handle `1` for every source and kept only one decoded image, so multiple sprite sources could alias the same workspace.
4. Sprite animation ticking happened only while the UI stack was ready.
5. Entity destruction did not own/release a SpriteAsset89 player because entities had no sprite player lifecycle.

## v6.35 behavior

- GFO `sprite assets/sprites/foo.png` binds automatically when the entity spawns.
- AssetRoute89 still provides logical-name discovery and explicit-path resolution.
- Each live entity owns a SpriteAsset89 player and releases it when the entity is deactivated.
- The engine framebuffer is a real SpriteAsset89 render provider with RGBA -> ARGB alpha blending and horizontal facing flip.
- imgcc0 remains caller-buffered/no-heap. The adapter now uses fixed handle metadata and re-decodes into the shared workspace when switching source handles.
- If sprite resolution/decoding/rendering fails, the old colored rectangle remains as a fallback/debug visualization.

## Compatibility

The v6.34 authoring stack remains available: SpriteVerbs89, Aseprite JSON adapter, RenPy-like list authoring, AssetRoute89 discovery, and imgcc0 0.6.0.
