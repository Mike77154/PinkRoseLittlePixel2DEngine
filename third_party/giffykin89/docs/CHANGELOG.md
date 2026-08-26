# Changelog

## v0.2.0

Added:

- Version API: `GK89_VERSION_*`, `gk89_version_string()`.
- Rich probes: `gk89_probe_at`, `gk89_probe_rect`, `gk89_probe_point`, `gk89_probe_circle`, `gk89_probe_line`.
- Generic filters: `gk89_filter`, query by type/family/layer/tags/flags.
- GM-like variable module: x/y/previous/start/hspeed/vspeed/speed/direction/gravity/friction/solid/enabled.
- Static tilemap helper: fixed-size cells, point/rect/line tests, bake tile solids into world objects.
- Optional shortname macro layer: `gk89_script.h`.
- Input helpers: any held/pressed/released, digital axis, vector x/y.
- Output helpers: peek and event-name strings.
- New examples: probe, tilemap, filters.

Kept:

- C89.
- No heap allocation.
- No floating point.
- Fixed-point coordinates.
- GameMaker-style, Construct-style and neutral GK-style APIs.
