#include "skill_info_view.h"
#include "../core/dialog_layout.h"
#include "../render/ui_draw.h"
#include <algorithm>
#include <string>
#include <vector>

namespace {

struct Line {
	std::string label, text; // both empty: a gap
	float x = 0.f; // the text's, from the column's left edge
	float h = 0.f;
	ui::Color colour;
};

ui::Color colourOf(RankReach reach) {
	const ui::Palette& ink = ui::palette();
	switch (reach) {
	case RankReach::Promotion:
		return ink.inkOrange;
	case RankReach::Never:
		return ink.inkRed;
	case RankReach::Open:
		break;
	}
	return ink.ink;
}

// The description, a line per rank (its text wrapped in a column right of the labels) and the bonus.
std::vector<Line> linesOf(const Font& font, const SkillInfoBox& box) {
	constexpr float LABEL_GAP = 2.f;
	const ui::Color ink = ui::palette().ink;
	std::vector<Line> lines;
	const auto gap = [&] { lines.push_back({{}, {}, 0.f, ui::SKILL_INFO_GAP, ink}); };
	for (std::string& text : ui::wrap(font, box.description, ui::SKILL_INFO_TEXT_W))
		lines.push_back({{}, std::move(text), 0.f, ui::ITEM_INFO_LINE, ink});
	gap();
	float column = 0.f;
	for (const SkillInfoBox::Line& rank : box.ranks)
		column = std::max(column, font.TextWidth(rank.label.c_str()) + LABEL_GAP);
	for (const SkillInfoBox::Line& rank : box.ranks) {
		std::string label = rank.label;
		for (std::string& text : ui::wrap(font, rank.text, ui::SKILL_INFO_TEXT_W - column)) {
			lines.push_back({label, std::move(text), column, ui::ITEM_INFO_LINE, colourOf(rank.reach)});
			label.clear();
		}
	}
	if (!box.bonus.empty()) {
		gap();
		lines.push_back({{}, box.bonus, 0.f, ui::ITEM_INFO_LINE, ink});
	}
	return lines;
}

} // namespace

void drawSkillInfo(ItemInfoFonts& fonts, const SkillInfoBox& box) {
	if (!ui::infoHeld())
		return;
	loadInfoFonts(fonts);
	const std::vector<Line> lines = linesOf(fonts.line, box);
	float textH = 0.f;
	for (const Line& line : lines)
		textH += line.h;
	const ui::SkillInfoLayout l = ui::skillInfoLayout(textH);
	drawInfoFrame(l.page, l.field);
	ui::beginText();
	ui::textCenteredIn(fonts.name, l.title, box.name.c_str(), ui::palette().title);
	const float closer = l.text.h / textH; // 1, less for lines taller than the space above the party bar
	float top = l.text.y + l.text.h;
	for (const Line& line : lines) {
		const float h = line.h * closer;
		if (!line.label.empty())
			ui::textMiddle(fonts.line, l.text.x, top - h / 2.f, line.label.c_str(), line.colour);
		if (!line.text.empty())
			ui::textMiddle(fonts.line, l.text.x + line.x, top - h / 2.f, line.text.c_str(), line.colour);
		top -= h;
	}
	ui::beginShapes();
}
