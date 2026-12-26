# Solved scenarios run again and now and then

Status: solved 2026-12-26. Was: draft 2026-12-26, size S, needs nothing first.

## Problem

`tests/scenarios/solved/` runs nowhere (not `make check`, not a push), so its scripts rot unseen. They are the only
end-to-end checks of the first quests. On 2026-12-26, 35 of 232 failed: nearly all out of date (tile places, the main
menu's rows, maximum health and mana, starting items and gold, new monsters on a map), none a fault in the game. They
were repaired then (bat-cave by plan alchemy-grey). Full run: 232 scripts in 43 minutes on a shared, busy machine.

## Plan

* `tools/release_scenarios.sh` (or `make test-solved`): `tools/run_scenarios.sh tests/scenarios/solved/*.txt` with
  `SCENARIO_TIMEOUT=300`, as a job, the failed names and first `FAIL` line of each at the end.
* When: before a release tag (a version without `-dev`), not at a push. `tools/plan.py solve` already prints the tag
  command: print this one beside it. `SCENARIO_DRAW=all` if the script draws every frame there too.
* Cheaper alternative, if 40 minutes is too much for a release: `push_check.sh` adds a rotating tenth of the solved
  ones (by the commit count), about 4 minutes, every script seen once in ten pushes.
* docs/plans.md (Solved) says a parked scenario "may fail once the rules change (no fix needed)": change it to "the
  release run keeps it green, or it is deleted when its checks are unit tests".
* Keep them green: pick tiles with `tile NAME`, set the purse with `gold N` rather than rely on a new party's.

## Fixed when

The command exists, the release steps name it, and a run of it passes.

## The first run

2026-12-26, for 0.56.0: 285 scripts in 29 minutes, 15 failed, all out of date since plan
[building-screen](building-screen.feature.md) (buttons in other places, the lessons behind Learn skills). Repaired, each run again
alone until it passed; 14 more that passed by luck of a click in the wrong place now click by name. No fault in the game.
