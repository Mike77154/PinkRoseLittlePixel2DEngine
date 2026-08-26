#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
SAN='-fsanitize=address,undefined -fno-omit-frame-pointer'
gcc -std=c89 -pedantic-errors -Wall -Wextra -O1 $SAN \
  -Isrc \
  -Ithird_party/genwinconfigc89/include \
  -Ithird_party/howlund_window_maker89/include \
  third_party/howlund_window_maker89/src/howm89.c \
  third_party/genwinconfigc89/src/genwinconfigc89.c \
  src/prlp2d_howlund_window89.c \
  tests/test_g2_howlund_window89.c \
  -o build/test_g2_howlund_window89_san
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 ./build/test_g2_howlund_window89_san
