#include "font.h"
#include "gl/batch.h"
#include "gl/matrix_stack.h"
#include "textures.h"
#include "truetype.h"
#include <string.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "../core/logger.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../../external/stb/stb_image.h"
#pragma GCC diagnostic pop

namespace {
constexpr int GRID = 10; // the font sheet is 10 x 10 cells
constexpr unsigned char INK_LEVEL = 60; // brighter than this counts as glyph
constexpr float SPACE_WIDTH = 0.28f; // of the glyph size, the space cell is empty

constexpr int SHEET_GLYPHS = SHEET_CELLS;

// Left and right inked column of every glyph cell, as fractions of the cell width.
// Returns false when the sheet cannot be read (the font stays monospaced).
bool measureGlyphs(const char* filename, int glyphs, float* left, float* right) {
	int width = 0;
	int height = 0;
	int channels = 0;
	stbi_set_flip_vertically_on_load_thread(0); // per thread, as Texture::Decode sets it
	unsigned char* data = stbi_load(filename, &width, &height, &channels, 1);
	if (data == nullptr)
		return false;

	int cellW = width / GRID;
	int cellH = height / GRID;
	for (int glyph = 0; glyph < glyphs; glyph++) {
		int x0 = (glyph % GRID) * cellW;
		int y0 = (glyph / GRID) * cellH;
		int first = cellW;
		int last = -1;
		for (int x = 0; x < cellW; x++)
			for (int y = 0; y < cellH; y++)
				if (data[(y0 + y) * width + x0 + x] > INK_LEVEL) {
					first = first < x ? first : x;
					last = x;
					break;
				}
		left[glyph] = last < 0 ? 0.f : static_cast<float>(first) / static_cast<float>(cellW);
		right[glyph] = last < 0 ? 0.f : static_cast<float>(last + 1) / static_cast<float>(cellW);
	}
	stbi_image_free(data);
	return true;
}
} // namespace

struct FontSheet {
	Texture texture;
	bool measured = false; // left / right hold the glyph edges (measureGlyphs)
	float left[SHEET_GLYPHS] = {};
	float right[SHEET_GLYPHS] = {};
};

namespace {
// The sheet of a font file and filter, loaded on first use and kept while a font holds it.
std::shared_ptr<const FontSheet> loadSheet(const char* filename, TexFilter filter) {
	static std::map<std::pair<std::string, TexFilter>, std::weak_ptr<const FontSheet>> sheets;
	std::weak_ptr<const FontSheet>& cached = sheets[{filename, filter}];
	if (auto shared = cached.lock())
		return shared;
	auto sheet = std::make_shared<FontSheet>();
	if (!sheet->texture.LoadPNG(filename, filter))
		LOG_ERRORF("graphics", "Could not load font texture: %s", filename);
	sheet->measured = measureGlyphs(filename, SHEET_GLYPHS, sheet->left, sheet->right);
	cached = sheet;
	return sheet;
}
} // namespace

Font::Font() {}

namespace {
// A glyph's colour: the text's, or a PlayStation symbol's own times tint.
void glyphColour(Batch& batch, int glyph, const std::array<float, 4>& colour, float tint) {
	const std::array<float, 3>* own = tint > 0.f ? padGlyphTint(glyph) : nullptr;
	if (own != nullptr)
		batch.colour((*own)[0] * tint, (*own)[1] * tint, (*own)[2] * tint, colour[3]);
	else
		batch.colour(colour[0], colour[1], colour[2], colour[3]);
}
} // namespace

