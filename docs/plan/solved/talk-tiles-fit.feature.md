# Talk tiles that fit: wide tiles and paging

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

Grilled with the user (2026-12-20), split from [talk-tile-icons](../talk-tile-icons.feature.draft.opus.md). A talk's
tiles (building screen `ui::buildingLayout`, walker talk box `ui::talkBoxLayout`, `src/core/dialog_layout.cpp`) are
22 x 7 slots, four a row, text centred. Longer titles that talk-tile-icons brings ("Train to level 3 for 100", "1855
XP needed for level 4", "Join the Guild of Fire for 50", each with an icon) do not fit one slot, and a person with many
topics, quests and Learn tiles overflows the rows.

## Plan

* **Wide tiles**: the layout measures each title (the small font, plus the icon well's width when the tile has an
  icon, see talk-tile-icons; reserve it already as a parameter). A title that does not fit one slot takes two slots of
  its row (2 x `DIALOG_TILE_W` + `DIALOG_TILE_GAP`); if the row has one slot left, it goes to the next row. Short
  tiles stay one slot. Order unchanged (topics, quests, Learn, Train, Trade, Food, Leave).
* **At most 2 rows**. When the tiles need more: **Leave stays fixed** as the last slot of row 2, the slot before it
  is **"More (1/2)"** (page / pages); a click on it shows the next page, wrapping from the last to the first.
* **Mouse wheel** over the tile area pages too. No scroll bar, no half rows. No keys (tiles have none today).
* **The page stays** while tiles on it are taken (a quest step, a topic): only reopening the talk or picking another
  person starts at page 1. A tile set that changes after a click (a quest done, a Learn taken) keeps the page if it
  still exists, else the last page.
* Layout rules GL-free in `core/dialog_layout.*` (measure via a width callback, as the rest passes fonts in): unit
  tests for one/two-slot packing, wrap to the next row, the page count, Leave fixed, More's place, the page kept.
* Shop page tiles (`shopLayout`, two a row) unchanged.
* Scenario: a person with many tiles (a test talk file, or `give`/`quest` setup on an existing one) paged with
  `click` on More and the wheel, `shot` each page; a field for the shown tiles if `expect` lacks one
  ([testing.md](../../testing.md#scenario-tests)).
* docs/ui.md (talk tiles: wide, paging), design.md's dialog paragraph, glossary row "talk option" (More tile).

## Play-test

* Talk to a person with few short tiles: same look as before.
* A long tile title takes two slots; one that would not fit the row's end goes to the next row.
* A person with more tiles than 2 rows: "More (1/2)" before Leave; click and wheel page through, wrapping; taking a
  topic on page 2 stays on page 2.
* The walker talk box pages the same.
