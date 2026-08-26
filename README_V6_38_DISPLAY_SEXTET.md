# PinkRoseLittlePixel2DEngine v6.38 DISPLAY SEXTET

## Why this release matters

v6.37 still let the historical `PRLP2D_W/PRLP2D_H` pair stand in for several different concepts at once. v6.38 introduces explicit state and provider boundaries for:

1. **Native window/client** — OS/window shell responsibility.
2. **Video resolution + presentation** — renderer/output responsibility.
3. **Gameplay camera + scene screen** — game/world responsibility.

Those states may now differ without silently rewriting one another.

Example:

```text
Window/client       1280x720
Video resolution     320x180
CameraSizeDraw       640x360
SceneScreenSize     4000x2250
Presentation        integer/fit/stretch/etc.
```

## Vendored sextet

```text
third_party/genwinconfigc89/
third_party/gwinvrbs89/
third_party/generalvideoconfigc89/
third_party/genvidverbs89/
third_party/gameplayscreensizec89/
third_party/gmplyss89/
```

All six compile independently with ISO C89 pedantic-errors and no dynamic-allocation calls or floating-point types in their active C/header code.

## Engine orchestration

`src/prlp2d_display_stack89.{h,c}` composes the six vendors without merging their responsibilities. Providers remain external:

```text
GenWinConfigC89          -> platform/window provider
GeneralVideoConfigC89    -> renderer/output provider
GameplayScreenSizeC89    -> engine/camera provider
```

The Win32 runner supplies the platform provider. Resizing the Win32 client updates observed WindowSize and Video output size; it does **not** silently change render resolution or gameplay camera size.

## Configuration

`game/config/GeneralConfig.cfg` now owns default window/video configuration. The room declaration, for example:

```text
room lab_boot 640 360
```

now feeds `SceneScreenSize`; those dimensions are no longer ignored by the room loader.

## Presentation modes

The video sextet exposes native, fit/letterbox, stretch, integer, overscan/crop, and fixed integer scale modes plus nearest/linear filtering. The Win32 presentation path uses the computed presentation rectangle instead of assuming `client == framebuffer`.

## DSL / word-layer bridge

The shared action/condition vocabulary routes display verbs before entity verbs. Examples:

```text
if frame_lt 1 then screen_scale integer
if frame_lt 1 then video_resolution 320 180
if frame_lt 1 then camera_size_draw 320 180
if frame_lt 1 then scene_screen_size 4000 2250
```

DDSL2's official emit callback carries one value, so v6.38 preserves string arguments and encodes two-value verbs as a compound pair internally. `prlp2d_display_stack89` accepts `320x180`, `320,180`, or `320:180` as a pair. DSL authors keep the friendly two-token form above.

Conditions include `video_integer_scale`, `video_letterboxed`, `camera_fits_scene`, `camera_clamped`, `window_is_fullscreen`, and the other conditions exported by the six verb vendors.

## Current framebuffer-capacity rule

The historical software framebuffer remains statically backed at a maximum of **640x360** in this release. Active video resolutions may be lower (for example 320x180) and are genuinely rendered at that size. A provider request above the backing capacity is rejected rather than silently overflowing or allocating memory. This keeps v6.38 within the current no-heap architecture while separating the concepts first.

## Win32 note

The Win32 provider code is wired for create/apply/destroy/query and presentation, but this Linux validation environment does not provide a MinGW/Win32 runtime, so the native `.exe` path was not executed here.

## Pre-existing Nakama package gap

The shipped v6.37 baseline already contains a `nakama_camera_dsl` source list that references `nakama_camera_dsl/nkd_build.h`, while that header is absent from the packaged vendor. v6.38 does not invent or delete Nakama code to hide that unrelated issue. Build/validation scripts visibly skip only that vendor when the missing baseline header is detected; the source tree and source list are preserved.
