# Public-native wave 2

This pass brings the next four reachable `public_native` console targets onto real native presenter paths:

- PlayStation 1 (`PSn00bSDK`)
- PlayStation 2 (`PS2SDK + gsKit`)
- Nintendo GameCube (`libogc`)
- Nintendo Wii (`libogc`)

## What changed

### gr-apix

For these four platforms the canonical console backends now expose target helpers that keep the `gr-apix` contract clean:

- `gr_ps1_target_init / shutdown / present`
- `gr_ps2_target_init / shutdown / present`
- `gr_gamecube_target_init / shutdown / present`
- `gr_wii_target_init / shutdown / present`

The backends still raster into the staged hosted profile target on all builds.
When the console SDK macro is enabled, the presenter path copies/scales that staged image into the real native output route for the target platform.

### rendimental

The canonical presenter backends for:

- `public_native/ps1`
- `public_native/ps2`
- `public_native/gamecube`
- `public_native/wii`

now have SDK-gated native present implementations wired to public console APIs.

`rendimental` stays in its lane:

- window/presenter selection
- soft framebuffer attachment
- native presentation

It still does **not** absorb `img`, `gr-apix`, `grv`, or `vs2d`.

## Cross-build macros

Enable the native path with one of these macros in the corresponding console build:

### gr-apix

- `GR_APIX_CONSOLE_USE_PSN00BSDK`
- `GR_APIX_CONSOLE_USE_PS2SDK`
- `GR_APIX_CONSOLE_USE_LIBOGC`

### rendimental

- `RENDIMENTAL_CONSOLE_USE_PSN00BSDK`
- `RENDIMENTAL_CONSOLE_USE_PS2SDK`
- `RENDIMENTAL_CONSOLE_USE_LIBOGC`

## Native presentation styles in this wave

- **PS1**: staged framebuffer -> VRAM upload -> double-buffered display/draw env swap
- **PS2**: staged framebuffer -> `RGB565` upload -> textured fullscreen sprite via `gsKit`
- **GameCube**: staged framebuffer -> `GX_TF_RGB565` texture -> full-screen GX quad -> XFB swap
- **Wii**: staged framebuffer -> `GX_TF_RGB565` texture -> full-screen GX quad -> XFB swap

## Why this shape

This keeps the lego split intact:

- `gr-apix` = commands/raster side
- `rendimental` = presenter/window side
- `vs2d` = glue

So the backends become genuinely useful without collapsing the project into one monolithic per-platform layer.
