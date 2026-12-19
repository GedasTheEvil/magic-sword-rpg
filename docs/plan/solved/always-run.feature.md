# Always run setting

Status: solved 2026-12-19 (play-tested by the user). Was: implemented 2026-12-19, waiting for the user's play-test. Was: draft 2026-12-18, size S, needs [main-menu](main-menu.feature.md) first.

## Idea

The user's ask (2026-12-18): an "Always run" option. On, the party runs by default (running speed, 7 m/s; design.md
Controls) and Shift walks instead; off (the default), as today: walk, Shift runs.

## Plan

* An `always_run` bool in the settings file the main menu's Options write (`settings.ini`, plan main-menu), default
  off, read at start and saved on change.
* A toggle row "Always run" in the Options screen, the same look as its other rows (docs/ui.md).
* Movement: run = Shift XOR always_run, at the one place Shift is read for running (grep the run speed). Jump rules
  (take-off at most at walking speed) unchanged.
* design.md Controls: one sentence on the option.
* Unit test: the run rule (Shift, always_run) -> run or walk, all four cases; the setting's parse and default.

## Play-test

* `bin/game --play tests/play/always-run.txt`: Escape, Options, turn Always run on, back to the game: plain W runs, Shift+W walks.
* Restart the game: the option is still on. Turn it off: W walks, Shift runs.
