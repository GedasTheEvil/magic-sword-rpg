#include "ui_draw.h"
#include "gl/batch.h"
#include "font.h"
#include "gl/gl_includes.h"
#include "gl/matrix_stack.h"
#include "textures.h"
#include <algorithm>
#include <span>
#include <iterator>
#include <string>
#include <filesystem>
#include <memory>
#include <array>
#include <optional>
#include <cmath>
#include <utility>
#include "../core/paths.h"

namespace ui {

namespace {
// Every part here draws through this one batch (plan gl-core-ui): flat shapes untextured, pictures textured.
Batch& batch(DefaultShader::Kind kind) {
	static Batch b;
	b.style.kind = kind;
	return b;
}

Batch& shapes() { return batch(DefaultShader::Kind::Colour); }
} // namespace

void fillRect(const Rect& r, Color top, Color bottom, float alpha) {
	Batch& b = shapes();
	b.begin(Primitive::Quads);
	b.colour(bottom.r, bottom.g, bottom.b, alpha);
	b.vertex(r.x, r.y);
	b.vertex(r.x + r.w, r.y);
	b.colour(top.r, top.g, top.b, alpha);
	b.vertex(r.x + r.w, r.y + r.h);
	b.vertex(r.x, r.y + r.h);
	b.end();
}

void strokeRect(const Rect& r, Color c, float alpha, float width) {
	Batch& b = shapes();
	b.style.line.width = width;
	b.colour(c.r, c.g, c.b, alpha);
	b.begin(Primitive::LineLoop);
	b.vertex(r.x, r.y);
	b.vertex(r.x + r.w, r.y);
	b.vertex(r.x + r.w, r.y + r.h);
	b.vertex(r.x, r.y + r.h);
	b.end();
	b.style.line = {};
}

void line(float x0, float y0, float x1, float y1, Color c, float alpha, float width) {
	Batch& b = shapes();
	b.style.line.width = width;
	b.colour(c.r, c.g, c.b, alpha);
	b.begin(Primitive::Lines);
	b.vertex(x0, y0);
	b.vertex(x1, y1);
	b.end();
	b.style.line = {};
}

void diamond(float x, float y, float size, Color c, float alpha) {
	Batch& b = shapes();
	b.colour(c.r, c.g, c.b, alpha);
	b.begin(Primitive::Quads);
	b.vertex(x - size, y);
	b.vertex(x, y - size);
	b.vertex(x + size, y);
	b.vertex(x, y + size);
	b.end();
}

void triangle(float x0, float y0, float x1, float y1, float x2, float y2, Color c, float alpha) {
	Batch& b = shapes();
	b.colour(c.r, c.g, c.b, alpha);
	b.begin(Primitive::Triangles);
	b.vertex(x0, y0);
	b.vertex(x1, y1);
	b.vertex(x2, y2);
	b.end();
}

void ring(const Rect& inner, float grow, Color c, float alphaIn, float alphaOut) {
	Batch& b = shapes();
	b.begin(Primitive::QuadStrip);
	for (int corner = 0; corner <= 4; corner++) { // counter-clockwise from bottom left, back to the start
		float sx = corner == 1 || corner == 2 ? 1.f : 0.f;
		float sy = corner == 2 || corner == 3 ? 1.f : 0.f;
		b.colour(c.r, c.g, c.b, alphaIn);
		b.vertex(inner.x + sx * inner.w, inner.y + sy * inner.h);
		b.colour(c.r, c.g, c.b, alphaOut);
		b.vertex(inner.x + sx * inner.w + (2 * sx - 1) * grow, inner.y + sy * inner.h + (2 * sy - 1) * grow);
	}
	b.end();
}

void ellipse(float x, float y, float rx, float ry, Color c, float alpha) {
	constexpr int SEGMENTS = 32;
	Batch& b = shapes();
	b.begin(Primitive::TriangleFan);
	b.colour(c.r, c.g, c.b, alpha);
	b.vertex(x, y);
	b.colour(c.r, c.g, c.b, 0.f);
	for (int i = 0; i <= SEGMENTS; i++) {
		float a = 2.f * static_cast<float>(M_PI) * static_cast<float>(i) / SEGMENTS;
		b.vertex(x + rx * std::cos(a), y + ry * std::sin(a));
	}
	b.end();
}

void disc(float x, float y, float rx, float ry, Color c, float alpha) {
	constexpr int SEGMENTS = 32;
	Batch& b = shapes();
	b.begin(Primitive::TriangleFan);
	b.colour(c.r, c.g, c.b, alpha);
	b.vertex(x, y);
	for (int i = 0; i <= SEGMENTS; i++) {
		float a = 2.f * static_cast<float>(M_PI) * static_cast<float>(i) / SEGMENTS;
		b.vertex(x + rx * std::cos(a), y + ry * std::sin(a));
	}
	b.end();
}

void diamonds(const std::vector<Point>& centres, float size, Color c, float alpha) {
	if (centres.empty())
		return;
	Batch& b = shapes();
	b.colour(c.r, c.g, c.b, alpha);
	b.begin(Primitive::Quads);
	for (const Point& p : centres) {
		b.vertex(p.x - size, p.y);
		b.vertex(p.x, p.y - size);
		b.vertex(p.x + size, p.y);
		b.vertex(p.x, p.y + size);
	}
	b.end();
}

void cellGrid(const Rect& r, int cols, int rows, const std::vector<Color>& colours, float alpha) {
	if (cols <= 0 || rows <= 0 || colours.size() < static_cast<size_t>(cols) * static_cast<size_t>(rows))
		return;
	const float w = r.w / static_cast<float>(cols), h = r.h / static_cast<float>(rows);
	Batch& b = shapes();
	b.begin(Primitive::Quads);
	for (int row = 0; row < rows; row++)
		for (int col = 0; col < cols; col++) {
			const Color& c = colours[static_cast<size_t>(row) * static_cast<size_t>(cols) + static_cast<size_t>(col)];
			b.colour(c.r, c.g, c.b, alpha);
			const float x = r.x + static_cast<float>(col) * w;
			const float y = r.y + r.h - static_cast<float>(row + 1) * h;
			b.vertex(x, y);
			b.vertex(x + w, y);
			b.vertex(x + w, y + h);
			b.vertex(x, y + h);
		}
	b.end();
}

void cornerStuds(const Rect& r, float alpha) {
	const std::vector<Point> corners = {{r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}};
	diamonds(corners, 1.3f, ORNAMENT_WHITE, alpha);
	diamonds(corners, 0.8f, ORNAMENT_RED, alpha);
}

namespace {
enum class Picture : std::uint8_t { Panel, Field, Band, Grid, Stone, StoneRed, Chest };
constexpr const char* PICTURE_FILES[] = {"panel", "field", "band", "grid", "stone", "stone-red", "chest"};
constexpr size_t PICTURES = std::size(PICTURE_FILES);
std::array<std::unique_ptr<Texture>, PICTURES> gPictures;
// Whether the skin has its own picture (the optional ones: grid, stone), looked up once a skin.
std::array<std::optional<bool>, PICTURES> gOwn;
std::string gSkin = DEFAULT_SKIN;
const Palette* gPalette = &paletteOf(DEFAULT_SKIN);

// The skin's <name>.png, else "" (no fallback).
std::string ownSkinPicture(const std::string& name) {
	std::string own = std::string(MEDIA_DIR "textures/ui/") + gSkin + "/" + name + ".png";
	return std::filesystem::exists(own) ? own : std::string();
}

// The skin's <name>.png, else birch's.
std::string skinPicture(const std::string& name) {
	if (std::string own = ownSkinPicture(name); !own.empty())
		return own;
	return std::string(MEDIA_DIR "textures/ui/") + BASE_SKIN + "/" + name + ".png";
}

int picture(Picture p) {
	std::unique_ptr<Texture>& t = gPictures[static_cast<size_t>(p)];
	if (!t) {
		t = std::make_unique<Texture>();
		t->LoadPNG(skinPicture(PICTURE_FILES[static_cast<size_t>(p)]).c_str(), TexFilter::Flat);
	}
	return t->ID();
}

bool hasOwn(Picture p) {
	std::optional<bool>& own = gOwn[static_cast<size_t>(p)];
	if (!own)
		own = !ownSkinPicture(PICTURE_FILES[static_cast<size_t>(p)]).empty();
	return *own;
}
} // namespace

const Palette& paletteOf(const std::string& skin) { return skin == "wood-iron" ? DARK_WOOD_PALETTE : BIRCH_PALETTE; }

const Palette& palette() { return *gPalette; }

void setSkin(const std::string& name) {
	gSkin = name;
	gPalette = &paletteOf(name);
	releaseTextures();
}

bool gridPicture(const Rect& r) {
	if (!hasOwn(Picture::Grid))
		return false;
	texturedRect(r, picture(Picture::Grid), {1.f, 1.f, 1.f});
	return true;
}

void chestPicture(const Rect& r) { texturedRect(r, picture(Picture::Chest), {1.f, 1.f, 1.f}); }

void hoverFill(const Rect& r) { fillRect(r, palette().hover, palette().hover, palette().hoverAlpha); }

void releaseTextures() {
	for (std::unique_ptr<Texture>& t : gPictures)
		t.reset();
	gOwn = {};
}

void tiled(const Rect& r, int textureId, float tile, Color tint, float alpha) {
	texturedRect(r, textureId, tint, r.x / tile, r.y / tile, (r.x + r.w) / tile, (r.y + r.h) / tile, alpha);
}

void panelFill(const Rect& r, float alpha) { tiled(r, picture(Picture::Panel), PANEL_TILE, {1.f, 1.f, 1.f}, alpha); }

void field(const Rect& r, float alpha, Color tint) { tiled(r, picture(Picture::Field), FIELD_TILE, tint, alpha); }

namespace {
// A rivet's head: a dark rim, the iron, a highlight up left.
void rivet(float x, float y, float alpha) {
	disc(x, y, 1.15f, 1.15f, IRON_DARK, alpha);
	disc(x, y, 0.85f, 0.85f, IRON, alpha);
	disc(x - 0.25f, y + 0.25f, 0.35f, 0.35f, IRON_LIGHT, 0.8f * alpha);
}
} // namespace

void panel(const Rect& r, float alpha, float frameAlpha) {
	panelFill(r, alpha);
	if (palette().ironFrames) {
		strokeRect(r, IRON_DARK, frameAlpha, 4.f);
		strokeRect(r.inset(0.9f), IRON, 0.9f * frameAlpha, 1.f);
		// Rivets at the corners and along the edges, about RIVET_STEP apart.
		constexpr float RIVET_STEP = 24.f;
		const float in = 0.4f, x0 = r.x + in, x1 = r.x + r.w - in, y0 = r.y + in, y1 = r.y + r.h - in;
		const int across = std::max(1, static_cast<int>(std::lround((x1 - x0) / RIVET_STEP)));
		const int up = std::max(1, static_cast<int>(std::lround((y1 - y0) / RIVET_STEP)));
		for (int i = 0; i <= across; i++) {
			const float x = x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(across);
			rivet(x, y0, frameAlpha);
			rivet(x, y1, frameAlpha);
		}
		for (int i = 1; i < up; i++) {
			const float y = y0 + (y1 - y0) * static_cast<float>(i) / static_cast<float>(up);
			rivet(x0, y, frameAlpha);
			rivet(x1, y, frameAlpha);
		}
		return;
	}
	strokeRect(r, WOOD, frameAlpha, 3.f);
	strokeRect(r.inset(1.1f), ORNAMENT_RED, 0.8f * frameAlpha, 1.f);
	cornerStuds(r, frameAlpha);
}

void screenGround(int resX, int resY) {
	glDisable(GL_DEPTH_TEST);
	beginCanvas(visibleArea(CANVAS_W, CANVAS_H, resX, resY));
	beginShapes();
	panel(screenArea(resX, resY), 1.f);
	endScreen();
}

void ornamentBand(const Rect& r, float alpha) {
	constexpr float ASPECT = 4.f; // band.png's width over its height
	texturedRect(r, picture(Picture::Band), {1.f, 1.f, 1.f}, 0.f, 0.f, r.w / (r.h * ASPECT), 1.f, alpha);
}

void ornamentBandUp(const Rect& r) {
	constexpr float ASPECT = 4.f; // as ornamentBand's
	const float along = r.h / (r.w * ASPECT);
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(picture(Picture::Band)));
	Batch& b = batch(DefaultShader::Kind::Texture);
	b.colour(1.f, 1.f, 1.f, 1.f);
	b.begin(Primitive::Quads);
	b.texCoord(0.f, 1.f); // the band's top edge left, its length upwards
	b.vertex(r.x, r.y);
	b.texCoord(0.f, 0.f);
	b.vertex(r.x + r.w, r.y);
	b.texCoord(along, 0.f);
	b.vertex(r.x + r.w, r.y + r.h);
	b.texCoord(along, 1.f);
	b.vertex(r.x, r.y + r.h);
	b.end();
}

