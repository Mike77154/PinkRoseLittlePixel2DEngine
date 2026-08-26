# PinkRoseLittlePixel2DEngine v6.32 — CpCwallslideandjump89 providerized

v6.32 keeps the v6.31 dormant macro-mechanic policy and makes the vendored
`CpCwallslideandjump89` independently providerable in four domains:

1. collision / grounded state,
2. wall contact (left/right),
3. input (hold/press aliases),
4. movement (velocity, facing, wallslide state).

Providers use claim/decline semantics and may be mixed. Decline falls back to
the previous callback/snapshot behavior, preserving source compatibility with
the v0.1 module.

The stock MMX DDSL2 teaching script is unchanged byte-for-byte and does not use
this macro-mechanic.
