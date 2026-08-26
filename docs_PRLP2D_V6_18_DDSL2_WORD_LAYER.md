# PinkRoseLittlePixel2DEngine v6.18 - DDSL2 Word Layer

This version splits the DDSL vocabulary into two runner-side modules:

- `src/word_conditions.c` - condition words: input, collision, world/platform, time/frame.
- `src/word_actions.c` - action words: movement, physics, projectile, actor switching, debug toggles.

The runner stays generic. These modules are vocabulary adapters that can later be reused by FPI, LuvScript, TLPTL, or other DSLs.

## Input conditions

```text
if key_press KEYORALIAS then ACTION
if key_hold KEYORALIAS then ACTION
if key_release KEYORALIAS then ACTION
if key_none KEYORALIAS then ACTION
```

`KEYORALIAS` can be a literal key (`LEFT`, `A`, `RIGHT`, `D`, `SPACE`, `SHIFT`, `F`, `Q`, `TAB`, `UP`) or a Skyhigh alias (`walkleft`, `walkright`, `jump`, `dash`, `shoot`, `saber`, `switch_actor`).

## Collision conditions

```text
if place_meeting dx dy then ACTION
if place_free dx dy then ACTION
```

These are GameMaker/GK-style AABB checks against solids.

## World collision / Construct-style conditions

```text
if ISOnFloor then ACTION
if ISonWall then ACTION
if ISonLeftWall then ACTION
if ISonRightWall then ACTION
```

The old neutral aliases still work:

```text
on_ground
off_ground
wall_left
wall_right
is_by_wall
```

## Time/frame conditions

```text
if time_every N then ACTION
if frame_every N then ACTION
if frame_gt N then ACTION
if frame_lt N then ACTION
```

## Release-run fix

The old script used:

```text
if on_ground and not_moving then friction_ground
```

That was logically wrong: friction only ran after velocity was already almost zero. Now the rule is:

```text
if ISOnFloor and no_horizontal_input then friction_ground
```

So releasing left/right applies friction every frame while no horizontal input is held.

## PRLP2D/GX2 transforms

Before v6.18, the bare runner moved entities with raw `x/y`. In v6.18 each entity owns a `gx2_transform2d transform`, initialized on spawn and synced after action/movement. Collision still uses AABB `x/y`, but the transform layer is now present and ready for renderer/camera/tooling integration.
