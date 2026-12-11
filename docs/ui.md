# UI screens

Every screen shares one look, drawn by `src/render/ui_draw.h` (namespace `ui`): framed panels, tiles, ornament bands,
two-pass text, tooltips, in the RPG's own palette (plan [party-ui](plan/party-ui.feature.md), [design.md](design.md#ui)):

* **Birch bark** (`ui::BARK`, `BARK_SHADE`, the dark lenticel marks `BARK_MARK`): panels and the party bar (`ui::bark`,
  `ui::panel`); a **wood** frame (`WOOD`, `WOOD_LIGHT`) and red-and-white corner studs.
* **Linen** (`LINEN`, `LINEN_SHADE`, `LINEN_HOVER`): fields, tiles, tooltips, the message line.
* **Ornament bands** (`ornamentBand`): Baltic woven patterns, `ORNAMENT_RED` ground, `ORNAMENT_WHITE` diamonds; the
  trim along the bar's top and under a screen's title. A primary tile is red (`TileStyle::Red`).
* **Text**: dark brown `INK` (`INK_DIM` secondary, `INK_RED`) in DejaVu Sans Condensed Bold, TrueType
  (`media/fonts/`, `ui::DEJAVU_FONT`), for titles too.
* **Pictures, not code**: a skin is a directory `media/textures/ui/<skin>/` with `panel.png` (the bar's and the
  screens' ground, `ui::PANEL_TILE` canvas units a side), `field.png` (tiles, tooltips, labels: dark text goes on it;
  `FIELD_TILE`), `band.png` (the trim, its height the band's) and `spellbook.png` (the button's icon). Skins: `birch`
  (the default: bark, linen, the ornament band) and `wood-iron` (dark oak, an iron band with rivets; birch's linen);
  `bin/game --ui-skin NAME`, a picture a skin lacks is birch's. Shared by all: `ui/conditions.png` (one icon a cell,
  `CONDITION_NAMES`' order) and the placeholder portraits (`media/textures/portraits/<portrait id>.png`,
  party_default.tsv's ids). `tools/textures/ui.py` painted the first ones; repaint them in any editor, the game shows
  them at its next start without a rebuild (the script again only to start one over: `--skin wood-iron --only band`).
  Text never goes straight on a panel: on a field, so it reads on every skin.
* The bars: `healthColour` (green, yellow, red as it drops), `MANA`.

The party bar (`src/game/party_hud.*`, layout `ui::partyBar`) is a HUD on the square canvas; the spellbook screen
(`ui::SPELLBOOK_PAGE`) a 160 x 100 one, above the bar.

The layout without GL is `src/core/ui_layout.h`: the canvas (`ui::CANVAS_W` x `ui::CANVAS_H`, 160 x 100, y up),
`Rect`, `visibleArea`, `toCanvas` / `toWindow`, the tooltip timer, the status box, the health trail, the party bar,
the compass marks and the message line. `tests/unit/ui_layout_test.cpp` checks them at 4:3, 16:9 and 21:9.

Rules carried over from dungeon-crawl's `docs/ui.md` (read it for the details of a part before porting a screen):

* A screen draws on the 160 x 100 canvas (`ui::beginCanvas` over `ui::visibleArea`); a HUD on a square canvas 100
  high whose width follows the window (`ui::beginSquareCanvas`).
* A new screen reuses the parts (panel, tile, text, tooltip) instead of drawing its own.
* Its layout (rects, hit tests) is a pure function in the GL-free code, tested at several aspect ratios.
