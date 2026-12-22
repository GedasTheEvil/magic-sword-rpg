# Free shot: a bow with no target shoots straight, at the pointer in free look

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-18, size M, needs nothing first.

## Idea

The user's ask (2026-12-18): free attacking with a ranged weapon. With a bow (or sling; slings go, plan [crossbow-skill](../crossbow-skill.feature.draft.opus.md)) ready and no hostile target, an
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

## Choices

* One rule for both modes: Q with no monster and no villager in view shoots along the middle of the view; a click first
  does what it did (a monster, a corpse, a villager, a plant under it, then what is in reach of Space), and with none of
  these shoots along its ray. A click on an animal still says it can't talk.
* Straight for 30 m (what the crosshair shows is what it hits), then a steep fall to the ground. It sticks 5 s.
* The to-hit roll is made at the monster; the damage is rolled at the release, with the bow that shot. A miss angers
  the monster and the arrow flies on harmless.
* Villagers: the arrow passes them by.
* The acting character only (the selected one, else the next ready): without a bow it does nothing, no other archer
  steps in. Slings shoot as bows.
* Turn mode: a free shot is the character's turn; a click in the walk phase does not end the walk.
* What stops the arrow is what stops the party and the spells: the decor's boxes, not the models. A house's box ends at
  its eaves, a tree's is its trunk: an arrow flies through a roof or a crown.
* Scenario field `arrows` (the arrows in the air or stuck).

## Play-test

* `bin/game --play tests/play/free-shot.txt` (a house in the woods, Darius has a bow, no monster near): Q shoots
  straight ahead, the arrow sticks in the wall for some seconds. A click on the view shoots there.
* Tab to free look, aim at the wall, a tree, the sky, click: the arrow flies to the crosshair; from the sky it falls.
* Key 2 (Rūta, no bow), then Q or a click: the next archer shoots (plan q-skips-archers; before it, nothing).
* `bin/game --play tests/play/free-shot.rats.txt` (by the granary): click a rat that is not the nearest: the arrow goes
  to that one. Shoot past the villagers: nobody minds. Click a cow or the dog: it can't talk, no arrow.
