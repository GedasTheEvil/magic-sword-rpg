# A timed-out scenario runs again alone before it fails a push

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

No behaviour of the game changes and tests cover it: may be implemented without the user.

## Problem

A push runs every kept scenario (32 on 2026-12-23) beside tidy-push and the lanes, each with a limit of 120 s
(`SCENARIO_TIMEOUT`, `tools/run_scenarios.sh`). On a busy machine the slowest go over it and the whole push fails. In
`tmp/jobs/`, about 20 pushes: three failed on `exit 124` alone, after 4 to 11 minutes each:

* `push58`: order-town, slavic-town;
* `push53`: reputation-grove, reputation-hated;
* `push5`: order-castle-walk.

No rule was broken in any of them; the push was started again from the beginning. Pushes use `SCENARIO_TIMEOUT=300` by
hand since then. The same limit stopped lane finishes (`lane-fort-scenarios.prev` 127 s,
`lane-errand-rules-scenarios.prev` 131 s).

## Plan

* `tools/run_scenarios.sh`: after the parallel run, each scenario that ended with 124 (or 137, the kill after it) runs
  again, one at a time, with twice the limit. Its second result counts. The output says so: `== PATH (again, alone)`,
  and the last line `32/32 scenarios passed (2 of them on a second run alone)`.
* A scenario that fails an `expect` (exit 1) never runs again: that would hide a real fault.
* At the end the five slowest with their seconds, so a scenario that grows is seen before it hits the limit.
* `push_check.sh` needs no change; drop the habit of `SCENARIO_TIMEOUT=300` from the notes.

## Must not change

Exit codes, the `== PATH` and `   exit N` lines `push_check.sh` reads for its list of failed ones (the first,
timed-out result must not be on that list when the second run passes).

## Check

`tools/run_scenarios_test.sh` with a fake game (a variable for `bin/game`, as `lane_test.sh` does with `LANE_BUILD`):
times out once then passes: exit 0; times out twice: exit 1; fails an expect: exit 1 after one run.

## Saves

A failed push of 4 to 11 minutes about every seventh time, and the agent's round to understand it. More when more
towns come: each adds a scenario of this length.

## Risk

Low. A scenario that really hangs costs up to 4 minutes more before the push fails.

## Result (2026-12-24)

* As planned, but the second run has the same limit, not twice (the task's brief): alone every kept scenario ends well
  inside it, and a real hang costs less.
* A game that timed out after a failed command (`-> FAIL` in its `result.txt`, written at once) is not run again.
* Once one times out alone too, the others that timed out are not tried again (`(not run again)`): the run has failed,
  and a game that always hangs would cost its limit once per scenario.
* Tried with the real game, six scenarios, limit 60 s, load 13: `banya` timed out beside the others and ran again alone;
  the other five ran once.
* The seconds in "slowest" are the game's own, without the wait at the load gate.
