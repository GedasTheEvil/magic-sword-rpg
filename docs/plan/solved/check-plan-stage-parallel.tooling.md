# The plan stage of make check runs its checks at the same time

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

No behaviour of the game changes and tests cover it: may be implemented without the user.

## Problem

The plan stage of `make check` (`tools/check_stages.sh`, `stage plan`) runs 22 commands one after the other. In the
last 60 passed runs of `.git/check-stages.log` it takes 57 s of 173 s on average, as much as the unit tests (62 s) and
tidy (52 s), and it never depends on the change. `make check` ran 88 times on 2026-12-23. The parts, one by one on
2026-12-24:

| Command | s |
|---|---|
| `bin/mapcheck content/maps/*/*` | 15.3 |
| `tools/lane_test.sh` | 9.4 |
| `tools/plan_test.py` | 7.2 |
| `tools/job_test.sh` | 7.1 |
| `tools/load_gate_test.sh` | 4.2 |
| `tools/commit_test.sh` | 1.9 |
| the rest | under 1 each |

They mostly wait (`sleep` in the tool tests), and `mapcheck` works on one map after the other, so each new town or
dungeon makes every check longer.

## Plan

* `plan.py links` first and alone: it writes files the others read. Then the rest at the same time, each with its
  output in a file, printed in today's order when all have ended (the way tidy and unit do it further down in the
  script).
* `mapcheck` as one call per map, through the load gate (`tools/load_gate.sh run`); the small ones not gated.
* Any failure fails the stage; the output names the command that failed.

## Must not change

Which checks run, the log line's format (`plan=` stays), the exit code. No check is skipped by what changed: they are
cheap once parallel, and a skipped one is a gap.

## Check

* A run with one command made to fail: the stage fails and names it.
* The tool tests ten times in this order beside each other: no failure (they use their own temp folders; two that
  share a port, a display or a lock go one after the other).
* `plan=` before and after, here. Expected: about 15 s, the longest single part.

## Saves

About 40 s per check, so per finish and per commit; more with every new map (forts, towns, traps bring dungeons).

## Risk

Low: a tool test with tight timing may turn flaky beside others. Then run that one apart rather than loosen its
limits.

## Result (2026-12-24)

* `tools/run_checks.sh` runs the commands, at most 12 at once, every one to its end, and names each that failed;
  `check_stages.sh` keeps the list. The same commands as before run, and `run_checks_test.sh`.
* `plan=` run in turns, old and new: 77 and 84 s before, 20 and 19 s after (load 13 to 17, five lanes at work).
* The tool tests ten times beside each other at load 12 to 18: no failure.
* `mapcheck` in three niced calls of five maps, not gated (it was not before either). Gated, as the plan said, was tried
  first: with another lane's scenarios holding all nine slots the stage took 112 s. A call takes 26 MB and one core for
  7 to 12 s and gives way to everything not niced. All 15 maps are still checked.
* A command made to fail (`baseline_test.sh`): `FAIL:plan` in the log, exit 1, the command named on the last line.
