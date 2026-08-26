#!/bin/sh
set -eu
ROOT=${1:-game}
SCRIPT="$ROOT/scripts/actor_motion.ddsl2"
BIN=build/PinkRoseLittlePixel2DEngine_headless
BACKUP=build/actor_motion.ddsl2.v640.bak
mkdir -p build
cp "$SCRIPT" "$BACKUP"
cleanup(){ cp "$BACKUP" "$SCRIPT"; rm -f "$BACKUP"; }
trap cleanup EXIT INT TERM
BASE=$(sha256sum "$SCRIPT" | awk '{print $1}')
printf '\n# v640 temporary draw macro audit\nif frame_lt 1 then draw circle\n' >> "$SCRIPT"
$BIN --headless --root "$ROOT" --frames 2 --preview build/v640_draw_macro.ppm > build/v640_draw_macro.txt
grep 'primitive_stack: ready=1' build/v640_draw_macro.txt >/dev/null
grep 'draws=1' build/v640_draw_macro.txt >/dev/null
cp "$BACKUP" "$SCRIPT"
printf '\n# v640 temporary show macro audit\nif frame_lt 1 then show spr_x_walk\n' >> "$SCRIPT"
$BIN --headless --root "$ROOT" --frames 2 --preview build/v640_show_macro.ppm > build/v640_show_macro.txt
grep 'players=10' build/v640_show_macro.txt >/dev/null
cp "$BACKUP" "$SCRIPT"
REST=$(sha256sum "$SCRIPT" | awk '{print $1}')
[ "$BASE" = "$REST" ]
printf '%s\n' "DroVerb DDSL audit PASS script_sha=$REST"
