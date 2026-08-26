# PinkRoseLittlePixel2DEngine v6.37 - Sprite Microbridge

v6.37 integrates the four sprite microvendors plus GMSpritestrip89 behind a lazy
SpriteVerbs89 bridge.

## New vendored modules

- `StaticSprite89`
- `ImageSequencer89`
- `RenList89`
- `TileCell89`
- `GMSpritestrip89`
- `SpriteVerbsMicroBridge89`

The original optional microvendor adapters are also compiled:

- RenList89 -> ImageSequencer89
- TileCell89 -> ImageSequencer89
- ImageSequencer89 -> StaticSprite89

## Unified path

```text
DDSL2 / RPYL / GFO / future DSL
              |
              v
        SpriteVerbs89
              |
              v
   SpriteVerbsMicroBridge89
      /       |       |       \
 Static   ImageSeq  RenList  TileCell  GMStrip
      \       |       |       /        /
               v
          SpriteAsset89
               |
       image/render providers
```

The bridge is lazy. A source is converted to SpriteAsset89 only when a verb asks
for the logical asset for the first time.

## Provider chain

The bridge supports an opaque image-request resolver. The engine connects it to
AssetRoute89, so microvendors may use logical requests instead of filesystem
paths. If a logical asset is not registered in the bridge, the previous
SpriteVerbs89 lazy provider is called as fallback.

## GameMaker strips

AssetRoute89 discovers `_stripN` images. v6.37 registers the clean aliases in
the microbridge and GMSpritestrip89 performs the subimage split. Therefore a
normal verb call can now do:

```text
sprite_play spr_x_walk:default
```

without a path, extension, `_strip14`, or GameMaker-specific knowledge in the
calling DSL.

## Semantic preservation

The bridge maps the common representation available in SpriteAsset89:

- logical image request/path
- source rectangle
- integer origin/offset
- frame duration
- clip name
- loop mode

Microvendor hints not yet representable by SpriteAsset89, such as tint and
per-frame scale hints, remain in the source microvendor and are not silently
reinterpreted.

## Audits

```sh
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --sprite-audit
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --sprite-bridge-audit
```

Standalone bridge test:

```sh
./tools/test_sprite_microbridge89.sh
```
