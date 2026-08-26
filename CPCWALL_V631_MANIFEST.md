# CpCwallslideandjump89 v6.31 Integration Manifest

## Compiled vendor

- `third_party/CpCwallslideandjump89/include/cpcwallslideandjump89.h`
- `third_party/CpCwallslideandjump89/src/cpcwallslideandjump89.c`

## Tests/docs

- `third_party/CpCwallslideandjump89/tests/test_cpcwallslideandjump89.c`
- `third_party/CpCwallslideandjump89/README.md`
- `third_party/CpCwallslideandjump89/docs/API.md`

## Legacy provenance

- `third_party/CpCwallslideandjump89/legacy/special_builtins_native_float_reference.txt`
  is archival reference only and is not compiled.

## Integration boundary

The vendor is compiled into PinkRoseLittlePixel2DEngine but has no call site in the stock demo
and no DDSL2 registration. `game/scripts/actor_motion.ddsl2` remains the
explicit educational implementation of wallslide + walljump.
