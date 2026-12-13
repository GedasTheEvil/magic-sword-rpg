# UI screens

Every screen shares one look, drawn by `src/render/ui_draw.h` (namespace `ui`): framed panels, tiles, ornament bands,
two-pass text, info boxes (on a right-click), in the RPG's own palette (plan [party-ui](plan/solved/party-ui.feature.md), [design.md](design.md#ui)):

* **Panels** (`ui::panelFill`, `ui::panel`): the skin's ground (below: dark oak by default, birch bark in `birch`);
  a **wood** frame (`WOOD`, `WOOD_LIGHT`) and red-and-white corner studs. `BARK`, `BARK_SHADE`, `BARK_MARK`: birch's
  colours, for drawn parts.
* **Linen** (`ui::field`; `LINEN`, `LINEN_SHADE`, `LINEN_HOVER`): fields, tiles, info boxes, the message line.
* **Bands** (`ornamentBand`): the trim along the bar's top and under a screen's title: the skin's band (iron with
  rivets by default; birch's Baltic woven pattern, `ORNAMENT_RED` and `ORNAMENT_WHITE`). A primary tile is red (`TileStyle::Red`).
* **Text**: dark brown `INK` (`INK_DIM` secondary, `INK_RED`, `INK_GREEN` a number above its base) in DejaVu Sans Condensed Bold, TrueType
  (`media/fonts/`, `ui::DEJAVU_FONT`), for titles too.
* **Pictures, not code**: a skin is a directory `media/textures/ui/<skin>/` with `panel.png` (the bar's and the
  screens' ground, `ui::PANEL_TILE` canvas units a side), `field.png` (tiles, info boxes, labels: dark text goes on it;
  `FIELD_TILE`), `band.png` (the trim, its height the band's) and `spellbook.png` (the button's icon). Skins: `wood-iron`
  (the default: dark oak, an iron band with rivets; birch's linen) and `birch` (bark, linen, the ornament band; the
  complete set, `ui::BASE_SKIN`);
  `bin/game --ui-skin NAME`, a picture a skin lacks is birch's. Shared by all: `ui/conditions.png` (one icon a cell,
  `CONDITION_NAMES`' order). `tools/textures/ui.py` painted the first ones; repaint them in any editor, the game shows
  them at its next start without a rebuild (the script again only to start one over: `--skin wood-iron --only band`).
  Text never goes straight on a panel: on a field, so it reads on every skin.
* **Portraits** (plan [portraits](plan/solved/portraits.feature.md)): `media/textures/portraits/<n>/<expression>.png`,
  192 x 192, n `Character::portrait` (0 to 7), the expressions `EXPRESSION_NAMES` (`src/rules/portrait.h`, the face
  rule; `src/game/portrait_pictures.*` loads them). `python3 tools/portraits.py --sheet tmp/portraits.png` renders them
  all anew in Blender (the paper doll's figures, `tools/blender/models/portrait_bust.py`, about 15 minutes) and
  finishes them, with a contact sheet (`--only 3 --no-write`: one, not written; `--no-render`: the last renders
  again); its `FACES` (the looks) and the bust script's `LOOKS` (the expressions) are the faces. The bar shows them without a tint; the character's screen has its face left of the title.
* The bars: `healthColour` (green, yellow, red as it drops), `MANA`.

The party bar (`src/game/party_hud.*`, layout `ui::partyBar`) is a HUD on the square canvas; the spellbook screen
(`ui::SPELLBOOK_PAGE`) a 160 x 100 one, above the bar.
The character's screen (plan [inventory-screen](plan/solved/inventory-screen.feature.md); `src/game/character_view.*`) is
a 160 x 100 one above the bar too, drawn after it, MM7's layout: the inventory grid left (a linen field, the item
pictures `media/textures/inventory/` at their cells; an unidentified item has a small linen box with a red `?` at its
picture's top right, plan unidentified-items), the buttons under it (tiles: Stats, Skills, Inventory red as the page
shown, Exit), the paper doll's panel right (MM6's: the rendered room, the portrait's figure, the worn items drawn on
it, the name on a linen label at its top; the frame green or red while a dragged item would go on or be refused).
The doll's picture is `DOLL_PICTURE_W` x `DOLL_PICTURE_H` pixels at the grid's scale (64 a cell), so an item is as
large on the doll as in the grid. The Stats button swaps the grid for the Stats page (plan character-stats-page, `CharacterView::stats`): a linen header (name and class, skill points) and two columns of three linen panels, a row a number, current / base with `INK_GREEN` above the base and `INK_RED` below; I opens the screen on the page last shown. The bar stays undimmed: its portraits take dropped items. Its layout, layers, hit
tests and drops live in the rules library (`src/rules/character_screen.h`, tested by
`tests/unit/character_screen_test.cpp`), not in `ui_layout.h`.

The party creation screen (plan [party-create](plan/solved/party-create.feature.md); `src/game/party_create_view.*`)
is a 160 x 100 one over a black window, before the game: four cards (portrait with its arrows, the name's field, class
and sex) above the shown character's field (class and sex, health and mana, the refusal in red, Accept red once the
party follows the rule, Reset; the attributes with - and +; the class's skills and the pick tiles, red when picked). Its
state, layout and clicks are GL-free (`src/rules/party_create.h`, `tests/unit/party_create_test.cpp`).

The layout without GL is `src/core/ui_layout.h`: the canvas (`ui::CANVAS_W` x `ui::CANVAS_H`, 160 x 100, y up),
`Rect`, `visibleArea`, `toCanvas` / `toWindow`, the info box hold (`InfoHold`), the status box, the health trail, the party bar,
the compass marks and the message line. `tests/unit/ui_layout_test.cpp` checks them at 4:3, 16:9 and 21:9.

Rules carried over from dungeon-crawl's `docs/ui.md` (read it for the details of a part before porting a screen):

* A screen draws on the 160 x 100 canvas (`ui::beginCanvas` over `ui::visibleArea`); a HUD on a square canvas 100
  high whose width follows the window (`ui::beginSquareCanvas`).
* A new screen reuses the parts (panel, tile, text, info box) instead of drawing its own.
* Its layout (rects, hit tests) is a pure function in the GL-free code, tested at several aspect ratios.
