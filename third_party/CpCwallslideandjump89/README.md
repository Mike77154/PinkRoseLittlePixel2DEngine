# CpCwallslideandjump89

`CpCwallslideandjump89` is a vendored, engine-agnostic C89 macro-mechanic for a
Mega Man X-style wallslide + walljump pair.

## Contract

Wallslide activates only when the actor:

1. is off the floor,
2. touches a lateral wall,
3. holds movement toward that wall, and
4. is falling faster than the configured slide cap.

Walljump activates only while wallslide is active and the jump alias is
pressed. The jump launches away from the contacted wall and clears the derived
wallslide state.

## Policy

- C89 core.
- Fixed-point Q16.16 values (`long` storage, scale 65536).
- No malloc/calloc/realloc/free.
- No float/double.
- No libm.
- No DSL dependency.
- Providers are optional and independently replaceable.

## Provider architecture

v0.2 exposes four separate provider surfaces:

- **collision provider**: answers whether the actor is grounded,
- **wall provider**: answers left-wall and right-wall contact,
- **input provider**: answers hold/press queries using host aliases,
- **movement provider**: reads velocity and receives velocity/facing/wallslide-state writes.

Providers may decline an individual operation. A declined query falls back to
the v0.1 callback or the actor snapshot; a declined movement mutation falls
back to the built-in actor mutation. This lets a host migrate one subsystem at
a time and also lets mixed configurations exist, such as external collision +
internal movement.

## PinkRoseLittlePixel2DEngine integration policy

PinkRoseLittlePixel2DEngine compiles and links this vendor, but the stock
`game/scripts/actor_motion.ddsl2` tutorial intentionally does **not** call it.
That script remains the didactic example showing how to author MMX-style
wallslide + walljump from generic DDSL2 sensors, state and actions.

This vendor is the ready-made macro-mechanic alternative for another game,
plugin, host adapter or future script binding.
