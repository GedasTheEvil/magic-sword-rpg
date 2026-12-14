# The character and spellbook screens fill the window above the bar, no 3D view around them

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs nothing first.

## Idea

From the user (2026-12-14): the inventory, Stats and Skills pages (and every other screen) show as a window inside the
game view: the sky and grass show around the frame and the message line floats over the ground
(`tests/out/dark-character-screen/inventory.png`). MM6-8 never show the world behind a screen: the screen takes all of
the view, only the portraits (the party bar) stay. No window.

## Plan

* A screen covers the whole window above the party bar: no 3D view visible at any aspect ratio (4:3, 16:9, 21:9).
  The 3D view is not drawn while one is open (frees the frame time too); the world's clock keeps its current rule.
* Screens: the character screen (Inventory, Stats, Skills, later Awards), the spellbook, the building screen
  (`LinkScreens`' dialog page) if it is a window today. Small prompts (travel prompt, info boxes, the right-click
  info) stay boxes over the view.
* Layout: the screen's frame (iron, rivets) runs to the window's edges and the bar's top; the 160 x 100 content stays
  centred at its scale, the space left and right (wide windows) filled with the screen's ground (the dark wood /
  `PANEL_TILE`), never stretched content (the user, 2026-12-14). The message line: inside the screen's area at the bottom, or on the bar's top edge; never over a world.
* GL-free: the screen's rect (`ui::screenArea` or similar: the window minus the bar) in `src/core/ui_layout.h`,
  tested at 4:3, 16:9 and 21:9 in `ui_layout_test.cpp`; `character_screen.h`'s hit tests follow it.
* docs: design.md UI ("opens it over the 3D view" → fills the view; done with this draft), ui.md's character screen
  and spellbook lines.
* Scenario: open the inventory at 16:9 and 21:9, `shot`; no sky or ground pixels at the edges (an `expect` on a corner
  pixel's colour if the runner has one, else the shot).

## Play-test

* `bin/game --play tests/play/full-screen-screens.txt`, press I: the screen fills everything above the portraits, no
  sky or grass anywhere; the message line sits on the screen's wood. Stats, Skills, the spellbook (C) the same.
* Resize the window wide and narrow: still no world; the content stays its size, centred, wood around it.
* Walk to a building's door (the elder's) and press F: its screen fills the view too.

## Done

* `ui::screenArea` (`src/core/ui_layout.h`, tested at 4:3, 16:9, 21:9, tall), `ui::screenGround` (`ui_draw.h`);
  main skips the 3D view while the character's screen, the spellbook or a building's screen is open.
* The screens dropped their dim and their own page frame; the travel prompt stays a box over the view.
* The message line: the bar still draws it, now on the screen's ground (between the content and the bar).
* Scenarios: `full-screen-screens` (16:9), `-wide` (21:9), `-tall` (4:3), `-building` (shots).
