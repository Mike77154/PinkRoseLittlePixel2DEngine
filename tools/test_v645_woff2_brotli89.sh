#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
WOFF2=${V645_WOFF2_FIXTURE:-}
OTF=${V645_OTF_FIXTURE:-/usr/share/fonts/opentype/tlwg/TlwgMono.otf}
if [ -z "$WOFF2" ] || [ ! -f "$WOFF2" ]; then
  echo "SKIP: set V645_WOFF2_FIXTURE to a local .woff2 file"
  exit 0
fi
if [ ! -f "$OTF" ]; then
  echo "SKIP: set V645_OTF_FIXTURE to a local OTF/CFF font"
  exit 0
fi
if ! pkg-config --exists libbrotlidec 2>/dev/null; then
  echo "SKIP: libbrotlidec development package not available"
  exit 0
fi
FONT_SRCS="src/prlp2d_text_otf89.c src/prlp2d_text_stack89.c third_party/DroVerb89/src/droverb89.c $(grep 'third_party/MonikaFontCore89' sources_common.txt | tr '\n' ' ')"
INCS=$(cat includes_common.txt)
LIBS=$(pkg-config --libs libbrotlidec)
mkdir -p build
${CC:-cc} -std=c89 -pedantic-errors -Wall -Wextra -Wno-misleading-indentation \
  -DGWT_USE_LONG_LONG=0 -DMFC_USE_GOOGLE_BROTLI -DW2F_USE_GOOGLE_BROTLI -O0 \
  $INCS $FONT_SRCS tests/test_v645_font_runtime.c $LIBS -o build/test_v645_woff2
./build/test_v645_woff2 "$WOFF2" "$OTF" build/v645_woff2.ppm
