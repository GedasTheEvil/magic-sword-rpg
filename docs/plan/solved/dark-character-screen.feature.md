# Dark character screen: a granite sett grid, dark wood panels

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs nothing first.

## Idea

The character screen is too bright: the inventory grid, the Stats page's panels, the buttons and the labels are all
light linen (`ui::field`, `LINEN`) on the dark oak (user 2026-12-13). Make it dark, like MM6-8's character screens.
MM used marble tiles for the grid; marble was rare in the Baltic lands, so the grid becomes **granite setts**: small,
half-polished stones, the paving of old Baltic town streets, a few colours mixed (grey, reddish, dark), the joints
between them the grid's lines. The other pages (Stats, Skills) go dark too, in the dark wood theme (the default skin
`wood-iron`).

## Decisions (user 2026-12-13, with the agent's proposals)

* **One texture, one sett a cell** (user 2026-12-13): the whole grid is a single painted picture, `grid.png` (14 x 9
  cells, the stones fixed in it, not random each frame), not a stone tiled per cell. Cut square setts as in
  [granite-road](../references/granite-road.webp) (the main reference) and
  [granite-road-4](../references/granite-road-4.webp): one stone a cell, slightly uneven edges and sizes inside its cell,
  the mortar joints between them on the cell lines, so the grid reads without drawn lines. The rounded fieldstones of
  [granite-road-2](../references/granite-road-2.webp) and [granite-road-3](../references/granite-road-3.webp) give the
  colours only, not the shapes.
* **Muted, dark stones**: the references' mix (grey, rust, pink-brown, dull red, a few near-black), darkened well below
  the photos, low contrast inside a stone (fine granite grain), a soft sheen (half polished), the joints darker than the
  stones (the references' light mortar would make a bright net). The items must stand out on it, also the dark ones
  (the black bowl, the iron pieces): check them in a shot; lift the stones' tone or add a faint rim light to the items
  if they sink.
* **A picture, not code** (ui.md's rule): `tools/textures/ui.py --only grid` paints `grid.png` once; then it is
  repainted in any editor. Its size follows the grid's cells (64 px a cell, `DOLL_PICTURE_*`'s scale). A skin without
  it (birch) keeps the linen grid with its lines.
* **The dark is the `wood-iron` skin's**: a dark `field.png` (dark stained wood, a shade lighter than the panel's oak,
  so a field still reads as a field) and the skin's own inks: a light text colour (bone / old linen) in place of the
  dark brown `INK`, and `INK_GREEN`, `INK_RED`, the hover and the dim ink made to read on dark. `birch` stays light as
  it is. So the colours `ui_draw.h` hard-codes (`INK`, `LINEN_HOVER`, `LINEN_SHADE` in `character_view.cpp`) come
  from the skin, not constants.
* **Hover and drop marks** on the setts: a light rim on the cell (not a linen fill); the green / red of a dragged item
  stays.
* **Unidentified mark**: the small box with the red `?` stays light (it is a mark, it must catch the eye).

## Open questions (no answer yet: implemented with the agent's defaults; the play-test settles them)

* **Scope**: the character screen only (grid, Stats, Skills, buttons, the name label), or every linen part under the
  `wood-iron` skin (the spellbook, the party creation screen, the info boxes, the message line, the region label, the
  compass)? Default: every part, since it is the skin's field; one look over all screens (ui.md).
* **Buttons**: dark wood tiles with light text, the shown page's button red as now? Default: yes.
* **Info boxes** (right-click): dark too, or kept light so they pop over the screen? Default: dark, a lighter rim.

## Plan

* `ui::Skin` (or the skin's loader) carries the inks and the hover / shade colours; birch's are today's constants.
  Every `ui::INK` / `LINEN*` use on a field takes the skin's instead (grep them all).
* `tools/textures/ui.py`: a `grid` part (one picture, setts on the cells, dark joints on the cell lines) and a dark
  `field` for `wood-iron`; paint, look next to the references, repaint.
* `character_view.cpp`: the grid draws `grid.png` when the skin has it (no linen lines then), the hover / drop rim.
* docs/ui.md: the skin's inks, `grid.png`; design.md's UI section: the dark default, granite setts (why not marble).
* Glossary: "sett" (one paving stone a cell of the inventory grid).
* A scenario with shots: the inventory with dark and light items, a drag over the grid, the Stats page, an info box;
  once with `--ui-skin birch` (unchanged).
* If [character-skills-page](../character-skills-page.feature.draft.opus.md) lands first, its page takes the skin's
  inks too; if this lands first, that plan draws with them from the start.

## Play command

`bin/game --play tests/play/dark-character-screen.txt`; the shots: `make test SCENARIO=tests/scenarios/solved/dark-character-screen.txt`.

## Play-test

* Press I: the grid is dark granite setts, one a cell, a few stone colours; every item, the dark ones too, is clear.
* Drag an item over the grid: the cell under it is marked; drop it. Hover an item.
* Stats page: dark panels, light text, green / red numbers read well. Right-click a stat: the info box.
* Granite buttons (Stats red granite while shown), iron frames with rivets; `bin/game --create`: the party screen's
  buttons and picks stand out from the wood. `bin/game --ui-skin birch`: the old light look, unchanged.

## Play-test feedback

### Round 1 (2026-12-13)

- [x] Buttons: granite blocks, one cut rectangular stone per button (chamfered edges, light text); the primary button (Accept, the shown page, picked skills) red granite.
- [x] Frames: iron strip with rivet heads at the corners in place of the red inner line and the red-and-white studs; wood stays the ground.
- [x] The party creation screen lacks contrast with wood only: the granite buttons and iron frames give it. Granite + dark wood + iron is the UI's main design (the user, 2026-12-13).
