# A long fall hurts

Status: draft 2026-12-24, size S, needs nothing first.

## Idea

Found by the skill audit ([skills-audit.md](../skills-audit.md)): Feather Fall (a spell, its stone, book, scroll and
stick, sold in two guilds) guards against damage that does not exist. `Move` in `src/game/party_move.cpp` only says "The
party fell 8 m". design.md, The body, sets the height: 6 m. May be implemented without the user.

## Plan

* A landing from `BodyTuning::FALL_DAMAGE_FROM` (6 m) or more without Feather Fall hurts each character not dead or
  stoned: 10 % of their own maximum health for each full metre above 5 (6 m: 10 %, 10 m: 50 %, from 15 m all of it).
* Physical, but no armour and no resistance cuts it. It leaves at least minus endurance + 1: unconscious, never dead.
* A pure function `fallDamage(metres, healthMax)` and `hurtByFall(tables, party, metres)` in `src/rules/world_update.*`;
  `Move` returns the landing's metres and the caller (`Exploration`) applies it: the message "The party fell 8 m: 30 % of
  their health", the hurt faces as at a bite. The whole party down: the usual fade and waking (`partyDown`).
* Landing in water at least 1 m deep: half.
* Walk the fort slopes of Kernavė, Medvėgalis and Pagirys with the map checker's note of the longest fall (`mapcheck
  -v`): a place where an ordinary walk falls 6 m is named in the report, not changed.
* design.md Magic (as built, Feather Fall: "no fall damage exists yet") and Movement.

## Unit tests

`tests/unit/world_update_test.cpp`: 5.9 m nothing, 6, 10, 20 m, Feather Fall nothing, the dead untouched, never dead, half
in water, the whole party down.

## Play-test

* `tests/play/fall-damage.txt`: a high edge in the test dungeon's gallery or a cliff of 8 m, Eglė knowing Feather Fall.
* Walk off the edge: everybody is hurt, the message says how far. Cast Feather Fall, walk off again: nothing.
