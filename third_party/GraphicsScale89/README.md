# GraphicsScale89 v0.1.0

A tiny provider-neutral C89 visual scaling utility for images, sprite frames and whole animations.

It owns **no pixels**, renderer, filesystem, sprite runtime or collider. It only resolves visual dimensions/metrics.

Modes:
- identity
- factor/ratio (`2x`, `1/2x`) using Q16 internally
- percentage (`150%`, `75%`)
- fixed target size (`96x64`)

A single `GS89_Spec` can be attached to an animation/player so every current frame is scaled consistently at render time.
