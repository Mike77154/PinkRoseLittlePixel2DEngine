#!/bin/sh
set -eu
CC=${CC:-cc}
CFLAGS="-std=c89 -pedantic-errors -Wall -Wextra -Werror"
$CC $CFLAGS \
  -Isrc \
  -Ithird_party/genwinconfigc89/include \
  -Ithird_party/gwinvrbs89/include \
  -Ithird_party/generalvideoconfigc89/include \
  -Ithird_party/genvidverbs89/include \
  -Ithird_party/gameplayscreensizec89/include \
  -Ithird_party/gmplyss89/include \
  src/prlp2d_display_stack89.c \
  third_party/genwinconfigc89/src/genwinconfigc89.c \
  third_party/gwinvrbs89/src/gwinvrbs89.c \
  third_party/generalvideoconfigc89/src/generalvideoconfigc89.c \
  third_party/genvidverbs89/src/genvidverbs89.c \
  third_party/gameplayscreensizec89/src/gameplayscreensizec89.c \
  third_party/gmplyss89/src/gmplyss89.c \
  tests/test_g2_display_stack89.c \
  -o build/test_g2_display_stack89
./build/test_g2_display_stack89
