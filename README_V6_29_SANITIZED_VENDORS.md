# PinkRoseLittlePixel2DEngine v6.29 — Sanitized Vendors

This branch is derived from the last known functional v6.28 baseline and keeps that baseline intact outside this directory.

## Replaced / vendored from `the_base`

- `third_party/ddsl2`
- `third_party/fpi_core`
- `third_party/fpi_stndlib`
- `third_party/rpyl`
- `third_party/input_scanner`
- `third_party/input_hook`
- `third_party/polls`
- added `third_party/input_keys89`

Precompiled `.o`, `.a`, `.exe`, and vendor build artifacts from the sanitation kit were deliberately removed. The engine compiles these vendors from source.

## Host-side sanitation applied

1. **DDSL2 arena alignment fixed**
   - `PRLP2DWorld` now owns an aligned union-backed DDSL arena.
   - This removes the misaligned `ddsl_expr` / `ddsl_action` / `ddsl_if_clause` accesses previously found by UBSan.

2. **FPIL / RPYL lifecycle upgraded**
   - Engine now uses the static/no-heap FPIL and RPYL vendor releases.
   - `prlp2d_world_shutdown()` calls `fpi_destroy()` and `rpyl_destroy()` so static slots are returned cleanly.

3. **Heavy world state moved off the stack**
   - `PRLP2DWorld` in `main()` is now static instead of a ~1.5 MiB automatic local.

4. **Canonical keyboard vocabulary added**
   - `input_keys89` is compiled into the engine.
   - Keyboard storage now covers all 256 HID keyboard usages instead of eight hardcoded slots.
   - `prlp2d_key_from_name()` resolves key names through `input_keys89`.

5. **Win32 hardcoded gameplay keys removed from `WndProc`**
   - The default Win32 live path is now `input_hook` + the no-heap `input_hook_backend_win32_async` poller.
   - `WndProc` only handles window lifetime; it no longer knows about `A`, `D`, `F`, `Q`, `P`, Space, etc.

6. **Multiple physical keys per gameplay alias**
   - Skyhigh mappings such as `LEFT walkleft` + `A walkleft` and `RIGHT walkright` + `D walkright` are retained as multiple bindings.
   - Gameplay aliases have priority over physical key vocabulary. This is important because `input_keys89` legitimately accepts `dash` as a physical-name alias for the `-` key, while PinkRoseLittlePixel2DEngine also has a gameplay action named `dash`.

7. **polls89 canonical bridge compiled**
   - `polls_input_keys89.c` is now part of `sources_common.txt`.

8. **Platform-specific object directories**
   - Linux: `build/obj_linux`
   - Win32: `build/obj_win32`
   - This prevents stale MinGW `.o` files from being reused by the Linux linker (and vice versa).

9. **`WIN32_LEAN_AND_MEAN` guards**
   - Runner and Win32 async input backend no longer redefine it when the build flags already provide it.

## Default input-hook build policy

The vendored `input_hook` package contains several optional backends. The default PinkRoseLittlePixel2DEngine source list only compiles:

- `input_hook.c`
- `input_hook_backend_win32_async.c`

Those compiled files are heap-free. Other optional backends from the upstream vendor tree are intentionally **not** enabled by the default engine build.

## Validation performed

Normal GCC C89 build:

- `-std=c89 -Wall -Wextra`
- zero warnings in the normal build
- 240-frame smoke passed
- 6000-frame stress passed
- gameplay counters preserved from the functional baseline/vendor-substitution trial:
  - 240 frames: `projectiles=9`, `pickups=1`, `gx2d_writes=1394`, `ddsl_emits=914`

ASan + UBSan integration build:

- 240 frames passed
- 6000 frames passed
- no UBSan runtime errors
- no AddressSanitizer errors
- no LeakSanitizer report

Sanitized vendor source scan:

- FPIL core/std-lib: no `malloc/calloc/realloc/free/float/double`
- RPYL: no `malloc/calloc/realloc/free/float/double`
- DDSL2: no `malloc/calloc/realloc/free/float/double`
- input_keys89 / input_scanner89 / polls89: no `malloc/calloc/realloc/free/float/double`
- compiled input_hook core + Win32 async backend: no `malloc/calloc/realloc/free/float/double`

## Important remaining work

This patch **does not yet claim the entire engine is no-heap or fixed-point**. Legacy runner/gameplay code and several unrelated vendors/codecs still contain float/double and/or heap APIs. v6.29 specifically sanitizes the vendor replacements and the host integration points around them while preserving the functional engine behavior.

The next logical sanitation pass is the runner numeric layer (`float` -> fixed point), followed by unrelated legacy vendors/codecs.
