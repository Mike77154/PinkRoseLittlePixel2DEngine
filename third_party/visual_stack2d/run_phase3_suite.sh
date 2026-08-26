#!/usr/bin/env sh
set -eu

mkdir -p build/tests build/tests/logs

CFLAGS='-std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0'

cc $CFLAGS -Itests -Iimg/img \
  tests/test_img_smoke.c img/img/img.c \
  -o build/tests/test_img_smoke

cc $CFLAGS -Itests -Igrapix/gr-apix \
  tests/test_grapix_smoke.c grapix/gr-apix/gr_apix.c \
  -lm -o build/tests/test_grapix_smoke

cc $CFLAGS -Itests -Igrv/grv \
  tests/test_grv_handles.c grv/grv/graphic_receival.c \
  -o build/tests/test_grv_handles

cc $CFLAGS -Itests -Irendimental/rendimental \
  tests/test_rendimental_frontends.c \
  rendimental/rendimental/rendimental_core.c \
  rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c \
  rendimental/rendimental/rend_backend_gfx_softfb.c \
  rendimental/rendimental/render_pc.c \
  rendimental/rendimental/render_console.c \
  -o build/tests/test_rendimental_frontends

cc $CFLAGS -Itests -Ivs2d -Iimg/img -Igrv/grv -Igrapix/gr-apix -Irendimental/rendimental \
  tests/test_vs2d_regressions.c \
  vs2d/vs2d_fixed_arena.c vs2d/vs2d_visual_stack.c \
  img/img/img.c grv/grv/graphic_receival.c grapix/gr-apix/gr_apix.c \
  rendimental/rendimental/rendimental_core.c \
  rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c \
  rendimental/rendimental/rend_backend_gfx_softfb.c \
  -lm -o build/tests/test_vs2d_regressions

run_test() {
  name="$1"
  bin="$2"
  echo "=== $name ==="
  "$bin" > "build/tests/logs/$name.log" 2>&1
  cat "build/tests/logs/$name.log"
}

run_test test_img_smoke build/tests/test_img_smoke
run_test test_grapix_smoke build/tests/test_grapix_smoke
run_test test_grv_handles build/tests/test_grv_handles
run_test test_rendimental_frontends build/tests/test_rendimental_frontends
run_test test_vs2d_regressions build/tests/test_vs2d_regressions

printf 'phase3 suite OK\n' > build/tests/summary.txt
printf 'suite lista: build/tests\n'
