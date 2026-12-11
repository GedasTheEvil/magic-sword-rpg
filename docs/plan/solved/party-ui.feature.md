# The party bar, portraits and the RPG look of the UI

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs [party-stats](party-stats.feature.md) first.

## Idea

The game has no HUD yet. This plan gives it the MM-like screen on a full 3D view: one framed party bar across the
bottom with four portraits (health and mana bars, the worst condition), the selected character, a message line, a
compass and a minimap, and a spellbook button. `src/render/ui_draw` has the parts from dungeon-crawl with its Egyptian
palette; the RPG gets its own palette and frames ([ui.md](../../ui.md)).

## Decisions

From a refine with the user (2026-12-11), also in [design.md](../../design.md#ui):

* **Layout: full 3D, a bottom bar.** The 3D view fills the window; the party bar is a framed band across the bottom
  over it, never a frame around the view. The compass and the minimap sit in the bar's right end. On wide windows the
  bar keeps its parts together (the portraits do not stretch), the frame fills the rest.
* **Style: birch bark and linen.** Light birch-bark panels, linen-white fields, folk ornament bands (Baltic woven
  patterns) in red and white as trim, dark brown text. The Egyptian palette and frames go; the parts (panel, tile,
  text, tooltip) stay.
* **Portraits: placeholders.** A class-coloured silhouette with the character's initial, per class (sex may change the
  silhouette). Real ones are plan [portraits](../portraits.feature.draft.opus.md).
* **Condition: tint, icon, tooltip.** The worst condition tints the portrait with its `conditions.tsv` colour and shows
  a small icon (none for good). Hover a portrait: the name, class, health x/y, mana x/y and every condition set.
  Health and mana are two vertical or horizontal bars by the portrait (the implementer's choice), mana hidden for a
  class without casting.
* **Selected character.** Keys 1 to 4 or a click on a portrait select one; a highlight frame shows it. It is the one
  who acts (later: casts, opens the inventory, plan inventory-screen). A selected character who becomes unconscious
  or worse passes the selection to the next able one.
* **Message line.** One line of text above the bar for events ("Can't go there", a pickup); a new message replaces
  the old, it fades after a few seconds. A `ui::message(text)` (or a game-side queue) any system can call.
* **Compass.** A strip at the bar's right end: the facing in degrees as N, E, S, W and ticks, scrolling as the party
  turns.
* **Minimap: north-up, a party arrow.** A square of the region around the party (fixed scale, a few dozen metres
  across), north up; the party is an arrow that turns. Terrain colours by surface (grass, road, water, ...), trees and
  decor as dots, living monsters as red dots. Indoors: the floor cells the same way.
* **Spellbook: a button only.** A button on the bar (and key C) opens an empty framed screen titled with the selected
  character's name ("No spells yet" for now); Escape closes it. The spells come with the magic plan (design.md open
  question 1).

## Plan

* The layout as a pure function (`src/core/ui_layout` or a new GL-free `src/ui`): the bar, the four portrait rects,
  the bars in them, the compass, the minimap, the spellbook button, the message line; hit tests for click and hover.
  Tested at 4:3, 16:9 and 21:9, and at a small window (nothing overlaps, nothing off screen).
* The selection, the message timer and the minimap's sampling (region cell to colour) GL-free and unit-tested.
* Our own palette and frame style in `ui_draw` (birch bark, linen, ornament band); the Egyptian one goes, and the
  dungeon-crawl names (`ui::GOLD`, `ui::LAPIS`) with it. [ui.md](../../ui.md) describes the new palette.
* Draw it in the game loop over the 3D view; the fixed camera mode's pointer clicks portraits and the button.

## Play-test

* `bin/game --no-sound`: the birch-bark bar at the bottom: four placeholder portraits with health and mana bars, the
  spellbook button, the compass over the minimap on the right; the region's name on the message line fades. Resize
  the window (4:3, wide, narrow): nothing overlaps, a narrow window shrinks the bar.
* Press 1 to 4: the red highlight moves. Tab (the fixed camera mode), hover a portrait: the tooltip with name, class,
  health, mana, condition; click a portrait: it is selected.
* Turn around: the compass scrolls, the minimap arrow turns, the map stays north-up (trees as green dots, monsters red).
* Press C (or click the button): "<name>'s spellbook", "No spells yet"; Escape closes it (a second Escape quits).
* `bin/game --no-sound --map content/maps/test-dungeon`: the minimap shows the dungeon's floors.
* `bin/game --no-sound --ui-skin birch`: the alternative look (birch bark, the ornament band); compare with wood-iron.

## Implementation notes

* GL-free: the layout, hit tests, compass marks, the message line (`core/ui_layout`), selection (`canAct`,
  `selectMember`, `keepSelection` in `rules/character`), the minimap's tones (`world/minimap`); unit-tested
  (`ui_layout_test`, `party_test`, `minimap_test`). Drawing: `game/party_hud`.
* "Unconscious or worse" is by severity (unconscious, stoned, dead); paralysed still acts.
* The screen tabs' drawing (Egyptian icons and names) went with the palette; their layout stays in ui_layout.
* Messages today: the map's name at the start, a hard fall, selecting someone who cannot act.
* The user's word mid-implementation (2026-12-11): the UI text in DejaVu (TrueType) instead of parchment, and the UI
  elements as textures, repaintable without a rebuild: `media/textures/ui/` (bark, linen, ornament, spellbook,
  conditions) and `media/textures/portraits/` (placeholders per class and sex), first painted by `tools/textures/ui.py`.
* Then (the user): a dark wood and iron alternative to compare: skins as `media/textures/ui/<skin>/` (`panel`, `field`,
  `band`, `spellbook`), `--ui-skin wood-iron`; a missing picture falls back to birch. The user's pick at the play-test:
  wood-iron the default for now (`ui::DEFAULT_SKIN`); birch stays as the base set (`ui::BASE_SKIN`).
