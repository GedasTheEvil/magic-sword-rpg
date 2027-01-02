# UI screens

Every screen shares one look, drawn by `src/render/ui_draw.h` (namespace `ui`): framed panels, tiles, ornament bands,
two-pass text, info boxes (on a right-click), in the RPG's own palette (plan [party-ui](plan/solved/party-ui.feature.md), [design/screens.md](design/screens.md)):

The default look (`wood-iron`; the user, 2026-12-13, plan dark-character-screen): **granite, dark wood and iron**:
dark oak panels framed in iron with rivets, dark stained wood fields with light text, granite blocks for the buttons
(red granite the primary one), granite setts for the inventory grid, the iron band.

* **Panels** (`ui::panelFill`, `ui::panel`): the skin's ground (below: dark oak by default, birch bark in `birch`);
  wood-iron's frame an iron strip (`IRON_DARK`, `IRON`) with rivets at the corners and along the edges
  (`palette().ironFrames`); birch's a **wood** frame (`WOOD`, `WOOD_LIGHT`) and red-and-white corner studs. `BARK`, `BARK_SHADE`, `BARK_MARK`: birch's
  colours, for drawn parts.
* **Fields** (`ui::field`): tiles, info boxes, labels, the message line, the Stats page's panels: the skin's
  `field.png` (birch's linen; wood-iron's dark stained wood, plan dark-character-screen). What goes on a field comes
  from the skin's **palette** (`ui::palette()`, `ui::Palette`; `paletteOf(skin)`): its inks, the hover mark
  (`ui::hoverFill`), the lines, an info box's rim. Birch's: dark brown on linen (`INK`, `LINEN_HOVER`, ...); wood-iron's
  (`DARK_WOOD_PALETTE`): light bone text. `tests/unit/ui_palette_test.cpp` checks every ink's contrast on its skin's
  field as painted: repaint a field, run `make unit`. `LINEN` stays for marks that must be light on every skin (the
  unidentified item's `?` box) and text on a red tile.
* **Bands** (`ornamentBand`): the trim along the bar's top and under a screen's title: the skin's band (iron with
  rivets by default; birch's Baltic woven pattern, `ORNAMENT_RED` and `ORNAMENT_WHITE`). A primary tile is red (`TileStyle::Red`).
* **Text**: the palette's `ink` (`inkDim` secondary, `inkRed`, `inkGreen` a number above its base, `inkOrange` a skill's rank after a promotion) in DejaVu Sans Condensed Bold, TrueType
  (`media/fonts/`, `ui::DEJAVU_FONT`), for titles too.
