#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 60 --visual-mode withsprite --preview build/v643_withsprite.ppm > build/v643_withsprite.log
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 60 --visual-mode withoutsprite --preview build/v643_withoutsprite.ppm > build/v643_withoutsprite.log
grep -q 'mode=withsprite' build/v643_withsprite.log
grep -q 'mode=withoutsprite' build/v643_withoutsprite.log
grep -q 'foot_error_px=0' build/v643_withsprite.log
grep -q 'foot_error_px=0' build/v643_withoutsprite.log