float beginSquareCanvas(float height, int resX, int resY, float depth) {
	const float width = height * static_cast<float>(resX) / static_cast<float>(resY);
	beginOrtho({0.f, 0.f, width, height}, depth);
	return width;
}

void beginCanvas(const Rect& area) { beginOrtho(area, 200.f); }

void beginOrtho(const Rect& area, float depth) {
	gProj.load(Mat4::ortho(area.x, area.x + area.w, area.y, area.y + area.h, -depth, depth));
	gMv.loadIdentity();
}

void endScreen() {
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}

namespace {
UiFont gBodyFont = UiFont::DejavuCondensedBold;
int gBodyFontGeneration = 0;

void loadBodyFonts(Font& body, Font& small) {
	loadBodyFont(body, 3.6f, 0.1f);
	loadBodyFont(small, 3.f, 0.08f);
}
} // namespace

void setBodyFont(UiFont font) {
	if (font != gBodyFont) {
		gBodyFont = font;
		gBodyFontGeneration++;
	}
}

int bodyFontGeneration() { return gBodyFontGeneration; }

void loadBodyFont(Font& font, float size, float spacing) {
	if (gBodyFont == UiFont::DejavuCondensedBold) {
		// TrueType, baked at the pixel size it is drawn at (plan sharp-text-ttf). Parchment's size and spacing give
		// DejaVu a little shorter lines than parchment (its x-height is taller, its glyphs condensed).
		font.LoadTrueType(DEJAVU_FONT, size, spacing);
		return;
	}
	font.Load(MEDIA_DIR "textures/fonts/parchment.png", size, spacing, true);
}

