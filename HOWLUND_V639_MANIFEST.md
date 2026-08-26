# Howlund Window cutover v6.39 manifest

## Added

- `third_party/howlund_window_maker89/` — upstream Protocol89 package intact
- `src/prlp2d_howlund_window89.h`
- `src/prlp2d_howlund_window89.c`
- `tests/test_g2_howlund_window89.c`
- `tools/test_howlund_window89.sh`
- `tools/validate_v639_howlund_sanitizers.sh`
- `third_party/visual_stack2d/rendimental/rendimental/backends/rend_backend_window_howlund89.c`

## Removed

- `third_party/hwnd_window/`
- `src/prlp2d_rendimental_hwndcore_stub.c`
- `third_party/visual_stack2d/rendimental/rendimental/backends/rend_backend_window_hwnd_core_win32.c`

## Build selection

Common:

- HOWM89 core
- GenWin -> HOWM89 adapter
- generic Rendimental HOWM89 adapter

Win32 extra:

- HOWM89 Win32 backend

X11/Cocoa backends remain optional vendor sources and are not forced into unrelated builds.
