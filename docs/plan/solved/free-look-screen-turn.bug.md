# Free look: the mouse turns the view under the open inventory or spellbook

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

The user, 2026-12-22: in free look, with the inventory or the spellbook open, moving the mouse turns the minimap (and
the camera).

## Repro

1. Explore in free look (Tab; the mouse turns the view).
2. Press I (character screen) or C (spellbook): the pointer shows.
3. Move the mouse: the minimap in the party bar turns with it. Close the screen: the party looks another way.

## Expected

While a screen is open the mouse is only its pointer: the view's yaw and pitch and the minimap stay. Closed, free look
turns the view again, from the same direction as before.

## Actual

Every mouse movement over the screen turns the camera, yaw and pitch.

## Cause (found while filing, by reading the code)

* `CharacterScreen::handle` and `SpellbookScreen::handle` (`game/party_screens.cpp`) return false for
  `SDL_EVENT_MOUSE_MOTION`, so `Exploration::handle` passes it on to `Exploration::mouse` (`game/exploration.cpp`).
  Its motion branch checks only `g.cam.freeLook`, not whether a screen is open (the click branch above it does:
  `screens_.top() == nullptr`). The other screens take every event, so they are not affected.
* Came with the pointer in these screens (plan inventory-free-look-pointer): only the relative mode was let go.

## Fix

* The motion branch turns the view only with no screen open (`screens_.top() == nullptr`), as the click branch.
* The frame a screen closes: the pointer is held again in `Exploration::update`; check that the first motion after it
  makes no jump (`SDL_GetRelativeMouseState` or dropping that motion, only if it does).
* Check too, the same code: Tab with the spellbook open. `toggleFreeLook` sets the relative mode but not `pointerHeld_`,
  so `update` may see nothing to correct and the pointer stays lost while the book is open. Let `update` alone set the
  mode, if so.

## Fixed when

* A test that names the plan fails before the fix and passes after it. The scenario runner sends no mouse motion today:
  either a small command for it (`mouse DX DY`, relative pixels; docs/testing.md), then Tab, `key I`, `mouse 200 50`,
  `expect yaw` unchanged, the same with C, and turned once closed; or the rule in a function a unit test can call.
* The same test covers that free look with no screen open still turns the view.

## Play-test

* `bin/game --play tests/play/free-look-screen-turn.txt`, press Tab (free look), then I and move the mouse: the minimap
  stands still. I again: the view is where it was, and the mouse turns it.
* The same with C (the spellbook). With the book open press Tab twice: the pointer never goes away.

## Findings

* Tab with the spellbook open did leave the pointer captured; `update` alone sets the mode now.
* No view jump once a screen closes (a probe under Xvfb, X11: the first motion after the pointer is held again carries
  only its own delta; Wayland not probed), so no motion is dropped.
* The test: `tests/scenarios/solved/free-look-screen-turn.txt` (new: the `mouse DX DY` command, the `mouse_held` field).