void loadScreenFonts(Font& title, Font& heading, Font& body, Font& small, float titleSize) {
	title.LoadTrueType(DEJAVU_FONT, titleSize, 0.1f);
	heading.LoadTrueType(DEJAVU_FONT, 5.f, 0.05f);
	loadBodyFonts(body, small);
}

void ensureScreenFonts(Font& title, Font& heading, Font& body, Font& small, float titleSize, int& generation) {
	if (generation == gBodyFontGeneration)
		return;
	if (generation < 0)
		loadScreenFonts(title, heading, body, small, titleSize);
	else
		loadBodyFonts(body, small);
	generation = gBodyFontGeneration;
}

void backdrop(const Rect& area, int textureId) {
	glDisable(GL_BLEND);
	texturedRect(area, textureId, {0.34f, 0.27f, 0.20f});
	beginShapes();
	constexpr float VIGNETTE = 22.f;
	ring(area.inset(VIGNETTE), VIGNETTE, BLACK, 0.f, 0.85f);
}

void titleBar(Font& font, float cx, const char* caption, float reach) {
	constexpr float RULE_Y = 91.5f;
	constexpr float BASELINE = 88.f;
	float titleHalf = font.TextWidth(caption) / 2 + 4;
	line(cx - reach, RULE_Y, cx - titleHalf, RULE_Y, WOOD, 1.f, 2.f);
	line(cx + titleHalf, RULE_Y, cx + reach, RULE_Y, WOOD, 1.f, 2.f);
	diamond(cx - reach, RULE_Y, 1.1f, ORNAMENT_RED, 1.f);
	diamond(cx + reach, RULE_Y, 1.1f, ORNAMENT_RED, 1.f);
	diamond(cx - titleHalf + 1.5f, RULE_Y, 0.7f, ORNAMENT_RED, 1.f);
	diamond(cx + titleHalf - 1.5f, RULE_Y, 0.7f, ORNAMENT_RED, 1.f);
	beginText();
	textCentered(font, cx, BASELINE, caption, INK);
	beginShapes();
}

