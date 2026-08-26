# PinkRoseLittlePixel2DEngine v6.27 - Graphs Femmes Text Overlay Integration

`graphs_femmes` was added as a C89, no-malloc, backend-agnostic multi-line text overlay library.

## Runtime role

In this engine build it acts as the lightweight debug/status text layer above the rectangle renderer.

Current overlay content:

```txt
PinkRoseLittlePixel2DEngine V6.27 GF
HP:<hp>/<max_hp> SHOT:<projectiles> PICK:<pickups>
DDSL:<rules> FPI:<rules>
```

## Files added

```txt
third_party/graphs_femmes/graph_femme_text_overlay.h
third_party/graphs_femmes/graph_femme_text_overlay.c
third_party/graphs_femmes/README.md
third_party/graphs_femmes/REVIEW_ES.md
third_party/graphs_femmes/VALIDATION.txt
third_party/graphs_femmes/examples/example_minimal.c
third_party/graphs_femmes/tests/test_graph_femme_text_overlay.c
```

## Build wiring

```txt
includes_common.txt -> -Ithird_party/graphs_femmes
sources_common.txt  -> third_party/graphs_femmes/graph_femme_text_overlay.c
```

## Runner wiring

`PRLP2DWorld` now owns:

```c
TextOverlayRuntime overlay_rt;
TextOverlayConfig overlay_cfg;
TextOverlayBackend overlay_backend;
char overlay_text[256];
int overlay_ready;
```

The renderer prepares the overlay every frame and draws through:

```c
textoverlay_draw(&w->overlay_backend, &w->overlay_rt, PRLP2D_W, PRLP2D_H, &w->overlay_cfg, now_ms);
```

## Why it fits

This is useful for:

- debug text
- VN-style temporary text overlays
- HUD annotations
- profiler/status panels
- future LUMI/BVH bridge

It keeps the engine portable because the library does not own rendering; the engine supplies callbacks.