* **Pictures, not code**: a skin is a directory `media/textures/ui/<skin>/` with `panel.png` (the bar's and the
  screens' ground, `ui::PANEL_TILE` canvas units a side), `field.png` (tiles, info boxes, labels: dark text goes on it;
  `FIELD_TILE`), `band.png` (the trim, its height the band's), `chest.png` (an open chest's inside) and, optional,
  `grid.png` (the inventory grid, one picture, 64 px a cell; without it the field with lines), `stone.png` and
  `stone-red.png` (optional: the tiles cut as granite blocks with chamfered edges, `STONE_TILE`; without them the
  tiles are the field, the red one painted). Skins: `wood-iron`
  (the default: dark oak, dark stained wood fields, granite setts for the grid, an iron band with rivets) and `birch` (bark, linen, the ornament band; the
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

The party bar (`src/game/party_hud.*`, layout `ui::partyBar`) is a HUD on the square canvas; beside the
spellbook button the notes' (`PartyHud::barButton` draws both); right of the minimap a
narrow column: the magnifying glass, [+], [-] (plan minimap-zoom), disabled without cartography and where no step is left; the spellbook screen
(`ui::SPELLBOOK_PAGE`) a 160 x 100 one, above the bar.
The spellbook (plan magic-normal-spells, design.md Magic; `rules/spellbook_page.*` its layout,
`game/spellbook_view.*`): no ui parts but its two buttons; MM6's book: the parchment `media/textures/spells/book/book.png`
(binding left), a 3 x 4 grid with the school's framed picture (`school_<school>.png`) first and the spells' square
pictures (`<icon>.png`, grey at 0.75 unless hovered: a grey copy made at load) with their names in the small font in
dark ink; bookmarks (the school picture's middle) off its right edge. All of it painted by
`tools/textures/spells.py`. The buffs' icons (the spells' icons) sit at the view's top left (the party's) and
along a portrait's top (a character's).
**The party bar is never covered** (user 2026-12-15): no screen, box, tile or text reaches over it or its message
line; only the main menu and the party's creation hide it. On the 160 x 100 canvas every part stays above
`ui::SCREEN_BOTTOM` (unit tests: links_test, ui_layout_test).
**Full screens** (plan [full-screen-screens](plan/solved/full-screen-screens.feature.md)): the character's screen, the spellbook and a building's screen
take the whole window above the bar, MM's way: the 3D view is not drawn while one is open, `ui::screenGround` paints a
panel (frame and rivets at the window's edges and the bar's top) over `ui::screenArea` before the bar, the bar's
message line goes on it, and the screen's 160 x 100 content draws centred on it at its scale, without a frame of its
own (wide or tall windows: more ground, never stretched content). A screen can paint its own ground (`Screen::drawGround`):
a building's is the picture of its inside and the action bar, below. Small prompts (the travel prompt, info boxes) stay
boxes over the view.
The character's screen (plan [inventory-screen](plan/solved/inventory-screen.feature.md); `src/game/character_view.*`) is
a 160 x 100 one on the full screen's ground, drawn after the bar, MM7's layout: the inventory grid left (the skin's `grid.png`, wood-iron's granite setts, a stone a cell; else its field with lines; the item
pictures `media/textures/inventory/` at their cells; an unidentified item has a small linen box with a red `?` at its
picture's top right, plan unidentified-items), the buttons under it (tiles: Stats, Skills, Inventory red as the page
shown, Exit), the paper doll's panel right (MM6's: the rendered room, the portrait's figure, the worn items drawn on
it, the name on a field label at its top; the frame green or red while a dragged item would go on or be refused).
The doll's picture is `DOLL_PICTURE_W` x `DOLL_PICTURE_H` pixels at the grid's scale (64 a cell), so an item is as
large on the doll as in the grid. The Stats button swaps the grid for the Stats page (plan character-stats-page, `CharacterView::stats`): a field header (name and class, skill points) and two columns of three field panels, a row a number, current / base with `INK_GREEN` above the base and `INK_RED` below; I opens the screen on the page last shown. The Skills button swaps it for the Skills page (plan character-skills-page, `CharacterView::skills`): the same header (`pageHeader`), two field panels of group headings (`inkDim`, a rule under each) and skill rows, the rank in `inkDim`, a row the points can raise in `inkGreen`; lines shrink (and take the small font) when many skills are known. The Awards button (or A) swaps it for the Awards page (plan awards-page, `CharacterView::awards`): the header (`pageHeader` without skill points), one field panel of lines, a heading per kind (`inkDim`, a rule under it) and the award rows, scrolled by the wheel (a `^` / `v` mark at the panel's right edge when there is more); empty: "No awards yet". The bar stays undimmed: its portraits take dropped items. Its layout, layers, hit
tests and drops live in the rules library (`src/rules/character_screen.h`, tested by
`tests/unit/character_screen_test.cpp`), not in `ui_layout.h`.

An open chest (plan [chest-screen](plan/solved/chest-screen.feature.md); `src/game/chest_view.*`, layout and what a click, a drag and Space do
`src/rules/chest_screen.h`, tests `tests/unit/chest_screen_test.cpp`): a 160 x 100 one on the full screen's ground: the
skin's `chest.png` (`ui::chestPicture`, 1040 x 736, 64 px a cell: the box from above, its lid open behind, the grid on its
floor), right of it Exit under a label with what Space does. The items, the cells one on the pointer would take and the one on the pointer are drawn by
`src/game/item_grid_view.*`, shared with the character's screen. The floor stays a middling brown on every skin: the darkest items (oils,
crossbows, the black iron) must stand out on it, and the pale ones too. The gold's pictures:
`media/textures/inventory/misc/gold_{few,heap,hoard}.png`, `python3 tools/ui_icons.py gold_few gold_heap gold_hoard`.

The notes (plan party-notes; `src/game/notes_view.*`, lines and layout `src/rules/notes_screen.h`, tests `tests/unit/notes_test.cpp`) are a 160 x 100
one on the full screen's ground: the title on a field label, three tab tiles (the open one red), Close; under them one field panel of lines, headings in
`inkDim` over a rule, scrolled by the wheel. Its lines and the Awards page's wrap and scroll by `src/rules/text_lines.h`, `ui::scrollMarks`.

