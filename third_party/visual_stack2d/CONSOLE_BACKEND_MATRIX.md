# Console backend matrix

This file is the repo-side taxonomy for console backends in **gr-apix** and **rendimental**.

## public-native

- **gb** — SDK: `GBDK-2020`
  - grapix: `public_native/gb/gr_backend_gb.c`
  - rendimental: `public_native/gb/rend_backend_gb.c`
  - why: Public, documented console SDK with supported-console docs.
  - sdk: https://gbdk.org/docs/api/
- **nes** — SDK: `GBDK-2020`
  - grapix: `public_native/nes/gr_backend_nes.c`
  - rendimental: `public_native/nes/rend_backend_nes.c`
  - why: Public SDK docs list NES/Famicom support.
  - sdk: https://gbdk.org/docs/api/docs_supported_consoles.html
- **snes** — SDK: `PVSnesLib`
  - grapix: `public_native/snes/gr_backend_snes.c`
  - rendimental: `public_native/snes/rend_backend_snes.c`
  - why: Public SNES docs include video, backgrounds and sprites.
  - sdk: https://alekmaul.github.io/pvsneslib/
- **gba** — SDK: `devkitPro / gba-dev`
  - grapix: `public_native/gba/gr_backend_gba.c`
  - rendimental: `public_native/gba/rend_backend_gba.c`
  - why: Public Nintendo homebrew toolchain family.
  - sdk: https://devkitpro.org/
- **nds** — SDK: `libnds`
  - grapix: `public_native/nds/gr_backend_nds.c`
  - rendimental: `public_native/nds/rend_backend_nds.c`
  - why: Public docs expose 2D engine, backgrounds and sprites.
  - sdk: https://libnds.devkitpro.org/
- **megadrive** — SDK: `SGDK`
  - grapix: `public_native/megadrive/gr_backend_megadrive.c`
  - rendimental: `public_native/megadrive/rend_backend_megadrive.c`
  - why: Free open Sega Mega Drive development kit.
  - sdk: https://github.com/Stephane-D/SGDK
- **ps1** — SDK: `PSn00bSDK`
  - grapix: `public_native/ps1/gr_backend_psx.c`
  - rendimental: `public_native/ps1/rend_backend_ps1.c`
  - why: Open-source PS1 SDK with toolchain and hardware abstraction libs.
  - sdk: https://github.com/lameguy64/psn00bsdk
- **saturn** — SDK: `Yaul`
  - grapix: `public_native/saturn/gr_backend_saturn.c`
  - rendimental: `public_native/saturn/rend_backend_saturn.c`
  - why: Open-source Saturn dev kit with examples and docs.
  - sdk: https://github.com/yaul-org/libyaul
- **dreamcast** — SDK: `KallistiOS`
  - grapix: `public_native/dreamcast/gr_backend_dreamcast.c`
  - rendimental: `public_native/dreamcast/rend_backend_dreamcast.c`
  - why: Public Dreamcast SDK/OS with framebuffer and video docs.
  - sdk: https://kos-docs.dreamcast.wiki/
- **wii** — SDK: `libogc`
  - grapix: `public_native/wii/gr_backend_wii.c`
  - rendimental: `public_native/wii/rend_backend_wii.c`
  - why: Public GameCube/Wii homebrew C library.
  - sdk: https://github.com/devkitPro/libogc
- **gamecube** — SDK: `libogc`
  - grapix: `public_native/gamecube/gr_backend_gamecube.c`
  - rendimental: `public_native/gamecube/rend_backend_gamecube.c`
  - why: Public GameCube/Wii homebrew C library.
  - sdk: https://github.com/devkitPro/libogc
- **ps2** — SDK: `PS2SDK + gsKit`
  - grapix: `public_native/ps2/gr_backend_ps2.c`
  - rendimental: `public_native/ps2/rend_backend_ps2.c`
  - why: Open-source PS2 SDK and public GS interface.
  - sdk: https://github.com/ps2dev/ps2sdk
- **psp** — SDK: `PSPDEV / PSPSDK`
  - grapix: `public_native/psp/gr_backend_psp.c`
  - rendimental: `public_native/psp/rend_backend_psp.c`
  - why: Open-source PSP SDK with public graphics utility docs.
  - sdk: https://pspdev.github.io/
- **ps3** — SDK: `PSL1GHT`
  - grapix: `public_native/ps3/gr_backend_ps3.c`
  - rendimental: `public_native/ps3/rend_backend_ps3.c`
  - why: Open-source PS3 homebrew SDK with graphics/system libraries.
  - sdk: https://ps3dev-psl1ght.mintlify.app/
- **xbox** — SDK: `nxdk`
  - grapix: `public_native/xbox/gr_backend_xbox.c`
  - rendimental: `public_native/xbox/rend_backend_xbox.c`
  - why: Open-source original Xbox SDK with SDL2 support for 2D graphics.
  - sdk: https://github.com/XboxDev/nxdk
- **xbox360** — SDK: `LibXenon`
  - grapix: `public_native/xbox360/gr_backend_xbox360.c`
  - rendimental: `public_native/xbox360/rend_backend_xbox360.c`
  - why: Public bare-metal Xbox 360 homebrew library.
  - sdk: https://free60project.github.io/libxenon/
- **n64** — SDK: `Libdragon`
  - grapix: `public_native/n64/gr_backend_n64.c`
  - rendimental: `public_native/n64/rend_backend_n64.c`
  - why: Open-source N64 SDK with public display/framebuffer API docs.
  - sdk: https://libdragon.dev/ref/group__display.html

## experimental-public

- **wii_u** — SDK: `WUT`
  - grapix: `experimental_public/wii_u/gr_backend_wii_u.c`
  - rendimental: `experimental_public/wii_u/rend_backend_wii_u.c`
  - why: Public Wii U toolchain, explicitly marked experimental/in-development.
  - sdk: https://wut.devkitpro.org/
- **ps4** — SDK: `OpenOrbis`
  - grapix: `experimental_public/ps4/gr_backend_ps4.c`
  - rendimental: `experimental_public/ps4/rend_backend_ps4.c`
  - why: Public PS4 toolchain exists, but README says headers/stubs may still need updates.
  - sdk: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain

## gated

- **ps5** — SDK: `PS5 payload sdk`
  - grapix: `gated/ps5/gr_backend_ps5.c`
  - rendimental: `gated/ps5/rend_backend_ps5.c`
  - why: Public payload SDK exists, but it targets exploited consoles/payloads rather than a general native app SDK.
  - sdk: https://github.com/ps5-payload-dev/sdk
- **xbox_one** — SDK: `Microsoft GDK / GDKX`
  - grapix: `gated/xbox_one/gr_backend_xbox_one.c`
  - rendimental: `gated/xbox_one/rend_backend_xbox_one.c`
  - why: Public GDK exists, but console-specific graphics APIs and GDKX access remain under NDA.
  - sdk: https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/development-downloads/access-resources?view=gdk-2510
- **xbox_series_s** — SDK: `Microsoft GDK / GDKX`
  - grapix: `gated/xbox_series_s/gr_backend_xbox_series_s.c`
  - rendimental: `gated/xbox_series_s/rend_backend_xbox_series_s.c`
  - why: Public GDK exists, but console-specific graphics APIs and GDKX access remain under NDA.
  - sdk: https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/development-downloads/access-resources?view=gdk-2510

