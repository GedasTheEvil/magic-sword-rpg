# HUD: food and gold counts above the sundial

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-15, size S, needs [calendar](calendar.feature.md) first.

## Idea

From the user (2026-12-15): the party bar shows the party's food and gold at all times, each an icon and a number,
above the sundial (plan calendar puts the sundial next to the minimap).

## Plan

* Two lines in the bar's right end, above the sundial: food (icon: an apple and a piece of meat) and its count
  (`Party::food`, plan calendar), gold (icon: a few coins) and its count (`Party::gold`, the purse). The number right
  of the icon, the [ui.md](../../ui.md) fonts and colours; large counts fit (gold up to 6 digits).
* Icons drawn by `tools/textures/ui.py` (a new `--only hud` part, as `conditions.png`: a small RGBA sheet, two
  cells, `media/textures/ui/hud_icons.png`), shared by all skins.
* If the bar's right end has no room above the sundial at the smallest window, the sundial and the two counts share
  the column (counts above, sundial below, both smaller); the minimap keeps its size.
* Updates as the counts change (loot, rest, a purchase); no animation needed.
* A right-click on either shows a one-line info box ("Food: 12 meals", "Gold: 340"), as the portraits' info box.
* Unit tests: the layout rect of the two counts sits above the sundial and inside the bar at the smallest and a large
  window; the text of a count.

## Play-test

* `bin/game --play tests/play/hud-food-gold.txt` (party with food and gold, a monster near): the counts show above
  the sundial. Kill the monster, take its gold: the gold count goes up. Rest (R): the food count goes down.
  Right-click a count: its info box.
