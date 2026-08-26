# PHASE WAVE3 RESULTS

## Scope
- SNES public-native backend bring-up (PVSnesLib tile-mode presenter)
- Mega Drive / Genesis public-native backend bring-up (SGDK tile-mode presenter)
- Saturn public-native backend bring-up (Yaul bitmap presenter)
- N64 / Dreamcast / PSP refined and kept under the same wave3 validation bucket

## Commands run locally

```sh
sh build_demo.sh
sh run_public_native_wave3_suite.sh
```

## Outcome
- demo generated: `build/demo_vs2d.ppm`
- `public-native wave1 suite ok`
- `public-native wave2 suite ok`
- `public-native wave3 suite ok`

## Honest caveat
The native console paths are compile-gated behind SDK macros and were validated here through the host/fallback route plus C89 integration builds.
This container does not ship with PVSnesLib, SGDK, Yaul, Libdragon, KallistiOS or PSPSDK installed, so cross-compiling each native path against the real console SDKs still needs to happen on a machine with those toolchains.
