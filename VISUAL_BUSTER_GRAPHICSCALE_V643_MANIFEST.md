# v6.43 manifest

New/changed responsibilities:

- `GraphicsScale89`: pure visual dimension transform utility.
- `PRLP2DObjectDef/PRLP2DEntity.graphic_scale`: per-graphic/animation scale state.
- sprite render provider: nearest-neighbor scaling at presentation time.
- visual foot anchor: scale-aware and render-ratio-aware.
- `withsprite` / `withoutsprite`: hot-reloadable debug inspection modes.
- DDSL2 integer store: preserves exact numeric values instead of booleanizing all integers.
- charged buster audit: explicit medium/big regression gate.

No collision dimensions are modified by GraphicsScale89.
