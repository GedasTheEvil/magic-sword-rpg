# Party creation screen ignores a window resize: drawing stuck bottom-left, hover wrong

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-14, size S, needs nothing first.

## Repro

1. `bin/game` (windowed), the party creation screen shows.
2. Resize the window (drag its edge bigger, or maximize).
3. Move the mouse over the cards, fields and buttons.

## Expected

The screen fills the window as the in-game screens do (the 160 x 100 canvas over `ui::visibleArea`, letterboxed), and
the hover highlight follows the pointer.

## Actual

The drawing keeps its old size in the bottom-left corner of the window. Hover and clicks hit the wrong parts: the
pointer is mapped to the canvas over the whole new window, the picture is not.

## Likely cause

`CreateParty` (`src/game/main.cpp`) never sets `glViewport`; the in-game loop does each frame (`glViewport(0, 0, w,
h)` before `ui::screenGround`). So the viewport stays at the window's startup size. Fix: `glViewport(0, 0, w, h)`
(and a clear) each frame after `window.pixelSize(w, h)`, before `view.draw`. Check any other loop that draws before
the game loop (loading screen, the coming main menu: plan main-menu) for the same gap.

Also check HiDPI: `canvasPoint` maps the pointer with `SDL_GetWindowSize` (logical points), the draw uses
`window.pixelSize` (pixels). Both go through `visibleArea` with their own size, so they agree; keep it that way.

## Fixed when

* A test that names the plan fails before the fix and passes after it: a scenario on the creation screen that resizes
  the window (add a `resize W H` scenario command if none exists), then a `shot` shows the screen filling the window,
  and a hover/click on a card lands on that card.

## Play-test

* `bin/game`, resize the creation window (bigger, smaller, maximized): the screen fills it, hover and clicks hit
  what is under the pointer.
