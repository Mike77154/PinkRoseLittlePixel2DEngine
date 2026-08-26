# PUBLIC_NATIVE_WAVE3

Esta ola aterriza el bucket `public_native` sobre seis consolas:

- **SNES**: presenter tile-based 8bpp sobre PVSnesLib (`setMode`, `bgSetMapPtr`, `bgSetGfxPtr`, `dmaCopyVram`, `dmaCopyCGram`, `WaitForVBlank`).
- **Mega Drive**: presenter tile-based 4bpp sobre SGDK (`VDP_loadTileData`, `VDP_fillTileMapRectInc`, `PAL_setPalette`, `SYS_doVBlankProcess`).
- **Saturn**: presenter bitmap RGB1555 sobre Yaul / VDP2 (`vdp2_scrn_bitmap_format_set`, `vdp2_vram_cycp_set`, `vdp2_tvmd_display_res_set`).
- **N64**: mantenido y validado en la ola nueva.
- **Dreamcast**: mantenido y validado en la ola nueva.
- **PSP**: mantenido y validado en la ola nueva.

## Macros nuevas

### gr-apix
- `GR_APIX_CONSOLE_USE_PVSNESLIB`
- `GR_APIX_CONSOLE_USE_SGDK`
- `GR_APIX_CONSOLE_USE_YAUL`

### rendimental
- `RENDIMENTAL_CONSOLE_USE_PVSNESLIB`
- `RENDIMENTAL_CONSOLE_USE_SGDK`
- `RENDIMENTAL_CONSOLE_USE_YAUL`

## Nota de honestidad

La suite local valida el camino host/fallback y la integración del árbol. Las rutas nativas reales quedaron cableadas contra APIs públicas de esos SDKs, pero **no se compilaron aquí** contra PVSnesLib, SGDK ni Yaul porque este entorno no trae esos toolchains instalados.
