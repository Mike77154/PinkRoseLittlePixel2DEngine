#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --buster-audit | tee build/v643_buster_audit.log
grep -q 'medium=1' build/v643_buster_audit.log
grep -q 'big=1' build/v643_buster_audit.log
