#include "monster_info_view.h"
#include "../core/dialog_layout.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/ui_draw.h"
#include <algorithm>
#include <cstddef>

using ui::Rect;

namespace {

constexpr float TURN_DEG_PER_SECOND = 30.f; // the picture's slow turn
constexpr float PAD = 1.5f; // a field's edge to its text
constexpr float MARK_H = 3.6f; // the mark's label on the picture
// The model viewer's light (tools/model-viewer): the party's colour in front of the model, on the camera's side.
constexpr Lighting::LightDef PICTURE_LIGHT = {Lighting::PLAYER.r, Lighting::PLAYER.g, Lighting::PLAYER.b, 5.f, 0.f};
constexpr float PICTURE_LIGHT_POS[3] = {0.35f, 0.9f, 1.2f};

// The picture rect (canvas units) as GL's viewport (pixels, y up) in a w x h window.
void viewportOf(const Rect& area, const Rect& r, int w, int h, int out[4]) {
	int x0 = 0, yTop = 0, x1 = 0, yBottom = 0;
	ui::toWindow(area, w, h, r.x, r.y + r.h, x0, yTop);
	ui::toWindow(area, w, h, r.x + r.w, r.y, x1, yBottom);
	out[0] = x0;
	out[1] = h - yBottom;
	out[2] = std::max(1, x1 - x0);
	out[3] = std::max(1, yBottom - yTop);
}

// The model in its square: its own perspective and light, the depth cleared under it only.
void drawPicture(const MonsterInfoView::Picture& picture, const int vp[4], int w, int h, int nowMs) {
	glEnable(GL_SCISSOR_TEST);
	glScissor(vp[0], vp[1], vp[2], vp[3]);
	glClear(GL_DEPTH_BUFFER_BIT);
	glDisable(GL_SCISSOR_TEST);
	glViewport(vp[0], vp[1], vp[2], vp[3]);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	gProj.load(Mat4::perspective(40.0, static_cast<double>(vp[2]) / static_cast<double>(vp[3]), 0.1, 20.0));
	gMv.loadIdentity();
	gMv.translate(0.f, -0.45f, -1.9f);
	gMv.rotate(12.f, 1.f, 0.f, 0.f); // a little from above
	Lighting::Atmosphere air; // no sun, no fog: the square is its own room
	air.ambient[0] = air.ambient[1] = air.ambient[2] = 0.35f;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	Lighting::add(PICTURE_LIGHT_POS[0], PICTURE_LIGHT_POS[1], PICTURE_LIGHT_POS[2], PICTURE_LIGHT, 0);
	Lighting::commit();
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	picture(static_cast<float>(nowMs) / 1000.f * TURN_DEG_PER_SECOND);
	Lighting::end();
	glViewport(0, 0, w, h);
	glDisable(GL_DEPTH_TEST);
}

// Label left, value right, a line each from the field's top.
void lines(Font& font, const Rect& field, float top, const std::vector<MonsterInfoLine>& rows) {
	const ui::Palette& ink = ui::palette();
	float cy = top - ui::MONSTER_INFO_LINE / 2;
	for (const MonsterInfoLine& row : rows) {
		ui::textMiddle(font, field.x + PAD, cy, row.label.c_str(), ink.inkDim);
		const float vw = font.TextWidth(row.value.c_str());
		ui::textMiddle(font, field.x + field.w - PAD - vw, cy, row.value.c_str(), ink.ink);
		cy -= ui::MONSTER_INFO_LINE;
	}
}

} // namespace

void MonsterInfoView::draw(const MonsterInfo& info, const Picture& picture, int w, int h, int nowMs) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	const ui::MonsterInfoLayout l = ui::monsterInfoLayout(
		static_cast<int>(info.numbers.size()),
		static_cast<int>(info.resistances.size())
	);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, w, h);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::fillRect({l.page.x + 1.f, l.page.y - 1.2f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.4f); // its shadow
	ui::panel(l.page, 1.f);
	const float titleW = title_.TextWidth(info.name.c_str()) + 8.f;
	const Rect label = {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h};
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	// Unknown without See Life (plan magic-normal-spells): the bar stays empty.
	const float share = info.healthKnown ? static_cast<float>(info.health) / static_cast<float>(info.healthMax) : 0.f;
	ui::fillRect(l.health, ui::BAR_EMPTY, ui::BAR_EMPTY, 1.f);
	if (share > 0.f) {
		const ui::Color c = ui::healthColour(share);
		ui::fillRect({l.health.x, l.health.y, l.health.w * std::min(share, 1.f), l.health.h}, c, c, 1.f);
	}
	ui::strokeRect(l.health, ui::WOOD, 1.f, 1.f);
	ui::fillRect(l.picture, {0.06f, 0.05f, 0.05f}, {0.02f, 0.02f, 0.02f}, 1.f);
	for (const Rect& r : {l.effects, l.numbers, l.resistances}) {
		ui::field(r, 1.f);
		ui::strokeRect(r, ui::WOOD_LIGHT, 1.f, 1.f);
	}
	int vp[4];
	viewportOf(area, l.picture, w, h, vp);
	drawPicture(picture, vp, w, h, nowMs);
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::strokeRect(l.picture, ui::WOOD, 1.f, 1.5f);
	const Rect mark =
		{l.picture.x + 1.f, l.picture.y + l.picture.h - 1.f - MARK_H, 0.f, MARK_H}; // its width: the text's
	const float markW = small_.TextWidth(info.mark.c_str()) + 2.f * PAD;
	if (!info.mark.empty()) { // plan monthly-bounties
		ui::field({mark.x, mark.y, markW, mark.h}, 1.f);
		ui::strokeRect({mark.x, mark.y, markW, mark.h}, ui::WOOD_LIGHT, 1.f, 1.f);
	}
	ui::beginText();
	if (!info.mark.empty())
		ui::textMiddle(small_, mark.x + PAD, mark.cy(), info.mark.c_str(), ui::palette().inkRed);
	const ui::Palette& ink = ui::palette();
	ui::textCenteredIn(title_, label, info.name.c_str(), ink.ink);
	lines(small_, l.numbers, l.numbers.y + l.numbers.h - PAD, info.numbers);
	const float top = l.resistances.y + l.resistances.h - PAD;
	ui::textMiddle(small_, l.resistances.x + PAD, top - ui::MONSTER_INFO_LINE / 2, "Resistances", ink.ink);
	lines(small_, l.resistances, top - ui::MONSTER_INFO_LINE, info.resistances);
	float cy = l.effects.y + l.effects.h - PAD - ui::MONSTER_INFO_LINE / 2;
	ui::textMiddle(small_, l.effects.x + PAD, cy, "Effects", ink.ink);
	if (info.effects.empty()) // not known: "?" (plan identify-monster)
		ui::textMiddle(
			small_,
			l.effects.x + PAD + 2.f,
			cy - ui::MONSTER_INFO_LINE,
			info.effectsKnown ? "None" : "?",
			ink.inkDim
		);
	for (const std::string& e : info.effects) {
		cy -= ui::MONSTER_INFO_LINE;
		ui::textMiddle(small_, l.effects.x + PAD + 2.f, cy, e.c_str(), ink.inkRed);
	}
	ui::endScreen();
}
