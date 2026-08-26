# v6.41 manifest — Presentation / Camera / Sprite Tiling

## New engine modules

- `src/prlp2d_present_switch89.h`
- `src/prlp2d_present_switch89.c`
- `src/prlp2d_camera_follow89.h`
- `src/prlp2d_camera_follow89.c`

## New tests/tools

- `tests/test_g2_present_switch89.c`
- `tests/test_g2_camera_follow89.c`
- `tools/test_v641_runtime89.sh`
- `tools/test_v641_hotreload.sh`

## Configuration changes

`game/config/GeneralConfig.cfg` and reference config:

- `PresentationProvider = gdi|directx|opengl|memory`
- `PresentationHotReload = 0|1`

## Camera authoring

- `game/main.rpy` loads `cameras/side_follow.nakama`
- `side_follow.nakama` declares viewport/deadzone/lookahead/snap
- runner hardcoded active-player camera formula removed

## Sprite tiling

- GFO `sprite_mode tile|repeat`
- object/entity definitions carry `sprite_tile`
- tiled sprite rendering repeats current SpriteAsset89 frame across entity AABB
- clipping prevents partial edge tiles from drawing outside the solid

## Win32 presentation dependencies

MinGW build links:

- `gdi32`
- `opengl32`
- `d3d9`
- `user32`
- `kernel32`
- `winmm`

## Preserved vendors

No existing presenter/window/sprite vendor was deleted for this revision. `third_party/presentators` is preserved unchanged; the Protocol89 switch path does not call its heap-owning convenience wrappers.
