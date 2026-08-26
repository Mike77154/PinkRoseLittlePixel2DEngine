#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror -O0 \
  -Isrc \
  -Ithird_party/genwinconfigc89/include \
  -Ithird_party/howlund_window_maker89/include \
  third_party/howlund_window_maker89/src/howm89.c \
  third_party/genwinconfigc89/src/genwinconfigc89.c \
  src/prlp2d_howlund_window89.c \
  tests/test_g2_howlund_window89.c \
  -o build/test_g2_howlund_window89
./build/test_g2_howlund_window89
(
  cd third_party/howlund_window_maker89
  make protocol-audit
  make x11-check CC="${CC:-gcc}" CFLAGS='-std=c89 -pedantic-errors -Wall -Wextra -Werror -O0'
)
