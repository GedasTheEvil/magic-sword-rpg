# A compile ccache already has does not queue at the load gate

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

No behaviour of the game changes and tests cover it: may be implemented without the user.

## Problem

Why a finish "rebuilds for 8 minutes": mostly it does not compile, it queues. The makefile puts the gate in front of
ccache (`$(GATE) $(CCACHE) $(CXX)`, the `%.o` rules), and `tools/load_gate.sh` (`run`) starts one job at a time under
`start.lock`, each after a 0.5 s sample (`GATE_SAMPLE_S`) unless no other job runs. A cache hit takes 0.01 s and still
waits its turn, and the turn is shared by all lanes.

Measured 2026-12-24 from `tmp/jobs/`:

* 45 lane and main builds with over 100 compiles: 0.55 s per compile at best, 0.87 s median, 3.2 s at worst
  (hirelings, 156 compiles, 492 s). None is faster than the sample.
* The build in the main folder after a merge compiles the tree the lane has just built: wolves 179 compiles in 163 s,
  hirelings 156 in 194 s, banya 176 in 104 s, all of it with idle cores (12 of 16 for banya).
* lane-queue changed only tools: 259 compiles, 157 s, at most 3 of 9 slots used.
* `make` in a fresh, unchanged lane beside a push and four other lanes, so with nearly everything in the cache: 227 of 264
  objects after 17 minutes (then stopped).
* ccache does share objects between worktrees: the same source in main and in a fresh lane is a direct hit in 0.01 s.

## Plan

* The gate goes behind ccache: `CCACHE_PREFIX` names a small wrapper (`tools/gate_compiler.sh`: `exec "$(dirname
  "$0")/load_gate.sh" run "$@"`), and the compile rules call `$(CCACHE) $(CXX)` without `$(GATE)`. ccache runs the
  prefix only when it really compiles; the prefix is not part of its hash (both tried with ccache 4.12.3), so the
  cache stays valid. A wrapper file is needed: ccache takes each word of the prefix as a program.
* With `NO_CCACHE=1` or no ccache: `$(GATE)` in front, as today. Links, clang-tidy, unit shards and scenarios keep the
  gate.
* `GATE_STATS` (the "build load" line) counts real compiles only; say so in docs/development.md.

## Must not change

The limits for real compiles (9 jobs over all runs, idle cores, memory, swap); the compile flags; the objects.

## Check

* `tools/load_gate_test.sh`: with a private `CCACHE_DIR`, a first compile goes through the gate, the second does not
  (count the calls of a fake gate), and a failing compile keeps its exit code.
* `make` in a fresh lane of an unchanged main, before and after, both numbers here. Expected: from 2 minutes or more
  to some seconds plus the links.

## Saves

About 1.5 to 3 minutes for every finish (the main folder's build), the same for each new lane's first build, and the
queue time the other lanes lose to it. It helps every coming plan, so it goes first.

## Risk

Low. On a miss ccache runs the preprocessor outside the gate: up to 9 short processes per `make`. If five lanes at
once make that felt, `CCACHE_PREFIX_CPP` can gate it too.

## Result (2026-12-24)

* `make` in a fresh lane of an unchanged main, everything in the cache: 339 s before (load 8 to 13, other lanes
  building), 4 s after (load 7).
* Real compiles still queue: 45 sources recompiled with `CCACHE_RECACHE=1` made 50 gate passes (45 compiles, 5 links),
  at most 9 at once, 105 s.
* With ccache switched off or failing inside, ccache runs the compiler with the prefix too, so it is gated as well
  (tested with `CCACHE_DISABLE=1`).
* A gate note that has to go to stderr takes ccache's own stderr (`UNCACHED_ERR_FD`): else it would be cached with the
  object and repeated by every hit.
* The preprocessor outside the gate: 0.15 s for `magic_test.cpp`, so `CCACHE_PREFIX_CPP` stays unused.
