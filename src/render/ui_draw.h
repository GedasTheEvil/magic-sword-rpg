#ifndef UI_DRAW_H
#define UI_DRAW_H

// Flat 2D UI look shared by the game screens and the tools: birch bark and linen, framed panels, ornament bands,
// tiles, two-pass text. Works in whatever ortho canvas is set up (y up); sizes are in canvas units, line widths in
// pixels. Conventions: docs/ui.md.

#include "../core/paths.h"
#include "../core/ui_layout.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

class Font;

namespace ui {

// The body and small text's font (plan ui-font-setting): DejaVu Sans Condensed Bold by default (plan party-ui).
enum class UiFont : std::uint8_t { Parchment, DejavuCondensedBold };

// A canvas `height` units tall and as wide as the window's aspect needs (square units, origin bottom left, y up), for
// the HUD parts and the draft map: sets the projection (gProj) and an identity model view (gMv), returns the width.
// `depth`: the z range either side of 0.
float beginSquareCanvas(float height, int resX, int resY, float depth = 21.f);
// The 160 x 100 canvas over `area` (visibleArea, margins included): gProj an ortho of it, z -200..200, gMv identity.
void beginCanvas(const Rect& area);
// gProj an ortho of `area`, z -depth..depth, gMv identity. The canvases above set it up through this.
void beginOrtho(const Rect& area, float depth);
// A screen's last step: blend off, depth test on.
void endScreen();

// The four fonts of a UI screen; only the title's size differs between screens. The title and heading are DejaVu (plan
// party-ui); the body and small text the UI font setting's (plan ui-font-setting).
void loadScreenFonts(Font& title, Font& heading, Font& body, Font& small, float titleSize);
// loadScreenFonts on a screen's first frame (`generation` -1), and again, the body and small fonts only, once the UI
// font changed since (`generation` holds bodyFontGeneration() of the last load). Call it as a screen draws.
void ensureScreenFonts(Font& title, Font& heading, Font& body, Font& small, float titleSize, int& generation);
// The UI font setting: GameState::ApplySettings passes it on; a change bumps bodyFontGeneration().
void setBodyFont(UiFont font);
[[nodiscard]] int bodyFontGeneration();
// DejaVu Sans Condensed Bold: the UI font setting's TrueType choice and the level editor's small text.
inline constexpr const char* DEJAVU_FONT = MEDIA_DIR "fonts/DejaVuSansCondensed-Bold.ttf";
// A body-text font from the chosen font, at `size` and `spacing` (the same for both sheets).
void loadBodyFont(Font& font, float size, float spacing);

struct Color {
	float r, g, b;
};

// Birch bark and linen (plan party-ui, design.md UI): light bark panels with dark lenticel marks, linen-white fields,
// woven ornament bands in red and white as trim, dark brown text.
constexpr Color BARK = {0.87f, 0.85f, 0.80f}; // a panel's top...
constexpr Color BARK_SHADE = {0.72f, 0.69f, 0.63f}; // ...and bottom
constexpr Color BARK_MARK = {0.20f, 0.17f, 0.15f}; // the bark's dark lenticels
constexpr Color WOOD = {0.36f, 0.23f, 0.13f}; // frames
constexpr Color WOOD_LIGHT = {0.58f, 0.42f, 0.27f}; // a frame's inner line, a disabled tile's
constexpr Color LINEN = {0.96f, 0.94f, 0.88f}; // fields, tiles
constexpr Color LINEN_SHADE = {0.86f, 0.83f, 0.75f};
constexpr Color LINEN_HOVER = {1.f, 0.99f, 0.95f};
constexpr Color ORNAMENT_RED = {0.68f, 0.11f, 0.09f};
constexpr Color ORNAMENT_RED_DARK = {0.45f, 0.06f, 0.05f};
constexpr Color ORNAMENT_WHITE = {0.97f, 0.95f, 0.90f};
constexpr Color BLACK = {0.f, 0.f, 0.f};
constexpr Color INK = {0.24f, 0.14f, 0.07f}; // text: dark brown
constexpr Color INK_DIM = {0.47f, 0.37f, 0.27f}; // secondary text, footers
constexpr Color INK_RED = {0.62f, 0.12f, 0.08f};
constexpr Color INK_GREEN = {0.13f, 0.46f, 0.10f}; // a number above its base (plan character-stats-page)
constexpr Color INK_ORANGE = {0.78f, 0.34f, 0.f}; // a rank after a promotion (plan skill-info-box)
// The party bar's bars: health from green through yellow to red as it drops (healthColour), mana blue.
constexpr Color HEALTH_FULL = {0.22f, 0.62f, 0.18f};
constexpr Color HEALTH_HALF = {0.86f, 0.70f, 0.12f};
constexpr Color HEALTH_LOW = {0.78f, 0.13f, 0.08f};
constexpr Color MANA = {0.18f, 0.36f, 0.80f};
constexpr Color BAR_EMPTY = {0.16f, 0.12f, 0.09f};

// What goes on a skin's field (plan dark-character-screen): its text, a pointed row's mark, the lines drawn on it, an
// info box's rim. Birch's light linen takes dark brown ink (the constants above); wood-iron's dark stained wood light
// bone ink. Constants below the fields (LINEN as a tint, INK as a drawn window) stay as they are.
struct Palette {
	Color ink; // text
	Color inkDim; // secondary text, footers
	Color inkRed; // a refusal, a number below its base, the compass's N
	Color inkGreen; // a number above its base
	Color inkOrange; // a skill's rank that needs a promotion first (plan skill-info-box)
	Color hover; // a pointed row or item: drawn over the field at hoverAlpha
	float hoverAlpha;
	Color rule; // lines on a field (the inventory grid's, when the skin has no grid.png)
	Color rim; // an info box's frame
	Color title; // an item's name in its info box: gold (plan item-info-box)
	bool ironFrames; // panels framed by an iron strip with rivets (wood-iron), else wood, a red line and red-and-white
					 // studs
};
inline constexpr Palette BIRCH_PALETTE =
	{INK, INK_DIM, INK_RED, INK_GREEN, INK_ORANGE, LINEN_HOVER, 1.f, LINEN_SHADE, WOOD, {0.52f, 0.33f, 0.04f}, false};
inline constexpr Palette DARK_WOOD_PALETTE = {
	{0.93f, 0.88f, 0.77f},
	{0.70f, 0.62f, 0.50f},
	{0.98f, 0.45f, 0.36f},
	{0.56f, 0.86f, 0.42f},
	{1.f, 0.66f, 0.16f},
	{1.f, 0.92f, 0.75f},
	0.12f,
	{0.16f, 0.10f, 0.06f},
	WOOD_LIGHT,
	{0.95f, 0.84f, 0.45f},
	true,
};
// wood-iron's iron: a frame's strip, its lit inner edge, a rivet's head.
constexpr Color IRON_DARK = {0.15f, 0.15f, 0.16f};
constexpr Color IRON = {0.40f, 0.41f, 0.44f};
constexpr Color IRON_LIGHT = {0.70f, 0.71f, 0.74f};
// The skin's palette: wood-iron's dark, any other (birch) the light one.
[[nodiscard]] const Palette& paletteOf(const std::string& skin);
// The palette of the skin set by setSkin.
[[nodiscard]] const Palette& palette();

// a to b by t (0..1).
[[nodiscard]] constexpr Color mix(Color a, Color b, float t) {
	return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}
// The health bar's colour at a health ratio (0..1): full green, half yellow, low red.
[[nodiscard]] constexpr Color healthColour(float ratio) {
	return ratio >= 0.5f ? mix(HEALTH_HALF, HEALTH_FULL, (ratio - 0.5f) * 2.f)
						 : mix(HEALTH_LOW, HEALTH_HALF, std::max(0.f, ratio) * 2.f);
}

// Every part draws through a Batch (plan gl-core-ui) under gProj and gMv: set them up with a canvas above.

// ---- shapes (blend set by beginShapes) ----
void fillRect(const Rect& r, Color top, Color bottom, float alpha);
void strokeRect(const Rect& r, Color c, float alpha, float width);
void line(float x0, float y0, float x1, float y1, Color c, float alpha, float width);
void diamond(float x, float y, float size, Color c, float alpha);
void triangle(float x0, float y0, float x1, float y1, float x2, float y2, Color c, float alpha);
// Band around `inner`, `grow` wide, fading from alphaIn at the rect to alphaOut at the outer edge.
void ring(const Rect& inner, float grow, Color c, float alphaIn, float alphaOut);
void ellipse(float x, float y, float rx, float ry, Color c, float alpha); // a glow: alpha fades to 0 at the edge
void disc(float x, float y, float rx, float ry, Color c, float alpha); // filled evenly
// Squares turned 45 degrees, `size` from the centre to a corner, in one draw: the minimap's dots, the ornament.
struct Point {
	float x, y;
};
void diamonds(const std::vector<Point>& centres, float size, Color c, float alpha);
// A grid of cols x rows cells over r, the colours row by row from the top row, left to right; one draw.
void cellGrid(const Rect& r, int cols, int rows, const std::vector<Color>& colours, float alpha);
// Framed panel: the skin's panel ground (panelFill) and its frame: a wood frame, a thin red inner line and
// red-and-white corner studs (birch), or an iron strip with rivets at the corners (palette().ironFrames). frameAlpha
// fades the frame and studs too.
void panel(const Rect& r, float alpha, float frameAlpha = 1.f);
// A full screen's ground (plan full-screen-screens): a panel over ui::screenArea, the window above the party bar, on
// the 160 x 100 canvas. Drawn in place of the 3D view, before the bar (its message line goes on it) and the screen's
// content.
void screenGround(int resX, int resY);
// The band standing upright, along a panel's left edge (plan building-screen).
void ornamentBandUp(const Rect& r);
// The skin's panel ground alone (panel.png, PANEL_TILE units a side): birch's bark.
void panelFill(const Rect& r, float alpha);
// The skin's field (field.png, FIELD_TILE units a side) times `tint`: birch's linen, under dark text.
void field(const Rect& r, float alpha, Color tint = {1.f, 1.f, 1.f});
// The palette's hover mark over r: a pointed row or item.
void hoverFill(const Rect& r);
// The skin's grid.png stretched over r (the inventory grid, plan dark-character-screen: granite setts, a stone a
// cell); false, nothing drawn, when the skin has none (birch: its field with lines).
bool gridPicture(const Rect& r);
// The skin's chest.png over r (plan chest-screen): a chest seen from above, its lid open behind, the floor under the
// grid (CHEST_PICTURE_W, rules/chest_screen.h).
void chestPicture(const Rect& r);
// Red-and-white studs on the four corners.
void cornerStuds(const Rect& r, float alpha = 1.f);
// The skin's band filling r (band.png, its height the band's, repeated along it): birch's woven ornament band (Baltic
// sash patterns).
void ornamentBand(const Rect& r, float alpha = 1.f);
// The UI's pictures (plan party-ui) are PNGs, painted first by tools/textures/ui.py, then by hand: a change shows at
// the next start, no rebuild. A skin is a directory media/textures/ui/<skin>/ (panel, field, band, spellbook); a
// picture it lacks is birch's (BASE_SKIN, the complete set). Loaded at their first use; released here before the GL
// context goes.
constexpr float PANEL_TILE = 40.f;
constexpr float FIELD_TILE = 12.f;
constexpr float STONE_TILE = 16.f; // stone.png, stone-red.png: a skin's granite buttons (plan dark-character-screen)
inline constexpr const char* DEFAULT_SKIN = "wood-iron"; // the user's pick at the party-ui play-test
inline constexpr const char* BASE_SKIN = "birch";
// Before the first draw (bin/game --ui-skin NAME).
void setSkin(const std::string& name);
void releaseTextures();
// The picture tiled over r, `tile` canvas units a side, anchored to the canvas origin so neighbours continue it.
void tiled(const Rect& r, int textureId, float tile, Color tint, float alpha);
// Carved wall texture over the whole visible area, darkened towards the edges.
void backdrop(const Rect& area, int textureId);
// Screen title centred on `cx` at the top of the 100 high canvas, wood rules either side reaching `reach` from `cx`.
void titleBar(Font& font, float cx, const char* caption, float reach);

enum class TileStyle : std::uint8_t {
	Linen, // any action, save slots
	Red, // the primary action of a group
	Disabled,
};
constexpr float TILE_SINK = 0.4f; // a held tile moves down this much
// Raised tile of the buttons and slots; returns the rect as drawn (it sinks while held). Disabled tiles ignore
// hovered / held. A skin with stone.png (wood-iron) cuts each tile as a granite block with chamfered edges, the red
// style from stone-red.png (plan dark-character-screen); else the field with a shade, the red one painted.
Rect tile(Rect r, TileStyle style, bool hovered, bool held);
// Frame of an enabled tile, drawn by tile(); draw it again over content that covers the tile edges.
void tileFrame(const Rect& r, TileStyle style, bool hovered);
// Square on the left of a tile for its icon or number.
Rect iconWell(const Rect& tile, float inset);

// Textured quad; `u0..v1` pick the part of the texture.
void texturedRect(
	const Rect& r,
	int textureId,
	Color tint,
	float u0 = 0,
	float v0 = 0,
	float u1 = 1,
	float v1 = 1,
	float alpha = 1.f
);
// One cell of an icon atlas of columns x rows cells, counted from the PNG's top left.
void atlasIcon(const Rect& r, int textureId, int cell, int columns, int rows, Color tint);

// ---- text (blend on, see beginText) ----
// The font sheets have no alpha, so the glyph brightness is used as coverage in two passes:
// first cut the glyph out of what is below, then add the colour into the hole. The PlayStation symbols (glyphs.h) add
// their own colours (plan sdl3-gamepad).
void text(Font& font, float x, float y, const char* str, Color c, float alpha = 1.f);
void textCentered(Font& font, float cx, float y, const char* str, Color c, float alpha = 1.f);
// Labels inside a box: the cap height centred on `cy` (left-aligned from x), or on `r`'s middle (both axes).
float textMiddleY(const Font& font, float cy);
void textMiddle(Font& font, float x, float cy, const char* str, Color c, float alpha = 1.f);
void textCenteredIn(Font& font, const Rect& r, const char* str, Color c, float alpha = 1.f);
// A scrolled panel's marks at its right edge (plan awards-page): more lines above, more below.
void scrollMarks(Font& font, const Rect& panel, bool above, bool below);
// Words of `text` in lines no wider than `width`; a single longer word gets a line of its own.
std::vector<std::string> wrap(const Font& font, const std::string& text, float width);

// ---- info box (plans ui-tooltip, right-click-info; layout and hold: ui_layout.h) ----
// Names the info of the element under the pointer, `anchor` (160 x 100 canvas units), this frame: one or more lines
// ('\n'). The last call of a frame wins. A screen calls it while drawing, for its pointed element; drawInfo then
// draws it on top of everything while the right button is held (holdInfo), MM6-8's way: hovering shows nothing.
void info(const Rect& anchor, const std::string& text);
// A rune item's signs (plan letters-runes) in its info box (plan item-info-box): a texture each (plan
// baltic-folk-signs), drawn in the ink's colour in rows (INFO_SIGNS_A_ROW), a big one (the dominant sign) larger, its
// neighbours centred on it.
struct InfoSign {
	int texture = 0;
	bool big = false;
};
struct InfoSigns {
	std::vector<InfoSign> signs; // none: no signs
};
// The rows' height; 0 for no signs.
[[nodiscard]] float signsHeight(const InfoSigns& signs);
// The rows from `top` down, each centred across x .. x + w; between shapes.
void drawSigns(const InfoSigns& signs, float x, float w, float top);
// The frame's info box, if the right button is held, in the 160 x 100 canvas set up by the caller; then forgets the
// request. Called once a frame after the screen is drawn; `canvas`: the canvas's area (the HUD's is wider).
void drawInfo(Font& small, const Rect& canvas = {0, 0, CANVAS_W, CANVAS_H});
// The right button pressed for info: the box shows until releaseInfo (the button up, a key, a left click).
void holdInfo();
void releaseInfo();
// True while the right button is held for info (not for looking around).
[[nodiscard]] bool infoHeld();

// Blend on, alpha blending: shapes and pictures.
void beginShapes();
// Blend on; text() sets its two passes' blend.
void beginText();

} // namespace ui

#endif
