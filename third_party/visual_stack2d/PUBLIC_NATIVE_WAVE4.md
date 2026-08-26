# Public Native Wave 4

Targets covered in this wave:

- GBA
- Nintendo DS
- Game Boy
- NES

What changed:

- `gr-apix` gained explicit target helpers for these four platforms.
- `rendimental` moved these four presenters off the generic profiled-window stub path.
- GBA now uses a direct 16-bit bitmap presenter path.
- NDS now uses a 16-bit bitmap background presenter path on the main screen.
- GB and NES now convert the soft framebuffer into 2bpp deduplicated tiles plus a background map upload path.

Macros for native cross-builds:

- `GR_APIX_CONSOLE_USE_LIBGBA`
- `GR_APIX_CONSOLE_USE_LIBNDS`
- `GR_APIX_CONSOLE_USE_GBDK`
- `RENDIMENTAL_CONSOLE_USE_LIBGBA`
- `RENDIMENTAL_CONSOLE_USE_LIBNDS`
- `RENDIMENTAL_CONSOLE_USE_GBDK`

Notes:

- The GBA/NDS paths are a much more natural fit for the current software-framebuffer bridge.
- The GB/NES path is tileized from the current framebuffer and therefore is intentionally approximate when tile uniqueness exceeds 256 patterns.
