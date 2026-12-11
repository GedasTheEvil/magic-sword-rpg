# UI screens

Every screen shares one look, drawn by `src/render/ui_draw.h` (namespace `ui`): framed panels, tiles, two-pass text,
tooltips. It came from dungeon-crawl with its Egyptian palette (`ui::GOLD`, `ui::LAPIS`, ...) and parchment fonts
(`media/textures/fonts/`); the RPG's own look (birch bark and linen, Baltic ornament bands, the party bar, the portraits; [design.md](design.md#ui)) replaces the
palette and the frames, not the parts (plan [party-ui](plan/party-ui.feature.draft.opus.md)).

The layout without GL is `src/core/ui_layout.h`: the canvas (`ui::CANVAS_W` x `ui::CANVAS_H`, 160 x 100, y up),
`Rect`, `visibleArea`, `toCanvas` / `toWindow`, the tooltip timer, the status box and the health trail.
`tests/unit/ui_layout_test.cpp` checks them at 4:3, 16:9 and 21:9.

Rules carried over from dungeon-crawl's `docs/ui.md` (read it for the details of a part before porting a screen):

* A screen draws on the 160 x 100 canvas (`ui::beginCanvas` over `ui::visibleArea`); a HUD on a square canvas 100
  high whose width follows the window (`ui::beginSquareCanvas`).
* A new screen reuses the parts (panel, tile, text, tooltip) instead of drawing its own.
* Its layout (rects, hit tests) is a pure function in the GL-free code, tested at several aspect ratios.
