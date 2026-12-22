# Spell bolts and sparks fly through hills and indoor walls

Status: draft 2026-12-22, size S, needs nothing first.

Found 2026-12-22 by reading the code (plan free-shot), not yet seen in the running game.

## Repro

1. Cast Fire Bolt at a monster that ducks behind a hill's shoulder (outdoors) or a wall's corner (indoors) while the
   bolt flies; or throw Sparks against an indoor wall.

## Expected

The bolt stops at the ground or the wall ("is stopped by something in the way"); a spark bounces off the wall.

## Actual

Only decor boxes stop them. `FightState::blocked` (`src/rules/fight_spells.cpp`) asks `MonsterGround::clear` for each
step of `SPELL_STEP` 0.25 m, but `clear` samples the way every 1 m outdoors and 0.25 m indoors (`src/world/monsters.cpp`)
and leaves both ends out: a step that short has no sample, so it is always clear.

## Plan

* `blocked` also asks whether the step's end is open: `MonsterGround::openAt` (plan free-shot added it for arrows).
* Unit tests, failing first: a bolt into a hill, a bolt and a spark into an indoor wall; a bolt over flat ground still
  lands; a cast close to a wall or on a slope is not stopped at once.

## Fixed when

* A test that names the plan fails before the fix and passes after it.

## Play-test

* A play script indoors, Sparks learned, facing a wall two steps away: the sparks bounce back, none vanish through it.
