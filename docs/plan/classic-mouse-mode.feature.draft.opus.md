# Classic mouse mode: right-click on the world shows info, no right-drag look

Status: draft 2026-12-14, size S, needs nothing first.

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

## Play-test

* `bin/game --map content/maps/test-region`: Tab to the fixed mode, right-click a rat: its info box while held, the
  view stays; Tab to free look: the mouse turns the view.
