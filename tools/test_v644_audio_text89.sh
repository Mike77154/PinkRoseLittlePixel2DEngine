#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
./build_headless_gcc.sh
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --audio-audit | tee build/v644_audio_audit.log
grep -q 'audio_audit: PASS' build/v644_audio_audit.log
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --text-audit | tee build/v644_text_audit.log
grep -q 'text_audit: PASS' build/v644_text_audit.log
printf 'V644 AUDIO+TEXT AUDITS PASS\n'
