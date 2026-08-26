# PinkRoseLittlePixel2DEngine v6.28 - BVH+GBAR / LUMI+GMENU UI wiring

## What changed

v6.28 promotes four previously vendored/staged libraries into active runner UI paths:

- **BVH / BigVaderHudder**: boot-time HUD DSL probe and authored HUD intent.
- **GBAR89**: active health/weapon bar renderer through the engine framebuffer callbacks.
- **LUMI**: boot-time menu DSL probe for UI scripting role.
- **GMENU89**: active pause/menu draw-list rendered through the engine text/rect callbacks.

## Runtime slots added

Profiler sections added:

- `ui_bvh_gbar`
- `ui_lumi_gmenu`

The runner now measures these separately from the base `render_rect` pass.

## Smoke/performance

2400-frame comparison on the same sandbox run:

| Build | FPS | ms/frame | RSS KB |
|---|---:|---:|---:|
| v6.27 Graphs Femmes | 2553.19 | 0.3917 | 14572 |
| v6.28 BVH+GBAR LUMI+GMENU | 2242.99 | 0.4458 | 23428 |

Measured UI slots in v6.28:

| Section | ms/frame |
|---|---:|
| ui_bvh_gbar | 0.020833 |
| ui_lumi_gmenu | 0.020833 |

## Notes

The menu is intentionally open in headless preview mode to stress and visualize GMENU/LUMI wiring. In real gameplay this can be gated behind pause/options input.

Vendor sources remain unmodified; the glue is in:

- `src/prlp2d_runner.c`
- `src/prlp2d_upgrade_pack_bridge.c`
- `src/prlp2d_upgrade_pack_bridge.h`