// ---- info box ----

namespace {
struct InfoRequest {
	Rect anchor{};
	std::string text;
};
InfoRequest infoWanted;
InfoHold infoHold;

// The signs' rows (plan letters-runes): INFO_SIGNS_A_ROW a row, each row as tall as its tallest sign.
std::vector<std::span<const InfoSign>> signRows(const InfoSigns& signs) {
	std::vector<std::span<const InfoSign>> rows;
	const std::span<const InfoSign> all(signs.signs);
	for (size_t i = 0; i < all.size(); i += INFO_SIGNS_A_ROW)
		rows.push_back(all.subspan(i, std::min<size_t>(INFO_SIGNS_A_ROW, all.size() - i)));
	return rows;
}

float signSide(const InfoSign& sign) { return sign.big ? INFO_SIGN_BIG : INFO_SIGN; }

float rowWidth(std::span<const InfoSign> row) {
	float w = 0.f;
	for (const InfoSign& sign : row)
		w += signSide(sign) + INFO_SIGN_GAP;
	return row.empty() ? 0.f : w - INFO_SIGN_GAP;
}

float rowHeight(std::span<const InfoSign> row) {
	float h = 0.f;
	for (const InfoSign& sign : row)
		h = std::max(h, signSide(sign));
	return h + INFO_SIGN_GAP;
}

} // namespace

