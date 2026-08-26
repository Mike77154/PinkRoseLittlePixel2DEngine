#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
python3 - <<'PY'
from pathlib import Path
src=[]
for line in Path('sources_common.txt').read_text().splitlines():
    if line.startswith('third_party/GoldieAudio89/') or line.startswith('third_party/MonikaFontCore89/') or line in ('src/prlp2d_audio_stack89.c','src/prlp2d_text_stack89.c'):
        src.append(line)
src += ['third_party/AssetRoute89/src/assetroute89.c','third_party/DroVerb89/src/droverb89.c']
Path('build/v644_san_sources.txt').write_text('\n'.join(src))
PY
INCS=$(tr '\n' ' ' < includes_common.txt)
SRC=$(tr '\n' ' ' < build/v644_san_sources.txt)
gcc -std=c89 -pedantic-errors -Wall -Wextra -Wno-misleading-indentation -DGWT_USE_LONG_LONG=0 \
  -fsanitize=address,undefined -fno-omit-frame-pointer $INCS \
  tests/test_v644_audio_text89.c $SRC -lm -o build/test_v644_audio_text_san
ASAN_OPTIONS=detect_leaks=1 ./build/test_v644_audio_text_san
