# PinkRoseLittlePixel2DEngine v6.40 — Primitive + DroVerb stack

Adds `primitive2d_database89` as a vendor, `Primitive2DBridge89`, `PrimitiveVerbs89`, and `DroVerb89`.

- `Primitive2DBridge89`: provider-driven normalized geometry → points/lines/fill spans.
- `PrimitiveVerbs89`: figure nouns only. `rect` maps to `rectangle`; all 720 canonical names and database aliases remain available.
- `DroVerb89`: only the macro verbs `show` and `draw`; provider routing keeps them open to sprites, text, screens, models, primitives, etc.
- DDSL word layer recognizes `draw <figure>` and queues it at the current entity bounds. `show <asset>` routes through the same macro layer to SpriteVerbs89.

Design inspiration: Pygame's compact `draw` family and Ren'Py's high-level `show`, but macro and noun are deliberately separated: `draw rect`, not `draw_rect`.
