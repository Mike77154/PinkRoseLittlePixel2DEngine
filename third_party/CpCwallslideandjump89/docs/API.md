# CpCwallslideandjump89 API — providerized v0.2

The high-level entry point remains:

```c
int cpcwsj89_step(const cpcwsj89_context *context,
                  cpcwsj89_actor *actor);
```

It evaluates wallslide first and walljump second. The return value is a bitmask
of `CPCWSJ89_RESULT_SLIDING` and `CPCWSJ89_RESULT_JUMPED`.

Hosts that want separate phases may call:

```c
cpcwsj89_apply_wallslide(...);
cpcwsj89_apply_walljump(...);
```

## Four optional providers

```c
cpcwsj89_collision_provider collision;
cpcwsj89_wall_provider      walls;
cpcwsj89_input_provider     input;
cpcwsj89_movement_provider  movement;
```

They are installed independently:

```c
cpcwsj89_set_collision_provider(&ctx, &collision);
cpcwsj89_set_wall_provider(&ctx, &walls);
cpcwsj89_set_input_provider(&ctx, &input);
cpcwsj89_set_movement_provider(&ctx, &movement);
```

Passing `NULL` removes that provider and restores fallback behavior.

### Collision provider

`query_ground()` returns one of:

```text
CPCWSJ89_PROVIDER_TRUE
CPCWSJ89_PROVIDER_FALSE
CPCWSJ89_PROVIDER_DECLINE
```

`DECLINE` means: ask the v0.1 `probe_floor` callback, or if it is absent, keep
using the `actor.on_ground` snapshot.

### Wall provider

`query_left_wall()` and `query_right_wall()` use the same tri-state contract.
Each side can decline independently, so a host can provide one wall query and
let the other fall back.

### Input provider

`query_hold_alias()` and `query_press_alias()` receive the configured action
name (`walkleft`, `walkright`, `jump` by default). They also return
TRUE/FALSE/DECLINE. Decline falls back to the original v0.1 input callbacks.

### Movement provider

The movement surface is intentionally separate from collision and input:

```c
read_velocity(...);
write_velocity(...);
write_facing(...);
write_wallslide_state(...);
```

Mutation/read callbacks return `CPCWSJ89_PROVIDER_HANDLED` or
`CPCWSJ89_PROVIDER_NOT_HANDLED`. If a provider declines a movement operation,
the module uses the `cpcwsj89_actor` fields directly. When a movement provider
handles a write, the actor snapshot is mirrored so the macro-mechanic remains
internally coherent while the external movement system stays authoritative.

## Mixed provider examples

External physics + engine input + internal movement is valid:

```text
collision provider  = external physics
wall provider       = external collision sensors
input provider      = engine actions
movement provider   = NULL -> internal fallback
```

Or an external movement stack may own only velocity writes while the legacy
callbacks continue to provide collision and input.

## Tutorial isolation

PinkRoseLittlePixel2DEngine does not register this module as a DDSL2 action in the stock demo.
`game/scripts/actor_motion.ddsl2` remains the educational construction of the
mechanic and does not reference `CpCwallslideandjump89`.
