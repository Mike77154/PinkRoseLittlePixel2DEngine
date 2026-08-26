# FONT RUNTIME v6.45 manifest

## New/expanded engine modules

- `src/prlp2d_text_stack89.[ch]` — v0.2.0 font bank, styles, project-font loading, displayables.
- `src/prlp2d_text_otf89.[ch]` — fixed C89 CFF/CFF2 outline raster.
- `src/word_actions.c` — font/style verbs.

## Vendored decoder/runtime base

`third_party/MonikaFontCore89/` is retained intact, including:

- SFNT/TTF decoder
- GlyphWifi TrueType raster/atlas
- OTF CFF/CFF2 decoder/interpreter
- WOFF1 decoder
- WOFF2 decoder + optional fixed-arena Brotli adapter
- EOT decoder
- GameMaker sprite-font metadata decoder
- MUGEN FNT codec
- static shaping layer

## Default fixed capacities

- font bytes: 2 MiB
- SFNT conversion bytes: 2 MiB
- decoder work: 2 MiB
- atlas: 512×512 bytes
- font aliases: 16
- styles: 16
- displayables: 32
- TTF cached glyphs: 160
- OTF cached glyphs: 160

All capacities can be changed at compile time where guarded by `#ifndef`.

## Protocol89 status of new modules

The v6.45 wrapper/raster sources use C89 integer/fixed-point code and do not call malloc/calloc/realloc/free or use float/double/long long/explicit 64-bit integer types.

The vendored FontCore tree is compiled with its existing strict fallback switches, including `GWT_USE_LONG_LONG=0` for GlyphWifi.
