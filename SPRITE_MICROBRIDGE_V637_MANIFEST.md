# SPRITE MICROBRIDGE v6.37 MANIFEST

## Added vendors

1. `third_party/staticsprite89`
2. `third_party/imagesequencer89`
3. `third_party/renlist89`
4. `third_party/tilecell89`
5. `third_party/GMSpritestrip89`
6. `third_party/SpriteVerbsMicroBridge89`

## Build wiring

All six vendor cores plus the three original microvendor adapters are present in
`sources_common.txt`; include paths are present in `includes_common.txt`.

## Runtime wiring

`prlp2d_sprite_stack_services` now:

- initializes SpriteVerbsMicroBridge89
- provides AssetRoute89-backed request resolution
- scans discovered image routes for GameMaker `_stripN`
- registers each unique clean GameMaker strip in the bridge
- installs the bridge above the prior SpriteVerbs89 lazy provider
- exposes `prlp2d_sprite_microbridge()`
- uses GMSpritestrip89 instead of a direct SpriteAsset89 GameMaker-strip call

## Validation snapshot

- clean normal engine build: PASS
- 240-frame smoke parity: PASS
- Sprite microvendor bundle tests: PASS
- SpriteVerbsMicroBridge89 strict C89 test: PASS
- SpriteVerbsMicroBridge89 ASan+UBSan standalone: PASS
- integrated bridge audit: PASS
- GameMaker strip audit: 35/35, 189 frames, 0 failures
- new vendor protocol scan: no malloc/calloc/realloc/free/float/double matches in active core sources

The full-engine 6000-frame sanitizer/stress run was not completed in this
execution environment because sprite/image decoding makes that run exceed the
execution ceiling. No claim of a 6000-frame sanitizer pass is made for v6.37.
