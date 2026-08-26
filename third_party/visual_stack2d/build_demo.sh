#!/usr/bin/env sh
set -eu

mkdir -p build

: "${RENDIMENTAL_ENABLE_OPENGL:=0}"
GL_SRC=""
if [ "$RENDIMENTAL_ENABLE_OPENGL" -ne 0 ]; then
  GL_SRC="rendimental/rendimental/rend_backend_gfx_gl.c"
fi

cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL="$RENDIMENTAL_ENABLE_OPENGL" \
  -Ivs2d -Iimg/img -Igrv/grv -Igrapix/gr-apix -Irendimental/rendimental \
  examples/demo_vs2d.c vs2d/vs2d_fixed_arena.c vs2d/vs2d_visual_stack.c \
  img/img/img.c grv/grv/graphic_receival.c grapix/gr-apix/gr_apix.c \
  rendimental/rendimental/rendimental_core.c rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c rendimental/rendimental/rend_backend_gfx_softfb.c \
  $GL_SRC -lm -o build/demo_vs2d

./build/demo_vs2d
printf 'demo listo: build/demo_vs2d.ppm\n'