void Font::draw(float x, float y, const char* text, const std::array<float, 4>& colour, float tint) {
	if (face) {
		drawTrueType(x, y, text, colour, tint);
		return;
	}
	if (text == nullptr || *text == '\0' || !sheet)
		return;
	static Batch batch;
	batch.style.kind = DefaultShader::Kind::Texture;
	sheet->texture.Bind();
	// The legacy font was a display list a glyph, called with the model view loaded with glTranslatef(x, y, 1) and
	// moved by glTranslatef(advance, 0, 0) after each glyph. Here each corner is transformed on the CPU by the
	// projection times that glyph's matrix (Mat4 rounds as the GL did: the render snapshots match), and the whole text
	// is drawn in one batch under identity matrices, which keep the corners as they are.
	const Mat4 projection = gProj.top();
	float pen = x;
	batch.colour(colour[0], colour[1], colour[2], colour[3]);
	batch.begin(Primitive::Triangles);
	for (const char* c = text; *c != '\0';) {
		const Decoded next = decodeUtf8(c);
		c += next.length;
		const int glyph = glyphOf(next.codePoint);
		if (glyph < 0 || glyph >= SHEET_GLYPHS_DRAWN) // no display list: glCallLists drew and moved nothing
			continue;
		glyphColour(batch, glyph, colour, tint);
		const Mat4 mvp = projection * Mat4::translation(pen, y, 1.f);
		const float left = shift[glyph];
		const Cell& cell = cells[glyph];
		// The cell's corners bottom left, bottom right, top right, top left; a turned glyph (a d-pad arrow) shows
		// at each corner the one that many places back.
		const float uv[4][2] = {{cell.u0, cell.v0}, {cell.u1, cell.v0}, {cell.u1, cell.v1}, {cell.u0, cell.v1}};
		auto at = [&](int corner) { return uv[(corner - cell.turns + 4) % 4]; };
		const float corners[4][4] = {
			{at(0)[0], at(0)[1], left, 0.f},
			{at(1)[0], at(1)[1], left + quad, 0.f},
			{at(2)[0], at(2)[1], left + quad, quad},
			{at(3)[0], at(3)[1], left, quad},
		};
		// A display list's quad a, b, c, d as Mesa compiled it: a, b, d and b, c, d (not the a, b, c / a, c, d of an
		// immediate GL_QUADS, Batch's Quads), so the text rasterises as before.
		for (const int k : {0, 1, 3, 1, 2, 3}) {
			const float* q = corners[k];
			const Vec4 clip = mvp * Vec4{q[2], q[3], 0.f, 1.f};
			batch.texCoord(q[0], q[1]);
			batch.vertex(clip.x, clip.y, clip.z);
		}
		pen = advance[glyph] + pen;
	}
	gProj.push();
	gProj.loadIdentity();
	gMv.push();
	gMv.loadIdentity();
	batch.end();
	gMv.pop();
	gProj.pop();
}

// A GlyphBitmaps on the GPU: an RGBA texture with each channel the coverage (white ink on black for ui::text's
// cut-out and add passes).
struct GlyphAtlas {
	Texture texture;
	GlyphBitmaps layout; // its coverage is dropped after the upload
	float emPx = 0.f;
};

