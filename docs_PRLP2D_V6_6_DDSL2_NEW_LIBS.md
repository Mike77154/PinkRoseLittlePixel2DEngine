# G2 v6.6 - DDSL2 replacement + new vendored DSL libraries

## What changed

- Replaced `third_party/ddsl2` with the uploaded fixed-point modular `ddsl2.zip` (`dsl_minimum`).
- Kept vendor sources unmodified.
- Added new vendor libraries:
  - `third_party/VNglutoNeu`
  - `third_party/vnrb`
  - `third_party/ATL-N`
  - `third_party/nakama_camera_dsl`
  - `third_party/nem_c89`
  - `third_party/skyhigh_network_cpl_dsl`

## Integration notes

The runner now includes `common/ddsl.h` from the new DDSL2 and uses fixed-point `ddsl_store_set_num()` for frame values.

VNglutoNeu, vnrb, ATL-N, Nakama camera DSL, and NEM are vendored and linked as C89 modules. Skyhigh Network CPL is vendored intact but not linked by default yet because its public symbols are deliberately generic (`lexer_lex`, `runtime_init`, `arena_*`) and should be bridged/renamed or isolated before monolithic linking.

## Build

```sh
bash build_linux_smoke.sh
```

