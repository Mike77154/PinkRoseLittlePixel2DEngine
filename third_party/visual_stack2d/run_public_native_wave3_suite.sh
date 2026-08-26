#!/usr/bin/env sh
set -eu

mkdir -p build/tests/logs

sh run_public_native_wave1_suite.sh > build/tests/logs/run_public_native_wave1_suite_wave3.log 2>&1
sh run_public_native_wave2_suite.sh > build/tests/logs/run_public_native_wave2_suite_wave3.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic \
  -Itests -Igrapix/gr-apix \
  tests/test_wave3_console_targets.c \
  grapix/gr-apix/gr_apix.c \
  grapix/gr-apix/backends/PC/portable/gr_backend_portable.c \
  grapix/gr-apix/backends/common/gr_hosted_profile_backend.c \
  grapix/gr-apix/backends/consoles/public_native/snes/gr_backend_snes.c \
  grapix/gr-apix/backends/consoles/public_native/megadrive/gr_backend_megadrive.c \
  grapix/gr-apix/backends/consoles/public_native/saturn/gr_backend_saturn.c \
  grapix/gr-apix/backends/consoles/public_native/n64/gr_backend_n64.c \
  grapix/gr-apix/backends/consoles/public_native/dreamcast/gr_backend_dreamcast.c \
  grapix/gr-apix/backends/consoles/public_native/psp/gr_backend_psp.c \
  -lm -o build/tests/test_wave3_console_targets

./build/tests/test_wave3_console_targets > build/tests/logs/test_wave3_console_targets.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0 \
  -Itests -Irendimental/rendimental \
  tests/test_wave3_console_presenters.c \
  rendimental/rendimental/rendimental_core.c \
  rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c \
  rendimental/rendimental/rend_backend_gfx_softfb.c \
  rendimental/rendimental/backends/common/rend_profiled_window.c \
  rendimental/rendimental/backends/Console/public_native/snes/rend_backend_snes.c \
  rendimental/rendimental/backends/Console/public_native/megadrive/rend_backend_megadrive.c \
  rendimental/rendimental/backends/Console/public_native/saturn/rend_backend_saturn.c \
  rendimental/rendimental/backends/Console/public_native/n64/rend_backend_n64.c \
  rendimental/rendimental/backends/Console/public_native/dreamcast/rend_backend_dreamcast.c \
  rendimental/rendimental/backends/Console/public_native/psp/rend_backend_psp.c \
  -o build/tests/test_wave3_console_presenters

./build/tests/test_wave3_console_presenters > build/tests/logs/test_wave3_console_presenters.log 2>&1

printf 'public-native wave3 suite ok\n'
