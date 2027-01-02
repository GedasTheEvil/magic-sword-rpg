# Minimap zoom: a magnifying glass with + and -, for a party with cartography

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: a magnifying glass near the minimap with [+] and [-] keys to zoom out and zoom in again. Needs
cartography.

## Plan

Points marked (assumed) are the agent's reading, not the user's word.

* Place: a narrow column (about 4 wide) between the minimap and the sundial: the magnifying glass on top, a [+] tile, a
  [-] tile under it. New rects in `PartyBarLayout` (`src/core/ui_layout.*`), drawn in `PartyHud`, clicked in
  `Exploration` beside `layout.dial`; the free-look click guard near `layout.spellbook.contains` too.
* Trap: a wider group pushes the hired help above the bar at 16:9 (`hiredAbove`, `ui_layout_test.cpp`). Plan
  spellbook-button-wider moves the group right for it (`partyBar`); check the new width still leaves room.
* Keys, besides the clicks (assumed): `=`/`+` and keypad + zoom in, `-` and keypad - zoom out: `Action::MinimapIn`,
  `MinimapOut` in `src/game/key_actions.h`. All four are free today.
* Steps (assumed): 48 m across (today's, the closest and the start), 96 m, 192 m. The tile of a step that is not there is
  disabled. The step holds across maps, is not saved.
* Gate: `readsMaps(party)` (`rules/map_screen.h`), as the map screen. Without it (assumed) the glass and the tiles show
  disabled, their info box says "Needs cartography", the keys do nothing and the minimap is at 48 m.
* `MINIMAP_METRES` and `MINIMAP_CELLS` (`party_hud.cpp`) become the step's: more cells on the wider steps so roads stay
  visible (say 64 and 96), a new sample on a change of step (`MinimapView::fresh`).
* No free scouting (assumed): past the 48 m square, cells the party has not seen (`ExploredGrid::seenAt`) stay blank, and
  their decor dots.
* Far Sight's dots follow the full zoom (the user, 2026-12-31: the spell is useless today, it does not show far): monsters,
  corpses, traps and secret doors show across the whole shown square at every step, on blank unseen land too. The dots
  have no radius in code today, only the minimap's edge cuts them: add none.
* The step rules GL-free (`world/minimap.*` or `rules/`), with unit tests: steps and their ends, the gate, the blank unseen
  cells, a dot far off shown at the wide step. Layout test: no overlap at each aspect ratio and UI scale.
* The glass's picture: a new icon in `tools/blender/models/ui_icons.py`, rendered by `tools/ui_icons.py`.
* Docs: `design/maps.md` ("in its radius": now the shown square), ui.md (party bar), the Where is X row of the party bar, glossary if a term is new.

## Added

* The user, 2027-01-02: a click on the minimap itself opens the map screen, as M (its info box: "Map (M)").

## Play-test

* A click on the minimap: the map screen, as with M (the world map without cartography).
* A party with cartography: [-] (click and key) shows more land, [+] brings it back; land not yet seen is blank.
* A party without it: the buttons are disabled, the right button on them says why.
* With Far Sight on, zoomed out: the dots of monsters far off show, on land not yet seen too.
