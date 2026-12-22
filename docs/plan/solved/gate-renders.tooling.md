# Load gate: Blender renders no longer starve builds and checks

Status: solved 2026-12-22. Was: draft 2026-12-22, size S, needs nothing first.

## Problem

From the friction analysis of 2026-12-12 to 2026-12-22 (the user, 2026-12-22): builds and checks that
wait for minutes while portraits render. 2026-12-22, two Blender processes of 5 threads beside three to five lanes: one
build took 1110 s (262 s at most on the days before), three commands of the coordinator ran over their 600 s
limit. 2026-12-21, also a render day: one tidy run took 775 s (else 321 s at most).

Two causes in `tools/load_gate.sh`:

* Renders do not go through the gate (`tools/portraits.py`, `tools/paper_doll.py`, hand-run Blender): nothing limits
  how many run or their threads.
* The gate asks for `RESERVE_CORES` idle cores and counts `nice` time as busy (`read_cpu`). The renders run at nice 10:
  the scheduler would hand their cores to a compile at once, yet the gate holds the compile back.

## Plan

* A job that is not niced counts the cores taken by niced processes as free (the `nice` column of `/proc/stat`). Niced
  jobs (the scenarios) keep today's rule, else they pile up on the renders.
* `tools/render.sh BLENDER-ARGS...` (or the gate's own `render` command): one render at a time over all worktrees, a
  fixed thread count (`-t`, default 4), `nice`. `portraits.py`, `paper_doll.py`, `ui_icons.py` and docs/modeling.md use
  it.
* A command held back over 30 s says so once on stderr: what it waits for (cores, memory, a slot) and the largest
  users. Today a waiting build looks like a hung one.

## Check

* A tool test with a fake `/proc/stat`: niced load lets a plain job start, holds a niced one back.
* With a real render running, `make` after a touched common header against the same without it: at most 1.5 times as
  long. Write both numbers here.

## Measured

2026-12-22, `make` after a touched `src/rules/fight_state.h`, ccache off, one portrait render of 4000 samples: 47 s
without the render, 54 s beside it (1.15 times). Another lane's `make check` ran during part of it.

Built as: `tools/render.sh`, the niced cores and the note in `tools/load_gate.sh`, tests `tools/load_gate_test.sh`.
`tools/blender/rebake.py` goes through `render.sh` too. Blender with a window (MCP) does not.
