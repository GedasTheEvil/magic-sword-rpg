# A kill gives everyone its full experience, never divided, at least 1

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size S, needs nothing first.

The user, 2026-12-26: all living things give experience when killed, the minimum is 1. "XP is NEVER divided. This was not
my decision." The split came with plan [monster-combat](monster-combat.feature.md), an agent's choice.

## Repro

Kill a hen, a goat or a rat with four members able to fight.

## Expected

Each member able to fight gets the monster's whole `xp`: a goat (3) gives 3 to each. Every living thing gives at least 1.

## Actual

`shareExperience` (`src/rules/combat.cpp`) divides `xp` by the members able to fight and rounds down: a goat gives 0 each.
The sparrow's row has `xp` 0.

## Fix

* `shareExperience`: no division; each member able to fight gets the full `xp`, then the Learning bonus on top. Rename it
  (it shares nothing now). Who is not able to fight still gets nothing, as today.
* `monsters.tsv`: the sparrow's `xp` 0 becomes 1. The table reader (`src/world/tables.cpp`) reports an `xp` below 1.
* Quests do not change: each member already gets the full reward; a long quest's stages each pay their part of it.
* Kills now pay four times as much to a full party, so levels come faster. Do not lower the `xp` numbers to make up for it:
  report to the user what clearing the bog cave and the bat cave gives now, balance is theirs.
* Tests that expect the split: `combat_test.cpp` (31 between two), `passive_skills_test.cpp` (400 among four),
  `fight_state_test.cpp`; scenarios and play scripts with an experience `expect`.
* Docs and comments that say split: where-is-x.md, `combat.h`, `character.h`, `fight_state.h`; design.md Combat gets the
  rule as the user's decision; check its cave totals ("about 2500 experience").

## Fixed when

Unit tests naming this plan pass and failed before: `xp` 31 gives 31 to each able member, 1 gives 1, a member who cannot
fight 0; a row with `xp` 0 is a table error.

## Play-test

* `bin/game --play tests/play/kill-experience-minimum.txt`: the yard in Pagirys. Kill a hen (ahead): "Hen dies: 1
  experience each"; a goat (40 m behind, in its pen): 3 each. The Stats page of all four went up by it.
