# PinkRoseLittlePixel2DEngine v6.45 — Font Runtime

v6.45 turns the v6.44 text service into a project-font runtime instead of a single-font/fallback path.

## Core split

```text
DDSL2 / RPYL / DroVerb89 / HUD / UI
                 |
                 v
            PRLP2DTextStack89
        +-------------------+
        | font alias bank   |
        | style bank        |
        | displayables      |
        +-------------------+
          |              |
          v              v
   MonikaFontCore89   fallback 5x7
          |
     +----+-------------------------+
     |              |               |
 TrueType glyf    CFF/CFF2      containers
 GlyphWifi atlas  PRLP2DOTFRaster89 WOFF1/WOFF2/EOT
     |              |               |
     +--------------+---------------+
                    v
          PRLP2DTextOutputProvider89
                    v
               framebuffer
```

## Font aliases

Up to 16 logical aliases are stored without keeping 16 decoded fonts resident. The stack owns one fixed decoder/raster workspace and switches/reloads aliases into it on demand.

```ini
Font.ui = fonts/interface.ttf
Font.dialogue = fonts/dialogue.otf
Font.title = fonts/title.woff
```

No heap is used to create more aliases.

## Styles

Up to 16 named styles can select:

- font alias
- pixel size
- ARGB color
- left / center / right alignment
- top / middle / bottom vertical alignment
- word wrap and max width
- line spacing
- letter spacing
- outline width/color
- shadow offset/color

Example:

```ini
Style.dialogue.Font = dialogue
Style.dialogue.Size = 18
Style.dialogue.Color = #FFFFFFFF
Style.dialogue.Wrap = 1
Style.dialogue.Width = 280
Style.dialogue.Outline = 1
Style.dialogue.OutlineColor = #FF101018
Style.dialogue.ShadowX = 1
Style.dialogue.ShadowY = 1
Style.dialogue.ShadowColor = #A0000000
```

## DroVerb show syntax

```text
show text HELLO_WORLD
show text@dialogue:subtitle HELLO_WORLD
```

The second form uses style `dialogue` and replaceable tag `subtitle`.

## Word layer

```text
text_font dialogue
text_style dialogue
text_size 18
text_show_style dialogue HELLO_WORLD
```

## Real raster routes

### TTF / SFNT glyf

Uses the existing GlyphWifi fixed-memory atlas and antialias sample setting.

### OTF / CFF / CFF2

v6.45 adds `PRLP2DOTFRaster89`. It consumes Monika OTF Type2/CFF outline commands, flattens cubic curves using integer De Casteljau interpolation, and fills outlines using fixed scanline even/odd intersections.

CFF2 variable fonts render their current/default decoded master/instance through the same outline path. Full UI for arbitrary variation-axis selection is not claimed in v6.45.

### WOFF1 / EOT

These containers are decoded to an SFNT payload, then routed to either the TrueType or CFF raster backend.

### WOFF2

The decoder is vendored. Compressed WOFF2 needs the optional fixed-arena Google Brotli adapter build (`MFC_USE_GOOGLE_BROTLI` / `W2F_USE_GOOGLE_BROTLI`). The normal engine build deliberately does not make Brotli a mandatory system dependency.

## Remaining format caveats

- `giffy_hb_c89_v0_20` is a static shaping layer, not a claim of full HarfBuzz-equivalent shaping for every complex script/font.
- GameMaker sprite-font and MUGEN FNT metadata decoders are preserved, but their external bitmap pages still require page/image provider wiring before they become universal text raster backends.
- The OTF scanline raster is fixed/integer and does not currently promise identical antialias quality to the GlyphWifi TrueType supersampled atlas.
- Large TTC/CJK collections may exceed the default 2 MiB fixed workspace; the compile-time caps are intentionally overrideable.
- No font files are bundled. Fonts are project assets under `game/fonts/` or another game-relative path.
