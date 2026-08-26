#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CC="${CC:-gcc}"
mkdir -p build/obj_win32
: > build/link_win32.rsp
INCS=()
while IFS= read -r inc; do
  case "$inc" in ""|\#*) continue ;; esac
  INCS+=("$inc")
done < includes_common.txt
INCS+=("-Ithird_party/presentators" "-Ithird_party/presentators/include" "-Ithird_party/presentators/src")
BASE_CFLAGS=(-std=c89 -Wall -Wextra -O0 -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 "${INCS[@]}")
RUNNER_CFLAGS=(-std=c89 -Wall -Wextra -O2 -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DGWT_USE_LONG_LONG=0 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 "${INCS[@]}")
FONT_CFLAGS=(-std=c89 -pedantic-errors -Wall -Wextra -O0 -Wno-misleading-indentation -DGWT_USE_LONG_LONG=0 -DWIN32_LEAN_AND_MEAN -DKNM_AUDIO_ENABLE_WINMM=1 -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 "${INCS[@]}")
IMGCC0_CFLAGS=(-std=c89 -pedantic-errors -O0 -w -DWIN32_LEAN_AND_MEAN -DRENDIMENTAL_ENABLE_OPENGL=0 -DHF_USE_FIXED=1 -DBMP_STATIC_DEFINE -DPCX_STATIC_DEFINE -DCM89_ENABLE_INTERNAL_INSTANCES=0 "${INCS[@]}")
if [ "${PRLP2D_FORCE_M32:-0}" = "1" ]; then
  BASE_CFLAGS=(-m32 "${BASE_CFLAGS[@]}")
  IMGCC0_CFLAGS=(-m32 "${IMGCC0_CFLAGS[@]}")
fi
compile_one() {
  local src="$1"
  local obj="${src//\//_}"
  obj="${obj//\\/_}"
  obj="${obj//./_}"
  echo "CC $src"
  if [[ "$src" == src/prlp2d_runner.c ]]; then
    "$CC" "${RUNNER_CFLAGS[@]}" -c "$src" -o "build/obj_win32/${obj}.o"
  elif [[ "$src" == third_party/imgcc0/* ]]; then
    "$CC" "${IMGCC0_CFLAGS[@]}" -c "$src" -o "build/obj_win32/${obj}.o"
  elif [[ "$src" == third_party/MonikaFontCore89/* ]]; then
    "$CC" "${FONT_CFLAGS[@]}" -c "$src" -o "build/obj_win32/${obj}.o"
  else
    "$CC" "${BASE_CFLAGS[@]}" -c "$src" -o "build/obj_win32/${obj}.o"
  fi
  printf 'build/obj_win32/%s.o\n' "$obj" >> build/link_win32.rsp
}
compile_one src/prlp2d_runner.c
while IFS= read -r src; do
  case "$src" in ""|\#*) continue ;; esac
  case "$src" in
    third_party/nakama_camera_dsl/*)
      if [ ! -f third_party/nakama_camera_dsl/build/include/nakama_camera_dsl/nkd_build.h ]; then
        echo "SKIP $src (baseline Nakama package is missing nkd_build.h)"
        continue
      fi
      ;;
  esac
  compile_one "$src"
done < sources_common.txt
while IFS= read -r src; do
  case "$src" in ""|\#*) continue ;; esac
  compile_one "$src"
done < sources_win32_extra.txt
echo "LD build/PinkRoseLittlePixel2DEngine.exe"
"$CC" @build/link_win32.rsp -static -static-libgcc -lgdi32 -lopengl32 -ld3d9 -luser32 -lkernel32 -lwinmm -lmsacm32 -lm -o build/PinkRoseLittlePixel2DEngine.exe
echo
echo "OK: build/PinkRoseLittlePixel2DEngine.exe"
echo "Ejecuta ventana: ./build/PinkRoseLittlePixel2DEngine.exe --root game
Benchmark: ./build/PinkRoseLittlePixel2DEngine.exe --root game --bench --frames 6000"
