# PinkRoseLittlePixel2DEngine v6.39 HOWLUND WINDOW CUTOVER

v6.39 removes the old `third_party/hwnd_window` package and makes Howlund Window Maker 89 the native-window mechanism below the v6.38 display sextet.

## Final authority split

```text
GWinVrbs89 / DDSL2
        |
GenWinConfigC89              window policy/state
        |
PRLP2DHowlundWindow89            provider adapter
        |
Howlund Window Maker 89      universal window facade
        |
Win32 / X11 / Cocoa / custom backend
```

The video and gameplay branches remain separate:

```text
GeneralVideoConfigC89  -> render resolution / presentation rectangle
GameplayScreenSizeC89  -> camera draw size / scene logical size
```

HOWM89 therefore never receives render resolution, camera size, room size, sprite data, input, or timing.

## What was removed

- `third_party/hwnd_window/`
- `src/prlp2d_rendimental_hwndcore_stub.c`
- Rendimental `REN_WIN_BACKEND_HWND_CORE`
- direct `CreateWindow` / `RegisterClass` window creation from the PinkRoseLittlePixel2DEngine runner

## What replaced it

- `third_party/howlund_window_maker89/`
- `src/prlp2d_howlund_window89.[ch]`
- `REN_WIN_BACKEND_HOWM89`
- generic fixed-capacity Rendimental HOWM89 adapter
- bundled HOWM89 Win32 backend in `sources_win32_extra.txt`

The Win32 runner still owns its message pump and GDI framebuffer presentation. That is deliberate: HOWM89 owns native window creation/control; GDI remains a presentation backend.

## Provider behavior

`PRLP2DHowlundWindow89` maps `gwc89_config` to HOWM89 operations:

- title
- client size
- explicit position
- visible/hidden
- resizable
- decorated/borderless
- topmost
- fullscreen / borderless fullscreen
- client-size query
- native handle retrieval for host/presenter integration

The adapter is OS-agnostic. Only the host selects/registers an OS backend.

## Rendimental

Rendimental now exposes `REN_WIN_BACKEND_HOWM89`. Its wrapper pool is static and fixed-capacity, so the new window adapter does not add heap ownership.

## Notes

- `CenterOnCreate` on the bundled Win32 host calculates the desired position from Win32 screen metrics, then performs the move through HOWM89.
- `MonitorIndex` remains configuration state but HOWM89 v1.0.0 does not expose monitor enumeration yet. This was not implemented by the previous v6.38 provider either.
- Historical HOWM89 migration documentation still names the old HWND-like API so users can migrate old code; those names are not active PinkRoseLittlePixel2DEngine dependencies.
