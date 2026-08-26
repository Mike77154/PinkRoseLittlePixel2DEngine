#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/cpcwallslideandjump89_v632
SAN="-fsanitize=address,undefined -fno-omit-frame-pointer"
CFLAGS="-std=c89 -pedantic -Wall -Wextra -O1 -g $SAN"
INC="-Ithird_party/CpCwallslideandjump89/include"
SRC="third_party/CpCwallslideandjump89/src/cpcwallslideandjump89.c"
gcc $CFLAGS $INC $SRC third_party/CpCwallslideandjump89/tests/test_cpcwallslideandjump89_providers.c $SAN -o build/cpcwallslideandjump89_v632/test_providers_san
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./build/cpcwallslideandjump89_v632/test_providers_san