The map screen (plans [map-screen](plan/solved/map-screen.feature.md), [cartography](plan/solved/cartography.feature.md); `src/game/map_view.*`,
layout and rules `src/rules/map_screen.h`, tests `tests/unit/map_screen_test.cpp`) is a 160 x 100 one on the full
screen's ground: the map's square left, painted parchment (the minimap's tones, `toneColour`, faded towards the
parchment; unseen cells and no ground blank), the doors seen as dark diamonds, a region's exits seen named at their edge
("to ..."), the party's arrow (`drawPartyArrow`, the minimap's); right the map's name on a field label over the band,
the World map tile and Close (red). The world map (plan [world-map](plan/solved/world-map.feature.md), `worldMapLayout`): the
picture `media/textures/ui/world_map.png` (2016 x 1008, 2:1) whole above the party bar, right of it one red tile, Back
(to the area's page) or Close (a party without a map reader, which M brings straight here); nothing on the picture is
clickable. `python3 tools/textures/world_map.py` draws it anew: the script is its source, a place a row of `PLACES`; it
stops when names or pictures overlap.

The party creation screen (plan [party-create](plan/solved/party-create.feature.md); `src/game/party_create_view.*`)
is a 160 x 100 one over a black window, before the game: four cards (portrait with its arrows, the name's field, class
and sex) above the shown character's field (class and the sex tile, read-only: the portrait's; health and mana, the refusal in red, Accept red once the
party follows the rule, Reset; the attributes with - and +; the class's skills and the pick tiles, red when picked). Its
state, layout and clicks are GL-free (`src/rules/party_create.h`, `tests/unit/party_create_test.cpp`).

The main menu (plan [main-menu](plan/solved/main-menu.feature.md); `src/game/main_menu_view.*`, state and layout
`src/rules/main_menu.h`, tests `tests/unit/main_menu_test.cpp`) is a 160 x 100 screen over the whole window, the party
bar hidden: at the title over the still `media/textures/ui/title.png` (16:9, cut to cover any window, dimmed a little;
`tools/textures/title.sh` shoots it anew), in the game over the paused view darkened. Main page: the game's name on a
field label between two bands, a panel with a column of tiles (the focused one red granite, `TileStyle::Disabled` for
the greyed ones). Options: a panel, its title on a label, a row of tab tiles (the open one red; plan graphics-options), a row per option of the tab (a field label, `<` and `>` tiles round the
value's field; the focused row framed red), Apply and Back tiles. The question: a panel, the question and its
consequence on a field, Yes and No. Credits (plan credits; text `content/credits.txt`, parsed by
`src/rules/credits_text.*`): a panel, its title on a label, one field of `CREDITS_SHOWN` rows (a heading over a rule; a
lone text centred; name, author, licence in columns), `^` / `v` when there is more, a Back tile. The keyboard focus and the pointer's hover are one (`MainMenu::focus`).

The FPS overlay (plan perf-tools; `src/game/fps_overlay.*`, texts and layout `src/core/perf_stats.h`) is a field in the
view's top right corner (over a building's screen the top left: its name is right) on the HUD's square canvas (so it follows the UI scale), over every screen: two lines, or (not over
the main menu) a table of the frame's passes, the costliest in `inkRed`. The Options page's Graphics tab is full with its row (7).

