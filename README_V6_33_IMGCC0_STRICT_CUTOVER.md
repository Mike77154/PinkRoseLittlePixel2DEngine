# PinkRoseLittlePixel2DEngine v6.33 — IMGCC0 STRICT CUTOVER

This release replaces the previous vendored `third_party/imgcc0` tree with
`imgcc0 0.6.0 — ZRAGF TIFF/PSD decoder cutover`.

## Active image contract

- ISO C89 (`-std=c89 -pedantic-errors`) for the image sources.
- Caller-owned output buffer.
- Caller-owned temporary/scratch buffer.
- Caller-owned file buffer for file loading.
- No `malloc`, `calloc`, `realloc`, or `free` in the strict image build.
- No `float` or `double` in the strict image build.
- No explicit 64-bit integer types in the strict image build.
- No `libm` requirement from imgcc0.
- No system `-lz` requirement from imgcc0.

## Cutover

Removed from the active engine source list:

- `third_party/imgcc0/src/zlib_shim.c`
- `third_party/imgcc0/codecs/PNG/png_zlib.c`

Added to the active image route:

- `src/imgcc0_zragf_bridge.c`
- PNG `png_mem89.c` and `png_fixed89.c`
- ZRAGF `zragf_protocol89_mem.c`
- TIFF/PSD zlib-shaped calls resolved through `compat/zlib.h` to ZRAGF.

The supplied imgcc0 repository is preserved as a complete vendor, including
its tests, corpus/support files, historical documentation, packaging and
verification tools. Only the active library source list is linked into the
engine.

## Compatibility

The engine has no live dependency on the removed 0.1 allocator facade. The
existing v6.32 wallslide provider module and its DDSL2 tutorial separation are
unchanged by this release.
