# PinkRoseLittlePixel2DEngine

C89/fixed-point 2D engine runtime. This repository is the canonical home of the engine formerly carried under the old internal engine name.

## Canonical API identity

- Engine: `PinkRoseLittlePixel2DEngine`
- Lowercase C/API prefix: `prlp2d_` / `prlp2d...`
- Uppercase/type prefix: `PRLP2D...`
- Main runner: `src/prlp2d_runner.c`
- Headless target: `build/PinkRoseLittlePixel2DEngine_headless`
- Win32 target: `PinkRoseLittlePixel2DEngine.exe`

The v6.45 rename was validated with the headless build/smoke suite plus display, DDSL2, audio/text, font-runtime, and hot-reload tests. See `API_RENAME_MANIFEST.md` and `VALIDATION_V6_45.txt`.

The source package preserves the project's strict C89/fixed-point architecture and its vendored subsystems; third-party library identities are intentionally not renamed.