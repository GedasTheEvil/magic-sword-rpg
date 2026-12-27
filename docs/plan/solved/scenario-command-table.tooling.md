# A scenario command and a field are each written in one place

Status: solved 2026-12-27. Was: draft 2026-12-27, size S, needs nothing first.

From the architecture review of 2026-12-27.

## Problem

A new scenario command is written in five places: the enum (`src/core/scenario_script.h`), its row and its parsing in `scenario_script.cpp`
(`parseSetupArgs`, complexity 98, the fourth of the game), its effect in `src/game/scenario.cpp`, its row in docs/testing.md. A field too: enum,
row, `Scenario::View`, its filling in `exploration.cpp`, the switch in `scenario.cpp`, the docs. 12 of the last 58 plans that touched `src/` added one.

## Plan

* A command's row in the table carries its parse function; `parseSetupArgs` and its run twin go, the shared shapes (one word, member and number) are
  helpers.
* The fields that only read the game state (`gold`, `food`, `found`, `reputation`) become a function of the state in one table in
  `src/game/scenario.cpp`; `View` keeps what only the exploration knows.
* `tools/docs_check.py` compares the names in docs/testing.md with the two tables, so that a missing row fails the check.

## Must not change

The language: every script in `tests/scenarios/` and `tests/play/` runs as before, the error texts too.

## Check

* `make check`; `tools/release_scenarios.sh`.

## Decided by the agent

* All of `expect`'s fields are one table (`GETTERS`, `src/game/scenario.cpp`), not only those of the state: a row reads the game state, a
  character, the `View` or a text. The two field switches (`fieldValue`, `expect`) are gone; a field without a getter fails the build
  (`static_assert`, with `Field::Count`).
* `View` lost `map` and `turn`: the state tells them.
* A field keeps its name row in `FIELDS` (core, the parser and its unit tests know no game state) apart from its getter. A command's effect stays
  in `step()` and the setup functions: the plan moves only its parsing.
* `docs_check.py` compares names both ways, not usages (`go` has two rows). The unit test that the page lists every name stays.
