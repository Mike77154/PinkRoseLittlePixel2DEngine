#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
TTF=${V645_TTF_FIXTURE:-/usr/share/fonts/opentype/fonts-hosny-amiri/Amiri-Regular.ttf}
if [[ ! -f "$TTF" ]]; then
  echo "SKIP: set V645_TTF_FIXTURE to a local TTF/OpenType font"
  exit 0
fi
CFG=game/config/GeneralConfig.cfg
SCRIPT=game/scripts/actor_motion.ddsl2
mkdir -p build
cp "$CFG" build/GeneralConfig.v645.backup
cp "$SCRIPT" build/actor_motion.v645.backup
restore(){ cp build/GeneralConfig.v645.backup "$CFG"; cp build/actor_motion.v645.backup "$SCRIPT"; }
trap restore EXIT
python3 - "$TTF" <<'PY'
from pathlib import Path
import sys
font=sys.argv[1]
p=Path('game/config/GeneralConfig.cfg')
s=p.read_text()
s=s.replace('DefaultFont = default','DefaultFont = audit',1)
s=s.replace('DefaultStyle = default','DefaultStyle = audit',1)
needle='; Font.ui = fonts/interface.ttf\n'
insert=f'Font.audit = {font}\n'+needle
if needle not in s: raise SystemExit('font insertion point missing')
s=s.replace(needle,insert,1)
needle2='Style.default.Font = default\n'
style='Style.audit.Font = audit\nStyle.audit.Size = 18\nStyle.audit.Color = #FFFFFFFF\nStyle.audit.Outline = 1\nStyle.audit.OutlineColor = #FF203060\n\n'+needle2
if needle2 not in s: raise SystemExit('style insertion point missing')
s=s.replace(needle2,style,1)
p.write_text(s)

p=Path('game/scripts/actor_motion.ddsl2')
s=p.read_text()
needle='end\n\n# Movement aliases'
insert='end\n\n# temporary v6.45 font audit\nif frame_lt 1 then show text@audit:proof HELLO_FONT_RUNTIME\n\n# Movement aliases'
if needle not in s: raise SystemExit('audit insertion point missing')
p.write_text(s.replace(needle,insert,1))
PY
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 2 --preview build/v645_ddsl_font.ppm | tee build/v645_ddsl_font.log
grep -Eq 'text_stack:.*font_loaded=1.*shows=1' build/v645_ddsl_font.log
grep -Eq 'text_stack:.*font=[1-9][0-9]*.*fallback=0' build/v645_ddsl_font.log
restore
trap - EXIT
sha256sum -c <<'SUMS'
80bccea9880ac17e3324d8ae63955a79da1481d5cc321b2a197c588d1c55fe2b  game/config/GeneralConfig.cfg
038c0f2a75c887b119fcaecfbffd741ff8317ab3bd4c6f43a93264bf24170265  game/scripts/actor_motion.ddsl2
SUMS
echo 'V645 DDSL FONT PASS'
