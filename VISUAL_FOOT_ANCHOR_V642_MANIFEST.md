# v6.42 Visual Foot Anchor Manifest

- Added `PRLP2D_KIND_VISUAL` render-only entity kind.
- Added GFO keywords:
  - `visual_child <object>`
  - `attach_anchor feet|bottom_center`
  - `inherit_facing 0|1`
  - `draw_body 0|1`
- `player.gfo` no longer owns a sprite.
- Added `objects/x_visual.gfo` containing `spr_x_walk`.
- Parent actor remains the physical/control/camera authority.
- Visual child is auto-spawned and linked by parent entity ID.
- Parent deactivation cascades to children.
- `feet` alignment is alpha-aware per current sprite frame.
- Render fallback box can be disabled independently from debug hitbox drawing.
