#include "item_info_view.h"
#include "../core/dialog_layout.h"
#include "../render/ui_draw.h"
#include "../world/tables.h"
#include <algorithm>
#include <string>
#include <vector>

using ui::Rect;

namespace {

// A line of the right column: its font and its height; empty text: a gap.
struct Line {
	Font* font = nullptr;
	std::string text;
	float h = 0.f;
};

// The type, the numbers and the texts, wrapped to `width`.
std::vector<Line> linesOf(ItemInfoFonts& fonts, const ItemInfoBox& box, float width) {
	std::vector<Line> lines;
	const auto add = [&](Font& font, const std::string& text, float h) {
		for (std::string& line : ui::wrap(font, text, width))
			lines.push_back({&font, std::move(line), h});
	};
	const auto gap = [&] { lines.push_back({&fonts.text, {}, ui::ITEM_INFO_GAP}); };
	add(fonts.line, "Type: " + box.type, ui::ITEM_INFO_LINE);
	for (const std::string& line : box.lines)
		add(fonts.line, line, ui::ITEM_INFO_LINE);
	for (const std::string& hint : box.hints) {
		gap();
		add(fonts.text, hint, ui::ITEM_INFO_TEXT);
	}
	if (!box.description.empty()) {
		gap();
		add(fonts.text, box.description, ui::ITEM_INFO_TEXT);
	}
	for (const std::string& paragraph : box.reading) {
		gap();
		add(fonts.text, paragraph, ui::ITEM_INFO_TEXT);
	}
	return lines;
}

void loadFonts(ItemInfoFonts& fonts) {
	if (fonts.generation == ui::bodyFontGeneration())
		return;
	fonts.name.LoadTrueType(ui::DEJAVU_FONT, ui::ITEM_INFO_NAME_FONT, 0.05f);
	ui::loadBodyFont(fonts.line, ui::ITEM_INFO_LINE_FONT, 0.08f);
	ui::loadBodyFont(fonts.text, ui::ITEM_INFO_TEXT_FONT, 0.07f);
	fonts.generation = ui::bodyFontGeneration();
}

float heightOf(const std::vector<Line>& lines) {
	float h = 0.f;
	for (const Line& line : lines)
		h += line.h;
	return h;
}

} // namespace

void drawItemInfo(
	ItemInfoFonts& fonts,
	ItemIcons& icons,
	ItemPictures& pictures,
	const Tables& tables,
	const Item& item,
	const ItemInfoBox& box
) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr || !ui::infoHeld())
		return;
	loadFonts(fonts);
	const ItemCells cells = pictures.dollCells(*row); // the whole picture's
	const ui::InfoSigns signs = icons.signs(tables, *row);
	const float signsH = ui::signsHeight(signs);
	// The usual width; a long text (a letter), which would make it tall, takes the wide box.
	std::vector<Line> lines = linesOf(fonts, box, ui::itemInfoTextW(ui::ITEM_INFO_W));
	ui::ItemInfoLayout l = ui::itemInfoLayout(ui::ITEM_INFO_W, heightOf(lines), signsH, cells.w, cells.h);
	if (l.page.h > ui::ITEM_INFO_TALL) {
		lines = linesOf(fonts, box, ui::itemInfoTextW(ui::ITEM_INFO_WIDE));
		l = ui::itemInfoLayout(ui::ITEM_INFO_WIDE, heightOf(lines), signsH, cells.w, cells.h);
	}
	const ui::Palette& ink = ui::palette();
	ui::beginShapes();
	ui::fillRect({l.page.x + 0.7f, l.page.y - 1.f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.45f);
	ui::panel(l.page, 1.f);
	ui::field(l.field, 1.f);
	ui::strokeRect(l.field, ink.rim, 1.f, 1.f);
	if (const int picture = icons.texture(*row); picture != 0)
		ui::texturedRect(l.picture, picture, item.broken ? ItemIcons::BROKEN_TINT : ItemIcons::WHOLE);
	ui::drawSigns(signs, l.signs.x, l.signs.w, l.signs.y + l.signs.h);
	ui::beginText();
	ui::textCenteredIn(fonts.name, l.title, box.name.c_str(), ink.title);
	const float closer = l.text.h / heightOf(lines); // 1, less for a text longer than the wide box
	float top = l.text.y + l.text.h;
	for (const Line& line : lines) {
		const float h = line.h * closer;
		if (!line.text.empty())
			ui::textMiddle(*line.font, l.text.x, top - h / 2.f, line.text.c_str(), ink.ink);
		top -= h;
	}
	const std::string value = "Value: " + box.value;
	ui::textMiddle(fonts.line, l.value.x, l.value.cy(), value.c_str(), ink.ink);
	if (!box.state.empty())
		ui::textMiddle(
			fonts.line,
			l.value.x + fonts.line.TextWidth(value.c_str()) + 6.f,
			l.value.cy(),
			box.state.c_str(),
			ink.inkRed
		);
	ui::beginShapes();
}
