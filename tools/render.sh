#!/usr/bin/env bash
# Blender for renders, bakes and exports: one at a time over all worktrees, few threads, niced, so builds and checks
# keep their cores (plan gate-renders).
#   tools/render.sh BLENDER-ARGS...    as blender's own: tools/render.sh -b --python MODEL.py -- --export
# RENDER_THREADS (default 4; a -t among the arguments wins), BLENDER (default: the pinned Blender 5, docs/modeling.md),
# GATE_DIR (tools/load_gate.sh: the lock's folder). Exits with Blender's code.
set -u
blender=${BLENDER:-$HOME/Apps/blender-5.2.2-linux-x64/blender}
dir=${GATE_DIR:-/tmp/magic-sword-gate-$(id -u)}
mkdir -p "$dir"
# Blender inherits the lock's fd: a killed caller does not free the lock while its render still runs.
exec 9>>"$dir/render.lock"
if ! flock -w "${GATE_NOTE_S:-30}" 9; then
	echo "render.sh: waiting for another render to end ($(fuser "$dir/render.lock" 2>/dev/null | xargs -r -n 1 ps -o pid=,etime=,comm= -p | grep -v 'render.sh\|flock' | head -n 1 | xargs))" >&2
	flock 9
fi
exec nice -n 10 "$blender" -t "${RENDER_THREADS:-4}" "$@"
