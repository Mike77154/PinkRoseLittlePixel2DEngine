#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
SCRIPT=game/scripts/actor_motion.ddsl2
BACKUP=build/actor_motion.v644.backup
mkdir -p build
cp "$SCRIPT" "$BACKUP"
restore(){ cp "$BACKUP" "$SCRIPT"; }
trap restore EXIT
python3 - <<'PY'
from pathlib import Path
p=Path('game/scripts/actor_motion.ddsl2')
s=p.read_text()
needle='end\n\n# Movement aliases'
insert='end\n\n# temporary v6.44 audit\nif frame_lt 1 then ui_sound ui_beep\nif frame_lt 1 then show text HELLO_AUDIO_TEXT\n\n# Movement aliases'
if needle not in s: raise SystemExit('audit insertion point missing')
p.write_text(s.replace(needle,insert,1))
PY
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 2 --preview build/v644_ddsl_av.ppm | tee build/v644_ddsl_av.log
grep -Eq 'audio_stack:.*plays=1/1' build/v644_ddsl_av.log
grep -Eq 'text_stack:.*shows=1' build/v644_ddsl_av.log
restore
trap - EXIT
echo 'V644 DDSL AUDIO+TEXT PASS'
