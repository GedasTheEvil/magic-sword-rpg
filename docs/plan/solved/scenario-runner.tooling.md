# Scenario scripts, play scripts and recordings

Status: solved 2026-12-11. Was: draft 2026-12-11, size M, needs nothing first.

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

## Choices (implemented 2026-12-11)

* Lean port: no batches or forks, no `SCENARIO_DRAW_ALL`, no crash handler, no recordings (their own plan when
  needed). Every frame draws; the scripts are short.
* Parser GL- and SDL-free in the base library (`src/core/scenario_script.*`, unit-tested); the runner in the game
  (`src/game/scenario.*`). main.cpp keeps a handful of hooks: the setup folded into its options (`ApplyScript`), one
  call before the events, one filter in the event loop, the held keys for `Move`, one call after the draw, `finish`
  at the end; the creation screen's loop has the same calls.
* Setup commands (`map`, `at`, `entrance`, `party`, `give`, `skill`, `condition`, `character`, `size`; `face`, `look` also in the
  run) work as the command line's flags; a setup-only one after the first run command is a parse error. `party` is
  `default` (no creation screen, the default in a script) or `create`.
* Run commands: `wait`, `walk forward|back|left|right M` (holds W S Q E, fails blocked after 30 still ticks), `turn`
  (instant), `hold KEY T`, `key`, `type`, `click`, `drag`, `use` (= `key F`), `shot`, `expect`. Keys, clicks and text
  are SDL events the script pushes (marked, so a run ignores the user's own input); held keys replace the keyboard
  state in a run.
* `expect` fields: x y z yaw pitch grounded selected character spellbook screen (text) map (text), per character hp
  mana items worn, gold. A failed `expect` is reported and the run goes on (dungeon-crawl's).
* `--play SCRIPT` runs the setup only; flags combine, the script's setup wins over the same flag. `done-check` copies
  each play script with `wait 5` into `tmp/playcheck/` and runs them (`play_check_failures`).
* The waiting plans' inline play commands became `tests/play/<slug>.txt` (variants `.expert` for item-skill-ranks and
  unidentified-items).
