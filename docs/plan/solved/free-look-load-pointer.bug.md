# A save made in free look loads without the mouse captured

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

Found in the code while fixing [free-look-screen-turn](free-look-screen-turn.bug.md), not yet reproduced in the game.

## Repro

1. Tab (free look), save, Escape to the main menu, Tab off or start the game anew (the pointer is free).
2. Load that save.

## Expected

The mouse is captured and turns the view, as when it was saved. A save made without free look, loaded from free look:
the pointer is free.

## Actual

`Exploration`'s constructor sets `pointerHeld_` to the loaded `freeLook` without setting the window's mode, so
`update` sees no change and leaves the mode as it was until a screen opens and closes, or Tab.

## Fixed when

* The constructor takes `pointerHeld_` from the window (`SDL_GetWindowRelativeMouseMode`), so the first `update` sets it.
* A test that names the plan fails before the fix and passes after it (the scenario field `mouse_held`).

## Play-test

* Save in free look, leave free look, load: the mouse turns the view at once.
