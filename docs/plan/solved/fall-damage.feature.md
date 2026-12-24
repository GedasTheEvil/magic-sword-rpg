# A long fall hurts

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

## Idea

Found by the skill audit ([skills-audit.md](../../skills-audit.md)): Feather Fall (a spell, its stone, book, scroll and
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

## As built

Choices (open to change):

* Water halves the damage from 0.5 m deep, not 1 m: the party cannot enter water deeper than 1 m (`WADE_DEPTH`), so
  "at least 1 m" would almost never hold.
* The damage rounds up (a fall of 6 m always hurts); the message shows the full metres counted.
* A save made in the air falls only from where it was made (the save's rule as it was): quick save and load late in a
  fall can spare the party.
* The high edge for the tests and the play-test is its own map, `content/maps/test/test-fall/` (the test dungeon's
  gallery is 4 m).
* `mapcheck -v` now notes a map's longest fall of 6 m or more, by a walk or a jump.

Falls on the shipped maps (walk speed): no walk off an edge reaches 6 m. A jump does at three places, not changed:
Belozersk 6.6 m from 262,170.3; Kernavė 6.8 m from 258.9,240.4; Pagirys 6.2 m from 66.1,121.1. Running off the Kernavė
edge at 256.8,240.5 was measured at 6.0 m (10 %), 5.9 m at Pagirys 70.6,120.4. Dungeons: at most 1.3 m.

## Play-test

* `bin/game --play tests/play/fall-damage.txt`: walk forward off the ledge: everybody loses 30 %, the message says 8 m.
* Back by the pit's south end, up the ramp; key 4, Z (Feather Fall), walk off again: "floats down", nobody hurt.