namespace {
// `face` baked at `emPx` and uploaded, shared per face and pixel size. The last ATLASES used stay: one font drawn in
// two canvases of a different scale (the HUD's body text) switches between two atlases every frame; after a resize the
// old sizes drop out.
std::shared_ptr<const GlyphAtlas> glyphAtlas(const std::shared_ptr<TrueTypeFace>& face, float emPx) {
	constexpr size_t ATLASES = 16;
	struct Entry {
		std::shared_ptr<TrueTypeFace> face; // keeps the key's face alive
		std::shared_ptr<const GlyphAtlas> atlas;
		unsigned long lastUse = 0;
	};
	static std::map<std::pair<const TrueTypeFace*, float>, Entry> atlases;
	static unsigned long uses = 0;
	Entry& entry = atlases[{face.get(), emPx}];
	entry.lastUse = ++uses;
	if (entry.atlas)
		return entry.atlas;
	auto atlas = std::make_shared<GlyphAtlas>();
	atlas->emPx = emPx;
	atlas->layout = face->Bake(emPx);
	std::vector<unsigned char> rgba(atlas->layout.coverage.size() * 4);
	for (size_t i = 0; i < atlas->layout.coverage.size(); i++)
		std::fill_n(rgba.begin() + static_cast<ptrdiff_t>(i * 4), 4, atlas->layout.coverage[i]);
	atlas->texture.LoadPixels(rgba.data(), atlas->layout.width, atlas->layout.height, TexFilter::Flat);
	atlas->texture.ClampToEdge();
	atlas->layout.coverage = {};
	LOG_INFOF("graphics", "Glyph atlas: %.2f px an em, %dx%d", atlas->emPx, atlas->layout.width, atlas->layout.height);
	entry.face = face;
	entry.atlas = atlas;
	if (atlases.size() > ATLASES)
		atlases.erase(std::ranges::min_element(atlases, {}, [](const auto& e) { return e.second.lastUse; }));
	return atlas;
}

// The canvas point (x, y) of gProj's ortho in window pixels (the viewport's), and its depth in clip space.
struct PixelPoint {
	float x, y, z;
};
PixelPoint toWindow(const Mat4& projection, const int viewport[4], float x, float y) {
	const Vec4 clip = projection * Vec4{x, y, 1.f, 1.f};
	return {
		static_cast<float>(viewport[0]) + (clip.x / clip.w + 1.f) * 0.5f * static_cast<float>(viewport[2]),
		static_cast<float>(viewport[1]) + (clip.y / clip.w + 1.f) * 0.5f * static_cast<float>(viewport[3]),
		clip.z / clip.w,
	};
}
} // namespace

void Font::drawTrueType(float x, float y, const char* text, const std::array<float, 4>& colour, float tint) {
	if (text == nullptr || *text == '\0')
		return;
	GLint viewport[4] = {};
	glGetIntegerv(GL_VIEWPORT, viewport);
	if (viewport[2] <= 0 || viewport[3] <= 0)
		return;
	const Mat4 projection = gProj.top();
	const PixelPoint origin = toWindow(projection, viewport, x, y);
	const float pxPerUnit = std::abs(toWindow(projection, viewport, x, y + 1.f).y - origin.y);
	// The atlas for this pixel size, baked on its first use (a quarter pixel apart is the same).
	const float emPx = std::round(em * pxPerUnit * 4.f) / 4.f;
	if (emPx < 1.f)
		return;
	if (!atlas || atlas->emPx != emPx)
		atlas = glyphAtlas(face, emPx);
	const GlyphBitmaps& layout = atlas->layout;
	if (layout.width <= 0 || layout.height <= 0)
		return;
	static Batch batch;
	batch.style.kind = DefaultShader::Kind::Texture;
	atlas->texture.Bind();
	// Every glyph on whole pixels: the baseline row rounded once, each pen position rounded on its own (the pen itself
	// runs on the canvas advances, so the text is as wide as TextWidth says).
	const float baseline = std::round(toWindow(projection, viewport, x, y + Baseline()).y);
	const float toNdcX = 2.f / static_cast<float>(viewport[2]);
	const float toNdcY = 2.f / static_cast<float>(viewport[3]);
	const auto vx = static_cast<float>(viewport[0]);
	const auto vy = static_cast<float>(viewport[1]);
	const auto texW = static_cast<float>(layout.width);
	const auto texH = static_cast<float>(layout.height);
	float pen = x;
	int previous = -1;
	batch.colour(colour[0], colour[1], colour[2], colour[3]);
	batch.begin(Primitive::Triangles);
	for (const char* c = text; *c != '\0';) {
		const Decoded next = decodeUtf8(c);
		c += next.length;
		const int glyph = glyphOf(next.codePoint);
		if (glyph < 0 || glyph >= GLYPHS)
			continue;
		if (previous >= 0)
			pen += face->Kerning(previous, glyph) * em;
		previous = glyph;
		glyphColour(batch, glyph, colour, tint);
		const BakedGlyph& g = layout.glyphs[static_cast<size_t>(glyph)];
		if (g.width > 0 && g.height > 0) {
			const float left = std::round(toWindow(projection, viewport, pen, y).x) + static_cast<float>(g.left);
			const float top = baseline + static_cast<float>(g.top);
			const float x0 = (left - vx) * toNdcX - 1.f;
			const float x1 = (left + static_cast<float>(g.width) - vx) * toNdcX - 1.f;
			const float y1 = (top - vy) * toNdcY - 1.f;
			const float y0 = (top - static_cast<float>(g.height) - vy) * toNdcY - 1.f;
			const float u0 = static_cast<float>(g.x) / texW;
			const float u1 = static_cast<float>(g.x + g.width) / texW;
			const float t0 = static_cast<float>(g.y) / texH; // the bitmap's top row
			const float t1 = static_cast<float>(g.y + g.height) / texH;
			const float corners[4][4] = {{u0, t1, x0, y0}, {u1, t1, x1, y0}, {u1, t0, x1, y1}, {u0, t0, x0, y1}};
			for (const int k : {0, 1, 3, 1, 2, 3}) {
				batch.texCoord(corners[k][0], corners[k][1]);
				batch.vertex(corners[k][2], corners[k][3], origin.z);
			}
		}
		pen += advance[glyph];
	}
	gProj.push();
	gProj.loadIdentity();
	gMv.push();
	gMv.loadIdentity();
	batch.end();
	gMv.pop();
	gProj.pop();
}