float signsHeight(const InfoSigns& signs) {
	float h = 0.f;
	for (const std::span<const InfoSign> row : signRows(signs))
		h += rowHeight(row);
	return h;
}

void drawSigns(const InfoSigns& signs, float x, float w, float top) {
	float y = top;
	for (const std::span<const InfoSign> row : signRows(signs)) {
		const float h = rowHeight(row);
		float at = x + (w - rowWidth(row)) / 2;
		const float middle = y - h / 2;
		for (const InfoSign& sign : row) {
			const float side = signSide(sign);
			texturedRect({at, middle - side / 2, side, side}, sign.texture, palette().ink);
			at += side + INFO_SIGN_GAP;
		}
		y -= h;
	}
}

void info(const Rect& anchor, const std::string& text) { infoWanted = {anchor, text}; }

void holdInfo() { infoHold.Press(); }

void releaseInfo() { infoHold.Release(); }

bool infoHeld() { return infoHold.Held(); }

void drawInfo(Font& small, const Rect& canvas) {
	const InfoRequest wanted = std::exchange(infoWanted, {});
	if (!infoHold.Shows(wanted.text))
		return;
	std::vector<std::string> lines;
	for (const std::string& line : StatusBox::SplitLines(wanted.text))
		if (small.TextWidth(line.c_str()) <= INFO_WRAP)
			lines.push_back(line);
		else
			std::ranges::copy(wrap(small, line, INFO_WRAP), std::back_inserter(lines));
	float textW = 0.f;
	for (const std::string& line : lines)
		textW = std::max(textW, small.TextWidth(line.c_str()));
	const Rect r = infoRect(wanted.anchor, infoW(textW), infoH(static_cast<int>(lines.size())), canvas);
	beginShapes();
	fillRect({r.x + 0.5f, r.y - 0.7f, r.w, r.h}, BLACK, BLACK, 0.4f);
	field(r, 0.97f);
	strokeRect(r, palette().rim, 1.f, 1.5f);
	const float top = r.y + r.h - 0.6f;
	beginText();
	for (size_t i = 0; i < lines.size(); i++)
		textMiddle(
			small,
			r.x + INFO_PAD,
			top - (static_cast<float>(i) + 0.5f) * INFO_LINE,
			lines[i].c_str(),
			i == 0 ? palette().ink : palette().inkDim
		);
	beginShapes();
}

