# PinkRoseLittlePixel2DEngine v6.21 - DDSL2 Wallslide Sensor Rules

Goal: implement wallslide without a hardcoded `mmx_wallslide()` or genre guard.

## Contract

Wallslide is now authored as DDSL2 rules using shared word conditions:

```text
if ISonLeftWall and ISOffFloor and key_hold walkleft and vy > 1.60 then set_vy 1.60
if ISonRightWall and ISOffFloor and key_hold walkright and vy > 1.60 then set_vy 1.60
```

This means the engine only provides vocabulary:

- `ISOnFloor`
- `ISOffFloor`
- `ISonWall`
- `ISonLeftWall`
- `ISonRightWall`
- `key_hold KEYORALIAS`
- `set_vy N`

The behavior is script-authored. Removing those two rules removes wallslide.

## Sensor fixes

`DDSL2` store preparation now queries `word_conditions` for floor/wall sensor words instead of trusting stale cached flags.
The cached entity flags still exist for movement resolution, but the script-facing condition words go through the shared condition layer.

## Notes

`key_hold` is used for wallslide rather than `key_press`, because a slide must remain active while holding into the wall. A `key_press` rule would only clamp on the first frame.

## v6.21b sensor cache

The first `word_conditions` sensor call per entity/frame refreshes floor/wall flags through GKIN/GK89 and stores them on the entity for that frame. Later rules reuse the cached flags. This keeps `ISOnFloor`/`ISonWall` script-facing words official while avoiding a GKIN rebuild per condition.

Benchmark after cache:

```text
frames=240 seconds=0.140000 fps=1714.29 ms_frame=0.5833 rss_kb=14852
gkin_queries=720 gkin_fallback=0 ddsl_rules=18 ddsl_src=1029
```
