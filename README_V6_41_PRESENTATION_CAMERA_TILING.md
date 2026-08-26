# PinkRoseLittlePixel2DEngine v6.41 — Presentation Hot Reload + Script Camera + Sprite Tiling

This revision removes three runtime hardcodes that had become visible after the display sextet, Howlund cutover, and sprite stack landed.

## 1. Presentation provider is runtime-selectable

`PRLP2DWorld` no longer owns the final framebuffer array. The active presentation layer owns fixed-capacity framebuffer storage and the world receives only the current buffer pointer.

Configuration lives beside the v6.38 display sextet in `game/config/GeneralConfig.cfg`:

```ini
[Video]
Resolution = 640x360
ScreenScale = fit
Filter = nearest
PresentationProvider = gdi
PresentationHotReload = 1
```

Accepted provider names:

- `gdi`
- `directx` / `dx` / `dx9` / `d3d9`
- `opengl` / `gl`
- `memory` (headless/fallback)

`PresentationProvider` is polled without restarting the world. On a provider change the old backend is shut down, the requested backend is initialized against the existing native Howlund window, and failure falls back safely instead of changing gameplay state.

The provider layer owns the fixed framebuffer used by the engine. GDI, DirectX9 and OpenGL consume the same presentation-owned framebuffer contract, so changing backend does not move framebuffer ownership back into gameplay.

### Win32 implementation note

The Win32 implementations are isolated in `src/prlp2d_present_switch89.c` behind `_WIN32` and are no longer called directly from the runner:

- GDI: `StretchDIBits`
- DirectX: Direct3D 9 surfaces + `StretchRect` + `Present`
- OpenGL: WGL context + texture upload + fixed-function presentation

The runner itself contains no direct `StretchDIBits`, `SwapBuffers`, or `Direct3DCreate9` call.

The older `third_party/presentators` package is preserved. Its convenience wrappers allocate instances with `calloc/free`, so v6.41 does not route the new Protocol89 presentation path through those heap-owning wrappers. The new switch layer keeps the engine-facing path fixed-capacity/no-heap while preserving the older vendor untouched for future sanitization or alternate builds.

## 2. Camera follow is authored by script

`game/cameras/side_follow.nakama` now controls the side-follow camera:

```text
camera side_follow
  mode side_scroll
  target active_player
  viewport 320 180
  deadzone 80 48
  lookahead 48 0
  snap_pixels 1
end
```

`game/main.rpy` explicitly loads it:

```text
load_camera "cameras/side_follow.nakama"
```

The old C formula based on `active_actor - camera_width / 4` was removed.

The camera script controls target, viewport, dead zone, lookahead and pixel snapping. Final camera position is still passed through `GameplayScreenSizeC89`, so scene bounds/clamping remain owned by the display sextet rather than by the camera helper.

A key fix is that the room remains a `640x360` logical scene while the authored camera viewport is `320x180`. A `640x360` camera inside a `640x360` room correctly clamps to `(0,0)` and therefore cannot visibly follow anything.

## 3. Solid sprites can tile over their segment

GFO authoring adds:

```text
sprite_mode tile
```

or the alias:

```text
sprite_mode repeat
```

`game/objects/wall.gfo` uses it for `wall_ext.bmp`.

For tiled entities the current SpriteAsset89 frame is repeated across the entity AABB and clipped to that AABB. The image is not stretched. This means a 16x16 wall tile can cover a floor, step, or vertical wall segment of arbitrary entity dimensions.

Because the current SpriteAsset89 frame is reused, the route is compatible with animated sprite clips/strips as well as static tile images.

## Boundaries

- Window creation/control: Howlund Window Maker 89 + GenWinConfigC89.
- Internal render resolution/output policy: GeneralVideoConfigC89.
- Camera/scene logical dimensions: GameplayScreenSizeC89.
- Final framebuffer/provider switching: PRLP2DPresentSwitch89.
- Sprite decode/animation: SpriteAsset89/imgcc0.
- Solid sprite repetition: entity sprite tiling path.

Changing the presentation provider does not reload the room, reset the camera, or alter gameplay state.

## Platform validation limitation

This environment is Linux and has no MinGW cross toolchain or Win32 runtime. The generic presentation selector, config parser, framebuffer ownership, hot-reload detection, camera path and tiling are compiled/tested here. The actual GDI ↔ DirectX9 ↔ OpenGL backend transition cannot be executed here; it is built under `_WIN32` and the MinGW scripts have the required Win32 libraries configured.
