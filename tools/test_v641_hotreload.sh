#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
CFG="$ROOT_DIR/game/config/GeneralConfig.cfg"
BIN="$ROOT_DIR/build/PinkRoseLittlePixel2DEngine_headless"
TMP_CFG="$(mktemp)"
LOG="$(mktemp)"
cp "$CFG" "$TMP_CFG"
restore() { cp "$TMP_CFG" "$CFG"; rm -f "$TMP_CFG" "$LOG"; }
trap restore EXIT INT TERM
if [ ! -x "$BIN" ]; then
  (cd "$ROOT_DIR" && ./build_headless_gcc.sh >/dev/null)
fi
# Begin from GDI, then change only the presentation provider while the runner lives.
sed -i 's/^PresentationProvider[[:space:]]*=.*/PresentationProvider = gdi/' "$CFG"
"$BIN" --headless --root "$ROOT_DIR/game" --frames 400 >"$LOG" 2>&1 &
pid=$!
sleep 0.7
sed -i 's/^PresentationProvider[[:space:]]*=.*/PresentationProvider = opengl/' "$CFG"
wait "$pid"
grep -q 'presentation: active=memory desired=opengl hotreload=1' "$LOG"
echo 'v641 hotreload PASS: desired provider changed gdi -> opengl without restart'
grep 'presentation:' "$LOG"
