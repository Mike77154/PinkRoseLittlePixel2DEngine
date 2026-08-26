#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
FRAMES="${1:-240}"
mkdir -p build/obj_san_v638
SAN="-fsanitize=address,undefined -fno-omit-frame-pointer"
BASE_CFLAGS="-std=c89 -Wall -Wextra -O1 -g $SAN -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
IMGCC0_CFLAGS="-std=c89 -pedantic-errors -O1 -g -w $SAN -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
INCS=$(tr '\n' ' ' < includes_common.txt)
OBJS_LIST="build/obj_san_v638/objects_san_v638.txt"
NAKAMA_HEADER="third_party/nakama_camera_dsl/build/include/nakama_camera_dsl/nkd_build.h"
: > "$OBJS_LIST"
compile_one() {
  local s="$1" obj_name o cf
  if [[ "$s" == third_party/nakama_camera_dsl/* && ! -f "$NAKAMA_HEADER" ]]; then
    echo "SKIP $s (baseline Nakama package is missing nkd_build.h)"
    return 0
  fi
  obj_name="${s//\//_}"; obj_name="${obj_name//./_}"; o="build/obj_san_v638/${obj_name}.o"
  cf="$BASE_CFLAGS"; case "$s" in third_party/imgcc0/*) cf="$IMGCC0_CFLAGS" ;; esac
  if [ ! -f "$o" ] || [ "$s" -nt "$o" ]; then gcc $cf $INCS -c "$s" -o "$o"; fi
  printf '%s\n' "$o" >> "$OBJS_LIST"
}
compile_one src/prlp2d_runner.c
while IFS= read -r s; do [ -z "$s" ] && continue; case "$s" in \#*) continue;; esac; compile_one "$s"; done < sources_common.txt
gcc $SAN @"$OBJS_LIST" -lm -o build/PinkRoseLittlePixel2DEngine_headless_san_v638
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
./build/PinkRoseLittlePixel2DEngine_headless_san_v638 --headless --root game --frames "$FRAMES" --preview build/PinkRoseLittlePixel2DEngine_preview_san_v638.ppm
