# PinkRoseLittlePixel2DEngine game/fonts

This directory is intentionally empty of font binaries.

Register your own project fonts in `game/config/GeneralConfig.cfg`:

```ini
[Text]
DefaultFont = ui
DefaultStyle = default
Font.ui = fonts/interface.ttf
Font.dialogue = fonts/dialogue.otf
Font.title = fonts/title.woff

Style.default.Font = ui
Style.default.Size = 12
Style.default.Color = #FFFFFFFF

Style.dialogue.Font = dialogue
Style.dialogue.Size = 18
Style.dialogue.Wrap = 1
Style.dialogue.Width = 280
Style.dialogue.Outline = 1
Style.dialogue.OutlineColor = #FF101018
```

Supported decode/raster routes in v6.45:

- SFNT / TrueType `glyf`: rasterized by GlyphWifi atlas.
- OpenType CFF / CFF2: rasterized by PRLP2DOTFRaster89 from fixed-point cubic outlines.
- WOFF1: unpack to SFNT, then use the matching TrueType or CFF raster path.
- WOFF2: supported when the optional fixed-arena Brotli build path is enabled.
- EOT: wrapper scan to embedded SFNT, then use the matching raster path.
- GameMaker sprite-font and MUGEN FNT decoders remain available as metadata/asset routes; their bitmap pages still need their corresponding image provider/page wiring.

The built-in 5x7 glyphs are only the last-resort fallback. Set `Fallback5x7 = 0` if missing project fonts should fail visibly instead.

Large font collections (for example some TTC/CJK files) can exceed the default 2 MiB fixed font workspace. Increase `PRLP2DT89_FONT_BYTES_CAP`, `PRLP2DT89_SFNT_BYTES_CAP`, and/or `PRLP2DT89_WORK_BYTES_CAP` at compile time when the project deliberately needs a larger collection.

No system font is required by the engine and no third-party font binary is bundled here.
