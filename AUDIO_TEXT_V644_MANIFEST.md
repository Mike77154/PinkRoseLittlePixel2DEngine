# AUDIO_TEXT_V644_MANIFEST

## Added engine services
- `src/prlp2d_audio_stack89.[ch]`
- `src/prlp2d_text_stack89.[ch]`

## Vendored user packages
- `third_party/GoldieAudio89/`
- `third_party/MonikaFontCore89/`

## Audio authority
- GoldieAudio89 owns mixing/voices/recursive consoles.
- PRLP2DAudioStack89 owns asset routing, decoded PCM cache and engine bus naming.
- Audio backend remains a Goldie/KNM concern; gameplay scripts only name assets and buses.

## Text authority
- Monika FontCore owns font decoding/layout/raster facilities.
- PRLP2DTextStack89 owns engine-facing output providers, fallback, persistent text displayables and DroVerb show routing.
- UI and TextOverlay no longer carry a separate runner-local glyph renderer.

## Fixed-memory constraints
The new engine bridges contain no malloc/calloc/realloc/free, float/double, long long or explicit 64-bit integer types.