float Font::TextWidth(const char* text) const {
	float width = 0.f;
	int previous = -1;
	for (const char* c = text; *c != '\0';) {
		const Decoded next = decodeUtf8(c);
		c += next.length;
		const int glyph = glyphOf(next.codePoint);
		if (glyph < 0 || glyph >= (face ? GLYPHS : SHEET_GLYPHS_DRAWN))
			continue;
		if (face && previous >= 0)
			width += face->Kerning(previous, glyph) * em;
		previous = glyph;
		width += advance[glyph];
	}
	return width;
}

void Font::LoadTrueType(const char filename[], float size, float spacing) {
	sheet.reset();
	atlas.reset();
	face = TrueTypeFace::Open(filename);
	quad = size;
	if (!face) {
		em = 0.f;
		return;
	}
	// The em that gives 'H' a sheet font's cap height at this size.
	em = CapHeight() / face->CapHeight();
	// The face's advances run wider than a sheet's inked widths (side bearings): this much tighter, the lines are as
	// long as with the DejaVu sheet the screens were laid out with (measured over the game's texts).
	constexpr float TRACKING = -0.055f; // of the em
	for (int glyph = 0; glyph < GLYPHS; glyph++)
		advance[glyph] = (face->Advance(glyph) + TRACKING) * em + spacing;
}
void Font::Load(const char filename[], float size, float spacing, bool proportional) {
	Load(filename, size, spacing, proportional, TexFilter::Flat);
}
void Font::Load(const char filename[], float size, float spacing, bool proportional, TexFilter filter) {

	face.reset();
	atlas.reset();
	sheet = loadSheet(filename, filter);
	const float* left = sheet->left;
	const float* right = sheet->right;
	if (proportional && !sheet->measured) {
		LOG_ERRORF("graphics", "Could not measure font glyphs: %s", filename);
		proportional = false;
	}
	// Monospaced fonts keep their historic whole-unit quads.
	quad = proportional ? size : static_cast<float>(static_cast<int>(size));
	for (int glyph = 0; glyph < SHEET_GLYPHS_DRAWN; glyph++) { // the letters past them stay empty (never drawn)
		const auto [at, turns] = sheetCell(glyph);
		const float cx = static_cast<float>(at % GRID) / 10.0f; // the cell's left edge in the sheet
		const int row = at / GRID;
		const float cy = static_cast<float>(row) / 10.0f; // its top edge, from the sheet's top
		cells[glyph] = {cx, cx + 0.1f, 1.0f - cy - 0.1f, 1.0f - cy, turns};
		shift[glyph] = proportional ? -left[at] * size : 0.f;
		advance[glyph] = size / 2 + spacing;
		if (proportional)
			advance[glyph] = (right[at] > left[at] ? (right[at] - left[at]) * size : SPACE_WIDTH * size) + spacing;
	}
}
Font::~Font() = default;
