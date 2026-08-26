# Changelog

## v0.2.0

Added:

- Version macros/functions.
- Query/filter API for type, family, layer, tags and flags.
- GM-like variable accessors: `x`, `y`, `xprevious`, `yprevious`, `xstart`, `ystart`, `hspeed`, `vspeed`, `speed`, `direction`, `gravity`, `friction`, `solid`.
- Probe API: `gk89_probe_at`, `gk89_probe_offset`, `gk89_probe_motion`, `gk89_probe_line`, `gk89_probe_rect`, `gk89_probe_circle`.
- Static tilemap helper with point/rect/line checks and `gk89_tilemap_bake_to_world`.
- Input action binding, deadzones and digital vectors.
- Output helpers: `gk89_out_peek`, `gk89_out_seen`, `gk89_out_seen_with_other`.
- Additional examples: probe, tilemap, filters.
- Compatibility aliases for Construct camelCase style: `gk_c3_isOnFloor`, `gk_c3_isByWall`, `gk_c3_vectorX`, etc.

Kept:

- C89.
- No heap allocation.
- No floating point.
- Fixed-point coordinates.