namespace {
// A quad of four corners, counter-clockwise.
void quad(Point a, Point b, Point c, Point d, Color colour, float alpha) {
	triangle(a.x, a.y, b.x, b.y, c.x, c.y, colour, alpha);
	triangle(a.x, a.y, c.x, c.y, d.x, d.y, colour, alpha);
}

// A cut block's chamfered edges: lit at the top and left, shaded at the bottom and right; `depth` 0 flattens them.
void chamfer(const Rect& r, float depth) {
	const float c = std::min({0.7f, r.h * 0.14f, r.w * 0.14f});
	const Point bl{r.x, r.y}, br{r.x + r.w, r.y}, tr{r.x + r.w, r.y + r.h}, tl{r.x, r.y + r.h};
	const Point ibl{r.x + c, r.y + c}, ibr{r.x + r.w - c, r.y + c}, itr{r.x + r.w - c, r.y + r.h - c},
		itl{r.x + c, r.y + r.h - c};
	quad(itl, itr, tr, tl, {1.f, 1.f, 1.f}, 0.24f * depth); // top
	quad(bl, ibl, itl, tl, {1.f, 1.f, 1.f}, 0.12f * depth); // left
	quad(bl, br, ibr, ibl, BLACK, 0.45f * depth); // bottom
	quad(ibr, br, tr, itr, BLACK, 0.3f * depth); // right
}

// A granite block (plan dark-character-screen): the skin's stone, the red style red granite.
Rect stoneTile(Rect r, TileStyle style, bool hovered, bool held) {
	const Picture stone = style == TileStyle::Red ? Picture::StoneRed : Picture::Stone;
	if (style == TileStyle::Disabled) {
		tiled(r, picture(stone), STONE_TILE, {0.55f, 0.55f, 0.55f}, 1.f);
		chamfer(r, 0.4f);
		strokeRect(r, BLACK, 0.5f, 1.f);
		return r;
	}
	fillRect({r.x + 0.5f, r.y - 0.7f, r.w, r.h}, BLACK, BLACK, held ? 0.f : 0.45f);
	if (held)
		r.y -= TILE_SINK;
	const float light = held ? 0.8f : hovered ? 1.15f : 1.f;
	tiled(r, picture(stone), STONE_TILE, {light, light, light}, 1.f);
	chamfer(r, held ? 0.5f : 1.f);
	tileFrame(r, style, hovered);
	return r;
}
} // namespace

Rect tile(Rect r, TileStyle style, bool hovered, bool held) {
	if (hasOwn(Picture::Stone))
		return stoneTile(r, style, hovered, held);
	if (style == TileStyle::Disabled) {
		field(r, 0.7f, {0.85f, 0.83f, 0.8f});
		strokeRect(r, WOOD_LIGHT, 0.8f, 1.f);
		return r;
	}
	fillRect({r.x + 0.5f, r.y - 0.7f, r.w, r.h}, BLACK, BLACK, held ? 0.f : 0.35f);
	if (held)
		r.y -= TILE_SINK;
	if (hovered)
		ring(r, 1.8f, ORNAMENT_RED, 0.35f, 0.f);
	const bool red = style == TileStyle::Red;
	if (red) {
		const Color top = held ? ORNAMENT_RED_DARK : hovered ? mix(ORNAMENT_RED, ORNAMENT_WHITE, 0.2f) : ORNAMENT_RED;
		fillRect(r, top, ORNAMENT_RED_DARK, 1.f);
	} else {
		field(r, 1.f, held ? Color{0.85f, 0.83f, 0.8f} : Color{1.f, 1.f, 1.f});
		fillRect(r, {1.f, 1.f, 1.f}, BLACK, hovered ? 0.f : 0.08f); // a little shade towards the bottom
	}
	if (!held) // top highlight
		fillRect({r.x, r.y + r.h - 1.f, r.w, 1.f}, {1, 1, 1}, {1, 1, 1}, hovered ? 0.3f : 0.15f);
	tileFrame(r, style, hovered);
	return r;
}

