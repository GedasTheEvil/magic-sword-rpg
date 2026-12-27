# A scenario command and a field are each written in one place

Status: draft 2026-12-27, size S, needs nothing first.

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
