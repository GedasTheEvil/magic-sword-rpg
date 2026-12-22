# Spell bolts and sparks fly through hills and indoor walls

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

Found 2026-12-22 by reading the code (plan free-shot), not yet seen in the running game.

## Scope

Only spells that fly: the bolts (Fire Bolt, Water Jet, Mind Blast) and Sparks. The user, 2026-12-22: walls stop
projectile spells; a spell that hits all round the party works through every wall
([design.md](../../design.md#magic), Walls). So `castTremor` stays as it is (a radius, no wall check), and so will the
fire ring of [magic-expert](../magic-expert.feature.draft.opus.md). Turn Undead keeps its own "in sight" rule.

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
* A unit test that guards the scope: Tremor still hits a monster in its radius behind an indoor wall (passes before
  and after the fix). No wall check goes into `castTremor`.

## Fixed when

* A test that names the plan fails before the fix and passes after it.

## Play-test

`bin/game --play tests/play/spells-through-walls.txt` (the test dungeon, a wall 5.5 m ahead, not two steps: nearer,
the sparks come back under the view; Eglė knows Sparks).

* Press 4, then Z, and watch: the sparks reach the wall and come back into the room, then lie on the floor. None
  vanishes into the wall.
* Walk up to a wall or into a corner and cast again (4, Z): no spark gets through, from close by either.
* With a monster (any fight): a bolt cast as it ducks behind a corner or a hill says "is stopped by something in the
  way"; a bolt at one in the open or up a slope still lands.

## Implemented notes

* `FightState::blocked` asks `MonsterGround::openAt` at the step's end; the call of `clear` (never sampled a step that
  short) is gone.
* Indoors a spark now also bounces off a riser too high for its hover (about 0.35 m) instead of hopping onto it.