The monster info box (plan [monster-info](plan/solved/monster-info.feature.md); `src/game/monster_info_view.*`,
layout `ui::monsterInfoLayout`, text `src/rules/monster_info.h`) is a box over the view while the right button is held
on a monster: the name on a field label, the health bar (`healthColour`), the model drawn live in a dark square (its
own viewport, perspective and light, the model viewer's), the effects, numbers and resistances on fields. The month's
bounty has "Bounty" in `inkRed` on a small field in the picture's top left corner (plan monthly-bounties, `MonsterInfo::mark`).

The item info box (plan [item-info-box](plan/solved/item-info-box.feature.md); `src/game/item_info_view.*`, layout
`ui::itemInfoLayout`, words `itemInfoBox` in `src/rules/character_screen.h`), MM8's: while the right button is held on an
item (the grid, the doll, a shop's page), a panel with a field over the screen's middle, not at the pointer. Left the
item's whole picture at the grid's scale (smaller only if it does not fit), centred in its column; right the name
centred (the palette's `title`: gold), a rune item's signs, `Type:` and the number lines in the
larger of its text fonts, the hints, the description and a readable item's text in the smaller, and at the bottom `Value:` with a red
state word after it. The width is fixed (`ITEM_INFO_W`, at most 2.4 times the height), the height grows with the text; a letter
that makes it taller than `ITEM_INFO_TALL` takes `ITEM_INFO_WIDE`. The box has its own fonts (`ItemInfoFonts`), smaller than
the screens' body and small text, so that it hides little of the inventory. The other info boxes stay `ui::info`'s small labels.

The skill info box (plan [skill-info-box](plan/solved/skill-info-box.feature.md); `src/game/skill_info_view.*`, layout
`ui::skillInfoLayout`, words `skillInfoBox` in `src/rules/skill_info.h`), MM8's: while the right button is held on a skill (the
Skills page, a teacher's tile), the same panel, place and fonts without a picture: the name centred in `title`, the
description, a line per rank with its label in a column of its own, the bonus. A rank's label and text are `ink`, `inkOrange`
(after a promotion) or `inkRed` (never).

The building screen (plan [building-screen](plan/solved/building-screen.feature.md); `src/game/building_view.cpp`, layout `ui::buildingLayout`,
tests `tests/unit/building_screen_test.cpp`) fills `ui::screenArea`. Right the action bar, `ACTION_BAR_W` wide: a
panel, `ui::ornamentBandUp` at its left edge, the name on a field label (the title font, smaller or on two lines when long),
the portraits, tiles as buttons (a long title on two lines), Back and Leave narrower at the foot (`fixed`). Buttons shrink from `BUTTON_H` to `BUTTON_MIN_H`
before they go on pages. Left the picture, cut to the space's shape round its middle, never stretched (a 4:3 window
loses its sides, 21:9 its top and bottom); it is drawn as the screen's ground, so the message line lies on it. The text's
box (`ui::textBox`) is a field over it, only with a text. Nothing stands on the message line (`MESSAGE_HALF_W` either side of the window's middle). A shop's
page (`ui::shopLayout`): the field over the picture, the same bar.
The pictures: `media/textures/interiors/<name>.png`, 1920 x 1080, rendered by `python3 tools/interiors.py` from the scenes of
`tools/blender/models/interiors.py`; what matters lies in the middle 65 % of the width and 70 % of the height, off the
bottom left.

Talk text (the building screen's and the talk box's; plan house-text-overflow, `ui::talkTextView`): the person's name in the heading font, under it
the text in the small font, only whole lines inside its field. What does not fit: the wheel over the field scrolls it a
line, clamped at both ends; a `^` / `v` mark at the field's right edge when there is more. Another text starts at the
top. The name does not scroll.

Talk tiles in the walker's talk box (plan
[talk-tiles-fit](plan/solved/talk-tiles-fit.feature.md), `ui::talkPages` in `src/core/dialog_layout.h`): four
slots to a row, a title (and its icon's well) wider than a slot takes two; at most two rows, the text field above
keeps its place. More tiles go on pages: Leave in the last slot, a "More (page/pages)" tile before it; a click on it
or the wheel over the tiles turns the page, the last back to the first.

Their icons (plan [talk-tile-icons](plan/solved/talk-tile-icons.feature.md); which tile has one: `TalkOption::Icon`):
at the tile's left (`ui::iconWell`, `TALK_ICON` high, a little over a capital letter), the title centred in the rest; in
full colour on every skin, a greyed tile's (`TileStyle::Disabled`, its text `inkDim`) in grey; a price the purse is short
of in `inkRed`. The pictures: `media/textures/ui/icons/<name>.png`, one file an icon (`coin`, `quest`; `food` and `gold` for
the party bar's counts, plan [hud-icons-rendered](plan/solved/hud-icons-rendered.feature.md); `zoom` its minimap's magnifying glass, `notes` its notes button's; `spellbook` its spellbook
button's, a book and a rune stone, plan [hud-spellbook-rendered](plan/solved/hud-spellbook-rendered.feature.md): which book and stone,
`SPELLBOOK` in `tools/ui_icons.py`), 128 x 128,
shared by the skins, loaded by `IconTextures`; `python3 tools/ui_icons.py [NAME...]` renders them from the models in
`tools/blender/models/ui_icons.py` (a new icon: a function there). Later icons go there too.

The layout without GL is `src/core/ui_layout.h`: the canvas (`ui::CANVAS_W` x `ui::CANVAS_H`, 160 x 100, y up),
`Rect`, `setScale`, `hudCanvasH`, `visibleArea`, `pageArea`, `toCanvas` / `toWindow`, the info box hold (`InfoHold`), the status box, the health trail, the party bar,
the compass marks and the message line. `tests/unit/ui_layout_test.cpp` checks them at 4:3, 16:9 and 21:9.

Rules carried over from dungeon-crawl's `docs/ui.md` (read it for the details of a part before porting a screen):

* A screen draws on the 160 x 100 canvas (`ui::beginCanvas` over `ui::visibleArea`); a HUD on a square canvas
  `ui::hudCanvasH()` high (100 at UI scale 100) whose width follows the window (`ui::beginSquareCanvas`).
* The UI scale (plan [ui-scale](plan/solved/ui-scale.feature.md)) is in these mappings alone: never a literal 100
  for the HUD's height, `ui::visibleArea` for what shows with the party bar, `ui::pageArea` for a page over the whole
  window (menu, creation, loading). A dimmed view fills `ui::screenArea`, not the 160 x 100 canvas.
* A new screen reuses the parts (panel, tile, text, info box) instead of drawing its own.
* Its layout (rects, hit tests) is a pure function in the GL-free code, tested at several aspect ratios.
