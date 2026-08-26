#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror src/prlp2d_present_switch89.c tests/test_g2_present_switch89.c -o build/test_g2_present_switch89
./build/test_g2_present_switch89
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror src/prlp2d_camera_follow89.c tests/test_g2_camera_follow89.c -o build/test_g2_camera_follow89
./build/test_g2_camera_follow89
