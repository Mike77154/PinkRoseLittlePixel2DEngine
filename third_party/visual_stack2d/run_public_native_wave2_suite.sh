#!/usr/bin/env sh
set -eu

mkdir -p build/tests/logs

sh run_final_backend_suite.sh > build/tests/logs/run_final_backend_suite_wave2.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic \
  -Itests -Igrapix/gr-apix \
  tests/test_wave2_console_targets.c \
  grapix/gr-apix/gr_apix.c \
  grapix/gr-apix/backends/PC/portable/gr_backend_portable.c \
  grapix/gr-apix/backends/common/gr_hosted_profile_backend.c \
  grapix/gr-apix/backends/consoles/public_native/ps1/gr_backend_psx.c \
  grapix/gr-apix/backends/consoles/public_native/ps2/gr_backend_ps2.c \
  grapix/gr-apix/backends/consoles/public_native/gamecube/gr_backend_gamecube.c \
  grapix/gr-apix/backends/consoles/public_native/wii/gr_backend_wii.c \
  -lm -o build/tests/test_wave2_console_targets

./build/tests/test_wave2_console_targets > build/tests/logs/test_wave2_console_targets.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic -DRENDIMENTAL_ENABLE_OPENGL=0 \
  -Itests -Irendimental/rendimental \
  tests/test_wave2_console_presenters.c \
  rendimental/rendimental/rendimental_core.c \
  rendimental/rendimental/rendimental_registry.c \
  rendimental/rendimental/rend_backend_window_dummy.c \
  rendimental/rendimental/rend_backend_gfx_softfb.c \
  rendimental/rendimental/backends/common/rend_profiled_window.c \
  rendimental/rendimental/backends/Console/public_native/ps1/rend_backend_ps1.c \
  rendimental/rendimental/backends/Console/public_native/ps2/rend_backend_ps2.c \
  rendimental/rendimental/backends/Console/public_native/gamecube/rend_backend_gamecube.c \
  rendimental/rendimental/backends/Console/public_native/wii/rend_backend_wii.c \
  -o build/tests/test_wave2_console_presenters

./build/tests/test_wave2_console_presenters > build/tests/logs/test_wave2_console_presenters.log 2>&1

printf 'public-native wave2 suite ok\n'
