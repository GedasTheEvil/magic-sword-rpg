# Monster resistances as percentages per damage type, physical included

Status: draft 2026-12-14, size M, needs first: [monster-combat](monster-combat.feature.draft.opus.md).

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

## Play-test

* `bin/game --map content/maps/test-region`: hit a monster with 50 % physical resistance: half the damage in the
  message line; one with 100 %: immune.
