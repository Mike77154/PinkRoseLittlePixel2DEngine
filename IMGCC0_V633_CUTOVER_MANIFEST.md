# PinkRoseLittlePixel2DEngine v6.33 imgcc0 Cutover Manifest

Vendor: `third_party/imgcc0`
Upstream package: `imgcc0 0.6.0 — ZRAGF TIFF/PSD decoder cutover`
Active sources: 125 (`sources_imgcc0.txt`)

## Policy

`imgcc0` is compiled by the engine with ISO C89 + pedantic-errors. Its strict
protocol owns no image memory; storage is supplied by the caller.

## Codec facade

JPEG, TGA, GIF, QOI, WebP/animated WebP, TIFF, PNG/APNG, DDS, BMP, PCX and
PSD/PSD89 remain behind the unified RGBA8 `imgcc0` facade.

## ZRAGF

PNG/APNG use the explicit imgcc0 ZRAGF bridge. TIFF and PSD zlib-shaped decode
calls use the vendored compatibility header and Protocol89 ZRAGF. The image
subsystem does not link system zlib.

## Preservation

No previous PinkRoseLittlePixel2DEngine gameplay, DDSL2 tutorial, Fluidum service, or
CpCwallslideandjump89 provider integration is intentionally changed.
