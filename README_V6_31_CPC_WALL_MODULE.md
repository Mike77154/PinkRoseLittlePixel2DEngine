# PinkRoseLittlePixel2DEngine v6.31 — CpCwallslideandjump89

v6.31 keeps the v6.30 Fluidum integration intact and promotes the dormant
native wallslide/walljump idea into a proper vendor module:

`third_party/CpCwallslideandjump89`

## What changed

- The old `src/special_builtins_native.c` is no longer a loose source artifact.
- Its useful mechanic was rewritten as a fixed-point, no-heap, engine-agnostic
  C89 library.
- The original float implementation is archived only as
  `third_party/CpCwallslideandjump89/legacy/special_builtins_native_float_reference.txt`.
- `cpcwallslideandjump89.c` is part of `sources_common.txt`, so the module is
  compiled and linked in normal Linux and Win32 builds.
- The public include path is part of `includes_common.txt`.

## Deliberate non-use by the demo

`game/scripts/actor_motion.ddsl2` is intentionally unchanged.

The stock MMX example remains the educational version of the mechanic:
wall-contact sensors + input conditions + `mark_wallslide` + facing + velocity
cap + `wall_jump` gating. It does not call `CpCwallslideandjump89`, does not
register a hidden alias for it, and does not depend on it.

That separation is intentional:

- **tutorial path:** learn how to construct the mechanic in DDSL2;
- **module path:** reuse the complete ready-made mechanic from C/plugin/host
  code when teaching value is not needed.

## Module contract

The module activates wallslide only when the actor is off-floor, touching a
lateral wall, holding movement toward that wall, and falling faster than the
configured cap. Walljump requires active wallslide plus a jump press and
launches away from the contacted wall.

The host supplies collision and input providers. The module owns no heap and
has no renderer, physics-engine, ECS, ActorSystem or DSL dependency.

## Numeric/runtime policy

- C89
- Q16.16 fixed-point
- no malloc/calloc/realloc/free
- no float/double
- no libm
- no global mutable runtime state

See `third_party/CpCwallslideandjump89/README.md` and
`third_party/CpCwallslideandjump89/docs/API.md`.
