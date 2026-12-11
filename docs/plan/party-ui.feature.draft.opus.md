# The party bar, portraits and the RPG look of the UI

Status: draft 2026-12-11, size L, needs [data-tables](data-tables.feature.draft.opus.md) first.

## Idea

The MM6-8 screen: the 3D view framed by the UI, the party bar at the bottom with four portraits (health and mana
bars, a condition), a message line, a compass and the minimap. `src/render/ui_draw` has the parts from dungeon-crawl
with its Egyptian palette; the RPG gets its own palette and frames ([ui.md](../ui.md)).

## Plan

* The layout as a pure function (`src/core/ui_layout` or a new `src/ui` GL-free part), tested at 4:3, 16:9 and 21:9.
* Portraits: rendered from the character models first (the model viewer's `--shot`), later painted ones.
* Our own palette and frame style in `ui_draw`; the Egyptian one goes.

## Play-test

* `bin/game`: the party bar shows four portraits with health and mana; resize the window: nothing overlaps.
