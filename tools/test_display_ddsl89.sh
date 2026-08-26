#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
SCRIPT="game/scripts/actor_motion.ddsl2"
EXPECTED_SHA="038c0f2a75c887b119fcaecfbffd741ff8317ab3bd4c6f43a93264bf24170265"
TMP=$(mktemp)
cp "$SCRIPT" "$TMP"
restore() { cp "$TMP" "$SCRIPT"; rm -f "$TMP"; }
trap restore EXIT

if [ ! -x build/PinkRoseLittlePixel2DEngine_headless ]; then ./build_headless_gcc.sh >/dev/null; fi

printf '\nif frame_lt 1 then screen_scale integer\n' >> "$SCRIPT"
OUT=$(./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 1 --preview build/test_display_ddsl_scale.ppm)
echo "$OUT" | grep -q 'present=160,90,640x360.*scale=integer'
cp "$TMP" "$SCRIPT"

printf '\nif frame_lt 1 then video_resolution 320 180\n' >> "$SCRIPT"
OUT=$(./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 1 --preview build/test_display_ddsl_resolution.ppm)
echo "$OUT" | grep -q 'video=320x180.*camera=320x180.*scene=640x360'
{ read -r magic; read -r dims; } < build/test_display_ddsl_resolution.ppm
[ "$magic" = "P6" ]
[ "$dims" = "320 180" ]
cp "$TMP" "$SCRIPT"

ACTUAL_SHA=$(sha256sum "$SCRIPT" | awk '{print $1}')
[ "$ACTUAL_SHA" = "$EXPECTED_SHA" ]
echo "Display DDSL89: PASS strings+pairs sha=$ACTUAL_SHA"
