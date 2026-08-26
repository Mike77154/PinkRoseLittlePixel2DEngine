#!/usr/bin/env sh
set -eu

mkdir -p build/tests/logs

sh run_public_native_wave3_suite.sh > build/tests/logs/run_public_native_wave3_suite_wave4.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic \
  -Itests -Igrapix/gr-apix \
  tests/test_wave4_console_targets.c \
  grapix/gr-apix/gr_apix.c \
  grapix/gr-apix/backends/PC/portable/gr_backend_portable.c \
  grapix/gr-apix/backends/common/gr_hosted_profile_backend.c \
  grapix/gr-apix/backends/consoles/public_native/gba/gr_backend_gba.c \
  grapix/gr-apix/backends/consoles/public_native/nds/gr_backend_nds.c \
  grapix/gr-apix/backends/consoles/public_native/gb/gr_backend_gb.c \
  grapix/gr-apix/backends/consoles/public_native/nes/gr_backend_nes.c \
  -lm -o build/tests/test_wave4_console_targets

./build/tests/test_wave4_console_targets > build/tests/logs/test_wave4_console_targets.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0 \
  -Itests -Irendimental/rendimental \
  tests/test_wave4_console_presenters.c \
  rendimental/rendimental/rendimental_core.c \
  rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c \
  rendimental/rendimental/rend_backend_gfx_softfb.c \
  rendimental/rendimental/backends/common/rend_profiled_window.c \
  rendimental/rendimental/backends/Console/public_native/gba/rend_backend_gba.c \
  rendimental/rendimental/backends/Console/public_native/nds/rend_backend_nds.c \
  rendimental/rendimental/backends/Console/public_native/gb/rend_backend_gb.c \
  rendimental/rendimental/backends/Console/public_native/nes/rend_backend_nes.c \
  -o build/tests/test_wave4_console_presenters

./build/tests/test_wave4_console_presenters > build/tests/logs/test_wave4_console_presenters.log 2>&1

printf 'public-native wave4 suite ok\n'
