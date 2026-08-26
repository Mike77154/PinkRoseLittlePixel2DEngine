#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
./build_headless_gcc.sh > build/v642_visual_anchor_test.log 2>&1
grep -q 'visual_attach: draws=1 foot_error_px=0' build/v642_visual_anchor_test.log
grep -q 'projectiles=9 hits=0 pickups=1' build/v642_visual_anchor_test.log
HASH=$(sha256sum game/scripts/actor_motion.ddsl2 | awk '{print $1}')
[ "$HASH" = '038c0f2a75c887b119fcaecfbffd741ff8317ab3bd4c6f43a93264bf24170265' ]
echo 'v6.42 visual foot anchor: PASS'
