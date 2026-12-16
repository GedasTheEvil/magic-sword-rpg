# Classic mouse mode: right-click on the world shows info, no right-drag look

Status: solved 2026-12-16 (play-tested by the user). Was: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-14, size S, needs nothing first.

## Idea

From the monster-combat grill (the user, 2026-12-14). Two camera modes exist (Tab, design.md Movement): free look and
fixed. In the fixed mode a right-drag on the world still turns the view (`looking` in `src/game/main.cpp`). The user
wants two clean modes: free camera (the mouse turns the view, as now) and the classic mouse of MM6: a pointer only, the
view turned by keys (arrows), a right-click on anything shows its info box (MM6-8's way, plan right-click-info).

## Plan

* Fixed mode: drop the right-drag look; a right-click on the world shows the info box of what is under the pointer
  while held: a monster (name, its health as words: healthy, wounded, almost dead; more with an Identify monster skill
  later, its own plan), decor or an item on the ground (its name), a door (where it leads). Nothing under it: no box.
* Free look: unchanged.
* design.md Movement and UI: the two modes as above.
* A scenario: right-click a monster in the fixed mode, `shot`: its box; the view did not turn.

## Done

* The right-drag look is gone (`looking_`); the fixed mode turns by the keys only. The monster's and villager's box was
  plan monster-info's already (its health by See Life, not as words).
* A right-click elsewhere on the view: the nearest along the ray of a door ("Door to X", "Exit to X"; a region's door,
  a point, as a 1 m post; it wins over a decor up to 1 m before it), a forage plant or a decor (its row's name; every
  decor's boxes, blocking or not, `Look`). Rays: `Obstacle::rayHit`, `rayHitsDoor`, unit-tested.
* Scenario `tests/scenarios/solved/classic-mouse-mode.txt` (screen `look`, the yaw unchanged).

## Play-test

* `bin/game --play tests/play/classic-mouse-mode.txt`: hold the right button on the door between the stones: "Door to
  Test dungeon"; on a stone: "Standing stone"; on the sky: no box; the view never turns with the mouse.
* Walk to the rats (south-east), right-click one: its info box while held.
* Tab to free look: the mouse turns the view.
