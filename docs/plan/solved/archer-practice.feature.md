# The fort archer shoots at his target

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size M, prio low, needs nothing first.

## Idea

The user, 2026-12-26: in Pagirys the guard with the bow by the archery target should shoot at it, "sometimes attacks it,
sometimes stops". The user's thought was a target that is a monster immune to everything. Plan
[fort-guards](fort-guards.feature.md) left the archer (Vykintas) standing.

## Approach

No monster: Vykintas is a walker, no monster until the party attacks him, so plan
[monsters-fight-monsters](../monsters-fight-monsters.feature.md) does not help him either. A target that is one would also need keeping out of Q, clicks, the monster info, area spells and kill counts. Instead the walker gets
something to do at his place, for the eye alone. Most of it is there:

* The clip: `VILLAGER_CLIPS` (`src/model/model_info.h`) has the optional `_att_ranged`; the guards' models carry it.
* The arrow's model and how a loose arrow sticks (`FightState::Missile`, `free`, plan [free-shot](free-shot.feature.md)).
* Missing: `Villagers::pose` (`src/game/villagers.cpp`) plays only walk and idle, `WalkerState` has only stand, walk, wait.

## Plan

* region.map: an option on the `walker` line, `practice X Z`: `walker vykintas 106 109 radius 0 practice 95.6 108`. The
  reader checks it: a decor there, the walker's model has the clip; `bin/mapcheck` that the line of flight is clear.
* `src/world/walkers.*`: a state `Act`. He turns to the target and shoots 3 to 6 arrows, a few seconds apart, then stands
  easy 20 to 40 s, and again (seeded random).
* He stops at once when talked to, and does not shoot while the party or a walker is near the line of flight.
  Attacked, he turns into a guard as today.
* The arrow: leaves at the clip's release (`MonsterTuning::SHOT_AFTER` is the guards' timing), flies to the target's face
  with a little scatter, sticks about 20 s. It harms nobody and takes no part in the fight: a small list of its own beside
  the walkers, not a `Missile` with a caster. The release and hit sounds, by distance, as a guard's shot.
* Turn mode: he stands still with the world. Not saved: loaded, he starts with a rest.
* His talk (`content/talk/`): a line about the practice, if he has none.
* Unit tests (`walkers_test.cpp`): shoots and rests in turn, stops for a talk and for the party in the line. A scenario
  with a shot of the arrow in the target.
* Docs: design.md (the `walker` line, Walkers), glossary.md (practice).

## Later, not in this plan

The user, 2026-12-26: idle or attack animations in other places too, only an idea for now. Name the state and the option so
that more can follow: a smith at the anvil, a wood chopper, two guards sparring, a woman at the well. Each needs its own clip
(only the guards' shot and the attack clips exist), so each is modelling work, a plan of its own.

## Play-test

* `bin/game --play tests/play/archer-practice.txt`: inside the fort Ąžuolkalnis. Vykintas shoots a few arrows at the target,
  they stick in it; he rests, then shoots again.
* Talk to him while he shoots: he stops and turns to you.
* Step between him and the target: he holds his shot.
