# Free shot: a bow with no target shoots straight, at the pointer in free look

Status: draft 2026-12-18, size M, needs nothing first.

## Idea

The user's ask (2026-12-18): free attacking with a ranged weapon. With a bow (or sling; slings go, plan [crossbow-skill](crossbow-skill.feature.draft.opus.md)) ready and no hostile target, an
attack still shoots: the arrow flies straight ahead and lands where it lands. Best seen in free look (first-person
mode, crosshair): the arrow flies where the pointer points.

Today `FightState::attack` (`src/rules/fight_state.cpp`) returns false when `nearestInView` finds no target: nothing
happens.

## Plan

* `FightState::attack` with no target and a character whose blow would be a shot (bow, sling; `chooseBlow` at shot
  range): a free shot. Release sound, recovery as a normal shot, a `Missile` with `target = -1`.
* Direction: free look (crosshair): the view ray through the crosshair (`rayAt`, `src/game/world_scene.cpp`), pitch
  included. Classic mouse mode: Q shoots straight ahead along the party's yaw and the view's pitch; a click on empty
  world shoots along the click's ray (today such a click falls through to `use()`: keep `use()` when something usable
  is under it, else shoot; pick one rule and write it into design.md).
* Flight: like a spell missile (plan magic-normal-spells) it flies on its own, stopped by a wall, a tree, the ground or
  the water, up to `CombatTuning::SHOT_RANGE` (or a bit further, then drops). Gravity optional (a slight arc reads
  well; implementer's choice, keep it simple).
* It hits the first monster on its path: roll to hit and damage then (as a normal shot), wake/anger it as a hit does.
  A timid animal hit this way flees as on any hit (plan village-animals, animal-click-no-attack). A villager on the
  path: decide whether it hits (the Q rule turns villagers into monsters; a stray arrow should not, simplest: it
  passes or stops harmless; write the choice into design.md).
* Where it stops: the arrow sticks a few seconds where it hit a wall/ground, then vanishes (no pickup: no ammo yet).
* Melee-only character with no target: unchanged (nothing, or a swing at the air with no effect; implementer's
  choice).
* Turn mode (plan turn-mode): a free shot uses the turn like a shot.
* Unit tests: the free shot's missile from a party spot and direction (no target); its stop at a wall; its hit on a
  monster crossing its path; no shot for a melee-only character.

## Play-test

* `bin/game --play tests/play/free-shot.txt` (Pagirys, a bow in hand, no monster near): Tab to free look, aim at a
  wall, a tree, the sky, click: the arrow flies there and stops at the wall/tree.
* Q in classic mode: the arrow flies straight ahead.
* Aim at a monster that is not the nearest one: the arrow hits that one.
