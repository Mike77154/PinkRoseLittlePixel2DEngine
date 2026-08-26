# DroVerb89 v0.1.0

Tiny macro-command router. It owns only the verbs `show` and `draw`; it does not know sprites, primitives, text, screens, models, or render APIs. Providers decide what each macro means. Optional adapters connect `show` to SpriteVerbs89 and `draw` to PrimitiveVerbs89 + Primitive2DBridge89.

Examples: `show portrait_eileen`, `show hero spr_x_walk`, `draw rect 10 20 80 40 #ff00ff fill`, `draw star_15 50 50 100 100 #ffffff stroke 2`.
