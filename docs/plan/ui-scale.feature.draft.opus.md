# UI scale option: the party bar and the screens larger or smaller

Status: draft 2026-12-18, size M, needs [main-menu](solved/main-menu.feature.md) first.

## Idea

Split from plan [main-menu](solved/main-menu.feature.md), whose Options listed a UI scale: left out there because every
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

## Play-test

* Options, UI scale 70%: the bar and the character's screen smaller, clicks still hit; 130%: larger. Restart: kept.

## Note (architecture review 2026-12-20)

The HUD's canvas height is a literal `100.f` in ~10 places (`screen.cpp`, `party_hud.cpp`, `ui_layout.cpp`,
`scenario.cpp`): replace them with one `ui::hudCanvasH()` reading the scale first. Check that font raster sizes
follow the canvas.
