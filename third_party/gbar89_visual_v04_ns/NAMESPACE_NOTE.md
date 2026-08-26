# GBAR89 v0.4 namespaced coexistence layer

This directory is derived from the untouched Fluidum `gbar89` v0.4 source
stored beside it in `../gbar89_visual_v04_original`.

Only public symbol/type/macro prefixes and local include filenames were renamed
so v0.4 can link next to PinkRoseLittlePixel2DEngine's existing GBAR89 Industrial v0.3 without
symbol collisions:

- `GBAR89_` -> `GBAR89V4_`
- `GBar89_` -> `GBar89V4_`
- `gbar89_` -> `gbar89v4_`

No renderer behavior was intentionally changed. PinkRoseLittlePixel2DEngine v6.30 keeps v0.3
as the industrial/text/theme API and exposes v0.4 as the advanced visual
compositor through `src/prlp2d_gbar89_fusion.*`.
