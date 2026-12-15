# Loading screen between party creation and the world

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size S, needs nothing first.

## Idea

Between the party-creation screen and the first frame in the village the window sits still for a noticeable time:
the player can think the game hangs. A loading screen fills that gap and shows the game is working.

Where the time goes (`src/game/main.cpp`, `main`): after `CreateParty` returns, `ShowWorld` loads every model and
texture of the map (`loadShared`) and makes its ground, then `LoadMoveSounds`, `Fight` and `enterFight`, the HUD,
the character view, the link screens and `ItemPictures`. The window shows the last create-screen frame all along.
The same gap comes on a trip to another map (`ShowWorld` in the trip code, plan map-links).

## Plan

* A loading screen in the shared UI look (`src/render/ui_draw.h`, [ui.md](../../ui.md)): the screen ground, "Loading"
  and the map's name (indoor map name or region name), a progress bar under it.
* Draw it and swap once right after `CreateParty` returns (before `ShowWorld`), so the create screen is gone at
  once. Then redraw it as the load goes: `ShowWorld` reports progress (a callback or a count of the models to load
  and done), the bar moves per model loaded and per later step (sounds, fight, HUD). Pump SDL events while it draws,
  so the window does not go "not responding"; a quit request there ends the game cleanly.
* Same screen on a map trip (plan map-links), before `LoadWorld` / `ShowWorld` of the new map.
* Set `glViewport` to the window's pixel size each time it draws (the gap the bug draft
  [create-screen-resize](../create-screen-resize.bug.draft.sonet.md) names for loops before the game loop).
* Headless runs (`--shot`, scenarios) draw it too but must not change any existing shot or scenario result.
* Unit test: the progress fraction from steps done and total (0 at start, 1 at the end, never past 1).
* Scenario test: a `shot` of the loading screen is not needed if it cannot be timed; a unit test of its layout
  (bar inside the canvas, text centred) is enough.

## Play-test

* `bin/game --ui-skin wood-iron` (the default skin), make a party, press start: the loading screen with the village's name and a moving bar shows at once,
  then the village. No frozen create screen in between.
* Walk through a door or travel to another map: the same screen with that map's name.
* Resize the window while it loads (if the load is long enough to try): the screen fills the window.
