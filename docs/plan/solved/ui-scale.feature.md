# UI scale option: the party bar and the screens larger or smaller

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-18, size M, needs [main-menu](main-menu.feature.md) first.

## Idea

Split from plan [main-menu](main-menu.feature.md), whose Options listed a UI scale: left out there because every
UI part sizes itself to the window's height (the HUD's square canvas 100 high, the 160 x 100 screens on
`ui::visibleArea`), so a scale touches all of them at once.

## Plan

* `Settings::Display::uiScale` (percent, say 70 to 130, step 10) in `settings.ini` (`core/settings_ini.h`) and an
  Options row on the Graphics tab (an entry in `OPTIONS`, `rules/main_menu.cpp`; plan
  [graphics-options](graphics-options.feature.md) made the tabs).
* One place applies it: the HUD's canvas height (`beginSquareCanvas`, `ScreenContext::barPoint`, `barLayout`,
  `ui::screenArea`) and the screens' area (`visibleArea` callers): the canvas taller than 100 units shrinks the parts.
  Draws and hit tests must use the same mapping (`ScreenContext`), and the HUD parts placed from the canvas top (buffs,
  messages) stay at the top.
* Unit tests: `ui_layout_test` at each scale (parts on the canvas, a click on a part's centre hits it, the screens above
  the bar).

## Built

* 70% to 130% by 10, all in `core/ui_layout.*` (`setScale`, `hudCanvasH`, `hudCanvasW`, `visibleArea`, `pageArea`).
* Above 100% only the bar, its message line, the buffs and their info boxes grow: the screens fill the window's height
  at 100% already, and nothing may cover the bar, so they get what is left above it (88% at 130% on 16:9). On 4:3 the
  bar grows by about 6% only: it spans the window's width there.
* The main menu, the creation and the loading screen (no bar) are smaller below 100%, as at 100% above it.
* Fonts follow by themselves (baked at the pixel size drawn). The scenario's `click` is percent of the window: no canvas
  height in it.
* The view's darkening behind a talk or the travel prompt now fills the view and leaves the bar as it is (it was the
  160 x 100 canvas, which a small scale shows as a box).

## Play-test

* `bin/game --play tests/play/ui-scale.txt`: Escape, Options, UI scale (F talks, Z lights a torch: its
  buff at the top left).
* Options, UI scale 70%: the bar and the character's screen smaller, clicks still hit; 130%: the bar larger, the
  screens a little smaller above it. Restart: kept.

## Note (architecture review 2026-12-20)

The HUD's canvas height is a literal `100.f` in ~10 places (`screen.cpp`, `party_hud.cpp`, `ui_layout.cpp`,
`scenario.cpp`): replace them with one `ui::hudCanvasH()` reading the scale first. Check that font raster sizes
follow the canvas.
