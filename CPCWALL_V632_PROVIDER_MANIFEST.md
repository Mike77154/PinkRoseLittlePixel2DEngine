# CpCwallslideandjump89 v6.32 Provider Manifest

## Added provider surfaces

- `cpcwsj89_collision_provider`
- `cpcwsj89_wall_provider`
- `cpcwsj89_input_provider`
- `cpcwsj89_movement_provider`

## Provider semantics

Query providers return TRUE / FALSE / DECLINE. Movement providers return
HANDLED / NOT_HANDLED. Every provider and every operation is optional.

## Backward compatibility

The v6.31 callbacks remain present:

- `probe_floor`
- `probe_left_wall`
- `probe_right_wall`
- `key_hold_alias`
- `key_press_alias`

They are used as fallback when a v0.2 provider is absent or declines.

## Demo policy

`game/scripts/actor_motion.ddsl2` SHA-256 remains:
`038c0f2a75c887b119fcaecfbffd741ff8317ab3bd4c6f43a93264bf24170265`

No stock game/demo source calls `cpcwsj89_step`, `cpcwsj89_apply_wallslide`, or
`cpcwsj89_apply_walljump`.
