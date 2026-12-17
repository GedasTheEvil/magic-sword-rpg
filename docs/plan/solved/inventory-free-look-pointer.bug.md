# Inventory has no pointer in free look

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-16, size S, needs nothing first.

## Repro

1. Explore in free look (Tab; the mouse turns the view, crosshair shown).
2. Press I: the character screen (inventory) opens.

## Expected

The pointer shows while the character screen is open, as it does for the spellbook, the rest screen and a building's
screen; drag and drop, right-click info and the buttons work. Closing it (I, Esc) returns to free look with the
pointer held again.

## Actual

No pointer: the mouse stays held (relative mode) and turns nothing useful; the screen is unusable with the mouse.

## Cause (found while filing)

* `CharacterScreen` (`game/party_screens.h`) has no `needsPointer()` override, so `Exploration::update`
  (`game/exploration.cpp`, `screens_.needsPointer()`) keeps relative mouse mode. `SpellbookScreen` and others return
  `true`.
* `CharacterScreen::handle` (`game/party_screens.cpp`) ignores left and right clicks when `c.freeLook`
  (`!c.freeLook && ...`): drop those guards, the pointer is there now (`ScreenContext::mouseAt` already gives the
  mouse in free look).
* `Exploration::toggleFreeLook` closes the character screen ("the free look has no pointer"): that comment is no
  longer true; Tab with the screen open may keep closing it, implementer's choice.
* Check that a click on the open screen in free look does not also hit the view (`clickView` under the crosshair,
  `exploration.cpp`, the `g.cam.freeLook && exploring && down && left` branch).

## Fixed when

* A test that names the plan fails before the fix and passes after it (a unit test on `CharacterScreen::needsPointer`
  via the screen stack, or a scenario: free look on, `key i`, drag an item, `expect` it moved).

## Play-test

* `bin/game --play tests/play/inventory-free-look-pointer.txt`, press Tab (free look on), then I: the pointer shows; drag an
  item to another cell and onto the doll; close with I: free look turns the view again.
