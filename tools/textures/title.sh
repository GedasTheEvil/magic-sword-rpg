#!/bin/bash
# The main menu's still at the title (plan main-menu): a headless shot of Pagirys at evening, the party bar cut off
# (a window taller than 16:9, its top 16:9 kept), written to media/textures/ui/title.png at 1280 x 720.
# Usage: tools/textures/title.sh [--at X Z] [--yaw DEG] ... (any bin/game flag replaces the default view)
set -euo pipefail
cd "$(dirname "$0")/../.."
view=(--at 230 316 --yaw 0 --pitch -7 --time 18:45 --weather few)
[ $# -gt 0 ] && view=("$@")
mkdir -p tmp/title
xvfb-run -a -s "-screen 0 1920x1300x24" timeout -k 5 60 bin/game --no-sound --size 1600x1250 "${view[@]}" \
	--shot tmp/title/shot.png --frames 5
python3 - <<'PY'
from PIL import Image
Image.open("tmp/title/shot.png").crop((0, 0, 1600, 900)).resize((1280, 720), Image.LANCZOS).save(
    "media/textures/ui/title.png", optimize=True)
print("Wrote media/textures/ui/title.png")
PY
