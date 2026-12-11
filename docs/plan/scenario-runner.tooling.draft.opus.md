# Scenario scripts, play scripts and recordings

Status: draft 2026-12-11, size M, needs nothing first.

## Problem

Agents check behaviour and visuals by running the game. dungeon-crawl's scenario runner (`src/test/scenario*`,
`tools/run_scenarios.sh`, its docs/testing.md) drives the game from a text script on a virtual clock (`GameClock`
already has it), takes screenshots and checks values (`expect`); play scripts (`bin/game --play tests/play/<slug>.txt`)
set up a play-test; recordings replay a session the user played. None of it exists here yet.

## Plan

* Port the scenario runner from dungeon-crawl (`src/test/`, `tools/run_scenarios.sh`), with commands for this game:
  `map`, `party`, `give`, `at X Z`, `face DEG`, `walk`, `turn`, `wait`, `shot NAME`, `expect FIELD OP VALUE`.
* `make test [SCENARIO=...]`: the unit tests, then `tests/scenarios/*.txt`, results in `tests/out/<name>/`.
* `bin/game --play SCRIPT`: the setup, then the user plays; `plan.py done-check` runs the play scripts silently again
  (dungeon-crawl's `play_check_failures`, cut out of `tools/plan.py` in plan engine-bootstrap).
* `--no-sound` once the game has sound; AGENTS.md's Testing section names it.
* Recordings (`saves/recordings/`), replayed as scenarios: later, its own plan when needed.
* docs/testing.md: the commands, the output; AGENTS.md: "Scenario tests".
