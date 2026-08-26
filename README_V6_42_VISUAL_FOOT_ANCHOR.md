# PinkRoseLittlePixel2DEngine v6.42 — Visual Child / Foot Anchor

This revision separates the controllable/collidable player body from the rendered Mega Man X sprite.

## Authoring

`game/objects/player.gfo` is now the physical/control object only:

```text
object player
kind actor
visual_child x_visual
draw_body 0
w 16
h 24
control 1
...
```

`game/objects/x_visual.gfo` is a render-only child:

```text
object x_visual
kind visual
sprite spr_x_walk
attach_anchor feet
inherit_facing 1
draw_body 0
```

## Semantics

- The parent actor owns movement, collision, camera target, HP, projectiles, and control.
- The visual child owns only the sprite player/render state.
- `kind visual` never participates in solid/projectile/pickup collision tests.
- `inherit_facing 1` mirrors the visual using the parent facing.
- `attach_anchor feet` aligns the last opaque-alpha row of the current sprite frame to the bottom of the parent collider.
- Transparent padding below a frame therefore does not make the character float.
- Different frame heights do not resize or move the collider.
- Deactivating a parent cascades to attached visual children.
- `draw_body 0` hides the physical box during normal rendering; debug hitboxes can still show the collider independently.

## Why alpha-aware feet

The supplied `spr_x_walk_strip14.png` has varying transparent padding below the visible feet across its subimages. Anchoring only by PNG frame height would leave some frames 1–3 pixels above the floor. The `feet` anchor scans the current RGBA frame and uses its last non-transparent row.

## Validation

240 frames:

```text
projectiles=9
pickups=1
gx2d_writes=1394
ddsl_emits=914
visual_attach: draws=1 foot_error_px=0
```

1000 frames:

```text
projectiles=9
pickups=1
gx2d_writes=4434
ddsl_emits=2434
visual_attach: draws=1 foot_error_px=0
```

The educational `actor_motion.ddsl2` remains byte-identical to v6.41.