void tileFrame(const Rect& r, TileStyle style, bool hovered) {
	if (hasOwn(Picture::Stone)) { // the joint round a block; a light rim while pointed
		strokeRect(r, BLACK, 0.6f, 1.f);
		if (hovered)
			strokeRect(r.inset(0.15f), palette().ink, 0.75f, 1.5f);
		return;
	}
	strokeRect(r, hovered ? ORNAMENT_RED : WOOD, 1.f, hovered || style == TileStyle::Red ? 2.5f : 1.5f);
	if (style == TileStyle::Red)
		strokeRect(r.inset(0.8f), ORNAMENT_WHITE, 0.7f, 1.f);
}

Rect iconWell(const Rect& tile, float inset) {
	float size = tile.h - 2 * inset;
	return {tile.x + inset, tile.y + inset, size, size};
}

void atlasIcon(const Rect& r, int textureId, int cell, int columns, int rows, Color tint) {
	const float w = 1.f / static_cast<float>(columns);
	const float h = 1.f / static_cast<float>(rows);
	const float u = w * static_cast<float>(cell % columns);
	const int row = cell / columns;
	const float v = 1.f - h * static_cast<float>(row + 1); // the PNG's first row is the top
	texturedRect(r, textureId, tint, u, v, u + w, v + h);
}

void texturedRect(const Rect& r, int textureId, Color tint, float u0, float v0, float u1, float v1, float alpha) {
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(textureId));
	Batch& b = batch(DefaultShader::Kind::Texture);
	b.colour(tint.r, tint.g, tint.b, alpha);
	b.begin(Primitive::Quads);
	b.texCoord(u0, v0);
	b.vertex(r.x, r.y);
	b.texCoord(u1, v0);
	b.vertex(r.x + r.w, r.y);
	b.texCoord(u1, v1);
	b.vertex(r.x + r.w, r.y + r.h);
	b.texCoord(u0, v1);
	b.vertex(r.x, r.y + r.h);
	b.end();
}

void text(Font& font, float x, float y, const char* str, Color c, float alpha) {
	glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
	font.draw(x, y, str, {alpha, alpha, alpha, 1.f});
	glBlendFunc(GL_ONE, GL_ONE);
	font.draw(x, y, str, {c.r * alpha, c.g * alpha, c.b * alpha, 1.f}, alpha); // the PlayStation symbols tinted
}

void textCentered(Font& font, float cx, float y, const char* str, Color c, float alpha) {
	text(font, cx - font.TextWidth(str) / 2, y, str, c, alpha);
}

float textMiddleY(const Font& font, float cy) { return cy - font.Baseline() - font.CapHeight() / 2; }

void textMiddle(Font& font, float x, float cy, const char* str, Color c, float alpha) {
	text(font, x, textMiddleY(font, cy), str, c, alpha);
}

void textCenteredIn(Font& font, const Rect& r, const char* str, Color c, float alpha) {
	textCentered(font, r.cx(), textMiddleY(font, r.cy()), str, c, alpha);
}

void scrollMarks(Font& font, const Rect& panel, bool above, bool below) {
	const float x = panel.x + panel.w - 4.f;
	if (above)
		textMiddle(font, x, panel.y + panel.h - 2.5f, "^", palette().inkDim);
	if (below)
		textMiddle(font, x, panel.y + 2.5f, "v", palette().inkDim);
}

std::vector<std::string> wrap(const Font& font, const std::string& text, float width) {
	std::vector<std::string> lines;
	std::string line;
	size_t pos = 0;
	while (pos < text.size()) {
		size_t end = text.find(' ', pos);
		if (end == std::string::npos)
			end = text.size();
		std::string word = text.substr(pos, end - pos);
		pos = end + 1;
		if (word.empty())
			continue;
		std::string candidate = line;
		if (!candidate.empty())
			candidate += ' ';
		candidate += word;
		if (!line.empty() && font.TextWidth(candidate.c_str()) > width) {
			lines.push_back(line);
			line = word;
		} else {
			line = candidate;
		}
	}
	if (!line.empty())
		lines.push_back(line);
	return lines;
}

void beginShapes() {
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void beginText() { glEnable(GL_BLEND); }

} // namespace ui
