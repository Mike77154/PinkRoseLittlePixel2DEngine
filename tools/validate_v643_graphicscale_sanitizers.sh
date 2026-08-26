#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../third_party/GraphicsScale89"
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude src/graphicscale89.c tests/test_graphicscale89.c -o test_graphicscale89_san
ASAN_OPTIONS=detect_leaks=1 ./test_graphicscale89_san
rm -f test_graphicscale89_san
