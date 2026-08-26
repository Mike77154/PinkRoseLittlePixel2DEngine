#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
TTF=${V645_TTF_FIXTURE:-/usr/share/fonts/opentype/fonts-hosny-amiri/Amiri-Regular.ttf}
OTF=${V645_OTF_FIXTURE:-/usr/share/fonts/opentype/tlwg/TlwgMono.otf}
if [ ! -f "$TTF" ] || [ ! -f "$OTF" ]; then
  echo "SKIP: set V645_TTF_FIXTURE and V645_OTF_FIXTURE to local project/system fonts"
  exit 0
fi
FONT_SRCS="src/prlp2d_text_otf89.c src/prlp2d_text_stack89.c third_party/DroVerb89/src/droverb89.c $(grep 'third_party/MonikaFontCore89' sources_common.txt | tr '\n' ' ')"
INCS=$(cat includes_common.txt)
mkdir -p build
${CC:-cc} -std=c89 -pedantic-errors -Wall -Wextra -Wno-misleading-indentation \
  -DGWT_USE_LONG_LONG=0 -fsanitize=address,undefined -fno-omit-frame-pointer -O1 \
  $INCS $FONT_SRCS tests/test_v645_font_runtime.c -o build/test_v645_font_san
ASAN_OPTIONS=detect_leaks=1 ./build/test_v645_font_san "$TTF" "$OTF" build/v645_font_san.ppm
