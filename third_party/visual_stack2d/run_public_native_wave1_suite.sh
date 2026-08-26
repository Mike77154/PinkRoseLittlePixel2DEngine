#!/usr/bin/env sh
set -eu

mkdir -p build/tests/logs

sh run_final_backend_suite.sh > build/tests/logs/run_final_backend_suite_wave1.log 2>&1

cc -std=c89 -Wall -Wextra -pedantic \
  -Itests -Igrapix/gr-apix \
  tests/test_wave1_console_targets.c \
  grapix/gr-apix/gr_apix.c \
  grapix/gr-apix/backends/PC/portable/gr_backend_portable.c \
  grapix/gr-apix/backends/common/gr_hosted_profile_backend.c \
  grapix/gr-apix/backends/consoles/public_native/n64/gr_backend_n64.c \
  grapix/gr-apix/backends/consoles/public_native/dreamcast/gr_backend_dreamcast.c \
  grapix/gr-apix/backends/consoles/public_native/psp/gr_backend_psp.c \
  -lm -o build/tests/test_wave1_console_targets

./build/tests/test_wave1_console_targets > build/tests/logs/test_wave1_console_targets.log 2>&1

printf 'public-native wave1 suite ok\n'
