# Public-native wave 1

This pass starts real native bring-up for the `public_native` bucket on the most reachable console targets:

- Nintendo 64 (`Libdragon`)
- Dreamcast (`KallistiOS`)
- PSP (`PSPSDK`)

## What changed

### gr-apix

For these three platforms the canonical console backends now expose explicit target helpers:

- `gr_n64_target_init / shutdown / present`
- `gr_dreamcast_target_init / shutdown / present`
- `gr_psp_target_init / shutdown / present`

The design stays modular:

- command translation + rasterization stays inside `gr-apix`
- platform presentation is explicit and opt-in through the target helper
- when the SDK macro is not enabled, the target falls back to the hosted staging path so host tests keep working

### rendimental

The canonical presenter backends for:

- `public_native/n64`
- `public_native/dreamcast`
- `public_native/psp`

now have native window/present implementations guarded by SDK-specific macros.

`rendimental` still acts only as presenter/window layer:

- it attaches to `REN_GFX_BACKEND_SOFT_FB`
- it scales/copies the attached soft framebuffer into the native console output path
- it does not absorb `gr-apix`, `grv`, `img`, or `vs2d`

## Cross-build macros

Enable the native path with one of these macros in the corresponding console build:

### gr-apix

- `GR_APIX_CONSOLE_USE_LIBDRAGON`
- `GR_APIX_CONSOLE_USE_KOS`
- `GR_APIX_CONSOLE_USE_PSPSDK`

### rendimental

- `RENDIMENTAL_CONSOLE_USE_LIBDRAGON`
- `RENDIMENTAL_CONSOLE_USE_KOS`
- `RENDIMENTAL_CONSOLE_USE_PSPSDK`

## Current implementation style

This wave is intentionally conservative:

- N64: staged framebuffer -> Libdragon display buffer (`RGBA16` path)
- Dreamcast: staged framebuffer -> KOS VRAM (`RGB565` path)
- PSP: staged framebuffer -> PSP display framebuffer (`RGB565`, double buffered)

That makes the first native pass real and testable without prematurely binding the whole stack to tile/OAM or GPU command-list assumptions.

## Not done yet

This is not the whole `public_native` bucket yet.

The next sensible wave would target one of:

- Wii / GameCube
- PS1
- PS2
- SNES / Mega Drive / GBA / NDS

with the same rule:

- keep `img`, `gr-apix`, `grv`, `rendimental`, and `vs2d` independent
- add native output path per backend, not monolithic platform glue
