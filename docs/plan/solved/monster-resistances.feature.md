# Monster resistances as percentages per damage type, physical included

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [monster-combat](monster-combat.feature.md).

## Idea

From the monster-combat grill (the user, 2026-12-14). A monster's resistance to a damage type is a percentage of that
damage it ignores, always (no roll): 50 % physical halves every physical hit, 100 % takes none of that type (oozes and
slimes, MM6-7's). Today `monsters.tsv` holds MM's 0 to 200 scale (200 immune) for fire, air, water and earth only.

## Plan

* Damage types: physical, fire, air, water, earth, poison, body, mind, spirit, light, dark (the magic schools' and the
  characters' resistances, design.md Party); the combat code tags every hit with its type (monster-combat: all
  physical).
* `monsters.tsv`: `resist_<type>` columns 0 to 100 (percent; blank 0), the old 0 to 200 values converted; the validator
  checks the range.
* Damage taken = damage x (100 - resistance) / 100, rounded down, at least 0; a fully resisted hit says so in the
  message line ("Ooze is immune to physical damage").
* design.md Monsters: the rule. Unit tests: 0, 50, 100 %.
* A monster with 100 % physical (an ooze or slime row, model to pick) to see it in the game.

## Done

* `DamageType` (src/world/tables.h): the eleven types; `monsters.tsv` has a `resist_<type>` column each, 0 to 100
  (the validator's range); the old 0 to 200 values halved. Characters keep MM's 0 to 200 (`MAX_RESIST`).
* `resistedDamage`, `immune` (src/rules/combat.h); `FightState::strike` applies them to every blow and shot of the
  party (physical) and writes the line: "... for 4 (50 % resisted)", "Ooze is immune to physical damage".
* New family `ooze` (the egg cluster's model, a green tint of its texture `ooze.png`): 100 % physical and poison,
  territorial, still. The clay figure (`ushabti`) and the jackal statue (`anubis`) 50 % physical. The test region
  places an ooze and a clay figure north of the mine door.
* Tests: combat_test (0, 50, 100 %), fight_state_test (immune, half), tables_test (the range), the scenario
  `tests/scenarios/solved/monster-resistances.txt`.

## Play-test

* `bin/game --play tests/play/monster-resistances.txt`: the ooze in front (green blobs), the clay figure coming.
* Attack the ooze (Q): "Ooze is immune to physical damage", it never dies.
* Attack the clay figure: "... hits Clay figure for N (50 % resisted)"; it takes about twice the blows to die.
