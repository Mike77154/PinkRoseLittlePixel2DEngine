#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
mkdir -p build/obj_linux
BASE_CFLAGS="-std=c89 -Wall -Wextra -O0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
RUNNER_CFLAGS="-std=c89 -Wall -Wextra -O2 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
IMGCC0_CFLAGS="-std=c89 -pedantic-errors -O0 -w -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
FONT_CFLAGS="-std=c89 -pedantic-errors -Wall -Wextra -O0 -Wno-misleading-indentation -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0"
INCS=$(tr '\n' ' ' < includes_common.txt)
OBJS_LIST="build/obj_linux/objects_linux.txt"
: > "$OBJS_LIST"
compile_one() {
  local s="$1"
  local obj_name="${s//\//_}"
  obj_name="${obj_name//./_}"
  local o="build/obj_linux/${obj_name}.o"
  local cf="$BASE_CFLAGS"
  case "$s" in
    src/prlp2d_runner.c) cf="$RUNNER_CFLAGS" ;;
    third_party/imgcc0/*) cf="$IMGCC0_CFLAGS" ;;
    third_party/MonikaFontCore89/*|src/prlp2d_text_stack89.c|src/prlp2d_text_otf89.c) cf="$FONT_CFLAGS" ;;
  esac
  if [ ! -f "$o" ] || [ "$s" -nt "$o" ]; then
    echo "CC $s"
    gcc $cf $INCS -c "$s" -o "$o"
  fi
  printf '%s\n' "$o" >> "$OBJS_LIST"
}
compile_one src/prlp2d_runner.c
while IFS= read -r s; do
  [ -z "$s" ] && continue
  case "$s" in \#*) continue ;; esac
  case "$s" in
    third_party/nakama_camera_dsl/*)
      if [ ! -f third_party/nakama_camera_dsl/build/include/nakama_camera_dsl/nkd_build.h ]; then
        echo "SKIP $s (baseline Nakama package is missing nkd_build.h)"
        continue
      fi
      ;;
  esac
  compile_one "$s"
done < sources_common.txt

echo "LD build/PinkRoseLittlePixel2DEngine_headless"
gcc @"$OBJS_LIST" -lm -o build/PinkRoseLittlePixel2DEngine_headless
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 240 --preview build/PinkRoseLittlePixel2DEngine_preview.ppm | tee build/smoke_linux.log
