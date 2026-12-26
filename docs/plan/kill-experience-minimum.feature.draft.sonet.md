# Every kill gives experience, at least 1 each

Status: draft 2026-12-26, size S, needs nothing first.

## Idea

The user, 2026-12-26: all living things give experience when killed, the minimum is 1.

Today `shareExperience` (`src/rules/combat.cpp`) divides the row's `xp` by the members able to fight and rounds down: with
four of them a hen, a crow (1) or a goat (3) pays 0 each. The sparrow's row has `xp` 0.

## Plan

* `shareExperience`: a share is at least 1 for each member able to fight ("minimum 1" read as 1 each, what the message
  line shows; the agent's reading). The Learning bonus comes after, as now. Who is not able to fight still gets nothing.
* `monsters.tsv`: the sparrow's `xp` 0 becomes 1 (the only row at 0). The table reader (`src/world/tables.cpp`) reports
  an `xp` below 1 as an error, so no later row pays nothing.
* Bigger monsters and quest rewards do not change.
* Unit tests: `combat_test.cpp` (1 and 3 among four pay 1 each; 31 as before; a member who cannot fight 0), the table error.
* design.md: Combat and Animals ("a little experience") say the minimum.

## Play-test

* `bin/game --play tests/play/kill-experience-minimum.txt`: the yard in Pagirys. Kill a hen and a goat: the message line
  says "Hen dies: 1 experience each", never 0; the Stats page went up by it.
