#include "dialog_layout.h"

#include <algorithm>
#include <cmath>

namespace ui {

namespace {
constexpr float MARGIN = 3.f; // the page's frame to its parts
constexpr float BAND_H = 2.4f;
constexpr float TITLE_H = 7.f;
constexpr float GAP = 2.f;
constexpr float PICTURE_ASPECT = 1.15f; // width over height
} // namespace

DialogLayout dialogLayout(bool picture, int options) {
	DialogLayout l;
	l.page = picture ? DIALOG_PAGE : QUESTION_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const Rect body = {p.x + MARGIN, p.y + MARGIN, p.w - 2 * MARGIN, l.band.y - GAP - p.y - MARGIN};
	Rect column = body;
	l.picture = {body.x, body.y, 0.f, 0.f};
	if (picture) {
		l.picture = {body.x, body.y, body.h * PICTURE_ASPECT, body.h};
		column = {l.picture.x + l.picture.w + GAP, body.y, body.w - l.picture.w - GAP, body.h};
	}
	const auto n = static_cast<float>(options);
	const float tileW = std::min(DIALOG_TILE_W, (column.w - (n - 1.f) * DIALOG_TILE_GAP) / n); // narrower to fit
	const float total = n * tileW + (n - 1.f) * DIALOG_TILE_GAP;
	float x = column.cx() - total / 2.f;
	for (int i = 0; i < options; i++) {
		l.options.push_back({x, column.y, tileW, DIALOG_TILE_H});
		x += tileW + DIALOG_TILE_GAP;
	}
	const float below = options > 0 ? DIALOG_TILE_H + GAP : 0.f;
	l.text = {column.x, column.y + below, column.w, column.h - below};
	return l;
}

RestLayout restLayout(int options) {
	RestLayout l;
	l.page = DIALOG_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const Rect body = {p.x + MARGIN, p.y + MARGIN, p.w - 2 * MARGIN, l.band.y - GAP - p.y - MARGIN};
	const auto n = static_cast<float>(std::max(options, 1));
	const float tileW = std::min(DIALOG_TILE_W, (body.w - (n - 1.f) * DIALOG_TILE_GAP) / n);
	const float total = n * tileW + (n - 1.f) * DIALOG_TILE_GAP;
	float x = body.cx() - total / 2.f;
	for (int i = 0; i < options; i++) {
		l.options.push_back({x, body.y, tileW, DIALOG_TILE_H});
		x += tileW + DIALOG_TILE_GAP;
	}
	const float top = body.y + DIALOG_TILE_H + GAP;
	const float side = body.y + body.h - top;
	l.sky = {body.x, top, side, side};
	l.text = {body.x + side + GAP, top, body.w - side - GAP, side};
	return l;
}

int dialogOptionAt(const DialogLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.options.size(); i++)
		if (layout.options[i].contains(x, y))
			return static_cast<int>(i);
	return -1;
}

namespace {

constexpr float CARD_FACE = 26.f; // a person's portrait, a side
constexpr float CARD_LABEL_H = 5.f;
constexpr float CARD_GAP = 2.f;
constexpr float TALK_TILE_W = 21.f;

// A slot's width across `areaW`: TALK_ROW_TILES of them and their gaps, at most TALK_TILE_W.
float slotWidth(float areaW) {
	return std::min(TALK_TILE_W, (areaW - (TALK_ROW_TILES - 1) * DIALOG_TILE_GAP) / TALK_ROW_TILES);
}

float tilesHeight(int rows) {
	const auto r = static_cast<float>(rows);
	return rows > 0 ? r * DIALOG_TILE_H + (r - 1.f) * DIALOG_TILE_GAP : 0.f;
}

// The titles' page in `area` (its width; the rows from its top down): the tiles, what each takes, the page.
void placeTiles(TalkLayout& l, const Rect& area, const std::vector<TalkTitle>& titles, int page) {
	const float w = slotWidth(area.w);
	std::vector<int> spans;
	spans.reserve(titles.size());
	for (const TalkTitle& t : titles)
		spans.push_back(talkSpan(t, w));
	const std::vector<std::vector<TalkSlot>> pages = talkPages(spans);
	l.tiles = area;
	l.tilePages = std::max(static_cast<int>(pages.size()), 1);
	l.tilePage = std::clamp(page, 0, l.tilePages - 1);
	if (pages.empty())
		return;
	for (const TalkSlot& s : pages[static_cast<size_t>(l.tilePage)]) {
		const auto r = static_cast<float>(s.row), c = static_cast<float>(s.col), n = static_cast<float>(s.span);
		l.options.push_back(
			{area.x + c * (w + DIALOG_TILE_GAP),
			 area.y + area.h - DIALOG_TILE_H - r * (DIALOG_TILE_H + DIALOG_TILE_GAP),
			 n * w + (n - 1.f) * DIALOG_TILE_GAP,
			 DIALOG_TILE_H}
		);
		l.taken.push_back(s.option);
	}
}

// The rows the titles take: the most on any page.
int rowsOf(const std::vector<TalkTitle>& titles, float areaW) {
	std::vector<int> spans;
	spans.reserve(titles.size());
	for (const TalkTitle& t : titles)
		spans.push_back(talkSpan(t, slotWidth(areaW)));
	int rows = 0;
	for (const std::vector<TalkSlot>& page : talkPages(spans))
		for (const TalkSlot& s : page)
			rows = std::max(rows, s.row + 1);
	return rows;
}

} // namespace

int talkSpan(const TalkTitle& title, float slotW) {
	return title.text + title.icon + 2 * TALK_TILE_PAD <= slotW ? 1 : 2;
}

std::vector<std::vector<TalkSlot>> talkPages(const std::vector<int>& spans) {
	std::vector<std::vector<TalkSlot>> pages;
	if (spans.empty())
		return pages;
	// The options in rows, a two-slot one to the next row when its row has one left; `rowsWide[r]` slots in row r.
	const auto pack = [&spans](size_t count, const auto& rowsWide, std::vector<std::vector<TalkSlot>>& out) {
		int row = 0, col = 0;
		out.emplace_back();
		for (size_t i = 0; i < count; i++) {
			const int span = std::clamp(spans[i], 1, 2);
			if (col + span > rowsWide(row)) {
				row++;
				col = 0;
			}
			if (row >= TALK_ROWS) {
				out.emplace_back();
				row = 0;
			}
			out.back().push_back({static_cast<int>(i), row, col, span});
			col += span;
		}
	};
	pack(spans.size(), [](int) { return TALK_ROW_TILES; }, pages);
	if (pages.size() == 1)
		return pages;
	// Pages: the last row keeps its last two slots for More and Leave.
	pages.clear();
	const auto leave = static_cast<int>(spans.size()) - 1;
	pack(spans.size() - 1, [](int row) { return row == TALK_ROWS - 1 ? TALK_ROW_TILES - 2 : TALK_ROW_TILES; }, pages);
	for (std::vector<TalkSlot>& page : pages) {
		page.push_back({TALK_MORE, TALK_ROWS - 1, TALK_ROW_TILES - 2, 1});
		page.push_back({leave, TALK_ROWS - 1, TALK_ROW_TILES - 1, 1});
	}
	return pages;
}

namespace {

constexpr float BAR_PAD = 1.5f; // the action bar's edges to its parts
constexpr float BUTTON_GAP = 1.6f, BUTTON_MIN_GAP = 1.f;
constexpr float FIXED_W = 22.f; // Back and Leave
constexpr float FIXED_GAP = 2.5f; // the list to them
constexpr float PERSON_FACE = 13.f;
constexpr float PERSON_LINE = 2.9f; // a line of the name under it
constexpr float PERSON_LABEL_PAD = 0.6f;
constexpr float BOX_BOTTOM_PAD = 2.f; // below a text box's last line, over TALK_TEXT_BOTTOM

// The lowest y for a part from x0 to x1: above the message line when it reaches there.
float bottomFor(const Rect& area, float x0, float x1) {
	const bool byMessage = x1 > area.cx() - MESSAGE_HALF_W && x0 < area.cx() + MESSAGE_HALF_W;
	return std::max(area.y + BAR_PAD, byMessage ? SCREEN_BOTTOM : 0.f);
}

float buttonHeight(const TalkTitle& t, float h) { return t.lines > 1 ? std::max(h, BUTTON_H) : h; }

float buttonGap(float h) {
	return BUTTON_MIN_GAP + (h - BUTTON_MIN_H) / (BUTTON_H - BUTTON_MIN_H) * (BUTTON_GAP - BUTTON_MIN_GAP);
}

// The options from `first` that fit in `room`, h high each: how many.
int fitting(const std::vector<TalkTitle>& titles, int first, int count, float h, float room) {
	float y = 0.f;
	int n = 0;
	for (int i = first; i < count; i++, n++) {
		y += buttonHeight(titles[static_cast<size_t>(i)], h) + (n > 0 ? buttonGap(h) : 0.f);
		if (y > room)
			break;
	}
	return n;
}

// The list's buttons (the first `count` titles) from the top of `area` down: slimmer ones, then pages.
void placeList(TalkLayout& l, const Rect& area, const std::vector<TalkTitle>& titles, int count, int page) {
	float h = BUTTON_H;
	while (h > BUTTON_MIN_H && fitting(titles, 0, count, h, area.h) < count)
		h = std::max(BUTTON_MIN_H, h - 0.25f);
	std::vector<int> starts = {0};
	const bool paged = fitting(titles, 0, count, h, area.h) < count;
	if (paged)
		for (int at = 0; at < count;) {
			at += std::max(1, fitting(titles, at, count, h, area.h - h - buttonGap(h))); // room for More
			if (at < count)
				starts.push_back(at);
		}
	l.tilePages = static_cast<int>(starts.size());
	l.tilePage = std::clamp(page, 0, l.tilePages - 1);
	const auto shown = static_cast<size_t>(l.tilePage);
	const int end = shown + 1 < starts.size() ? starts[shown + 1] : count;
	float y = area.y + area.h;
	const auto place = [&](int option, float height) {
		y -= height;
		l.options.push_back({area.x, y, area.w, height});
		l.taken.push_back(option);
		y -= buttonGap(h);
	};
	for (int i = starts[shown]; i < end; i++)
		place(i, buttonHeight(titles[static_cast<size_t>(i)], h));
	if (paged)
		place(TALK_MORE, h);
}

} // namespace

float actionBarInnerW() { return ACTION_BAR_W - ACTION_BAND_W - 2 * BAR_PAD; }

float buttonTextW(float icon) { return actionBarInnerW() - icon - 2 * TALK_TILE_PAD; }

float personLabelW(int people) {
	const auto n = static_cast<float>(std::max(people, 2));
	return (actionBarInnerW() - (n - 1.f) * PERSON_LABEL_PAD) / n;
}

TalkLayout buildingLayout(
	const Rect& area,
	int people,
	const std::vector<TalkTitle>& titles,
	int fixed,
	int page,
	int labelLines
) {
	TalkLayout l;
	l.page = area;
	l.bar = {area.x + area.w - ACTION_BAR_W, area.y, ACTION_BAR_W, area.h};
	l.picture = {area.x, area.y, area.w - ACTION_BAR_W, area.h};
	l.band = {l.bar.x, l.bar.y, ACTION_BAND_W, l.bar.h};
	l.tiles = l.bar;
	const float x = l.bar.x + ACTION_BAND_W + BAR_PAD, w = actionBarInnerW();
	float top = area.y + area.h - BAR_PAD - BUILDING_TITLE_H;
	l.title = {x, top, w, BUILDING_TITLE_H};
	top -= BAR_PAD;
	if (people > 0) {
		const float slot = personLabelW(people), face = std::min(PERSON_FACE, slot);
		const float label = PERSON_LINE * static_cast<float>(labelLines) + PERSON_LABEL_PAD;
		const auto n = static_cast<float>(people);
		float px = x + (w - n * slot - (n - 1.f) * PERSON_LABEL_PAD) / 2;
		for (int i = 0; i < people; i++) {
			l.people.push_back(
				{{px + (slot - face) / 2, top - face, face, face}, {px, top - face - label, slot, label}}
			);
			px += slot + PERSON_LABEL_PAD;
		}
		top -= face + label + BAR_PAD;
	}
	const int total = static_cast<int>(titles.size()), pinned = std::min(fixed, total);
	const Rect low = {x + (w - FIXED_W) / 2, bottomFor(area, l.bar.x, l.bar.x + l.bar.w), FIXED_W, BUTTON_H};
	const float listFoot = low.y + static_cast<float>(pinned) * (BUTTON_H + BUTTON_GAP) - BUTTON_GAP + FIXED_GAP;
	placeList(l, {x, listFoot, w, top - listFoot}, titles, total - pinned, page);
	for (int i = 0; i < pinned; i++) { // the last at the bottom
		const auto up = static_cast<float>(pinned - 1 - i);
		l.options.push_back({low.x, low.y + up * (BUTTON_H + BUTTON_GAP), low.w, low.h});
		l.taken.push_back(total - pinned + i);
	}
	return l;
}

float textBoxWrap(const Rect& picture) { return picture.w * TEXT_BOX_W - 2 * TALK_TEXT_PAD - TALK_TEXT_MARK_W; }

Rect textBox(const TalkLayout& l, bool heading, float textW, const std::vector<bool>& paragraph) {
	if (paragraph.empty())
		return {l.picture.x, l.picture.y, 0.f, 0.f};
	float lines = 0.f;
	for (size_t i = 1; i < paragraph.size(); i++)
		lines += TALK_TEXT_LINE + (paragraph[i] ? TALK_TEXT_GAP : 0.f);
	const float w = std::min(textW, textBoxWrap(l.picture)) + 2 * TALK_TEXT_PAD + TALK_TEXT_MARK_W;
	const float x = l.picture.x + BAR_PAD, y = bottomFor(l.page, x, x + w);
	const float h = (heading ? TALK_HEADED_Y : TALK_HEADING_Y) + lines + TALK_TEXT_BOTTOM + BOX_BOTTOM_PAD;
	return {x, y, w, std::min(h, l.picture.h * TEXT_BOX_H)};
}

TalkLayout shopLayout(const Rect& area, const std::vector<TalkTitle>& titles, int fixed, int labelLines) {
	TalkLayout l = buildingLayout(area, 1, titles, fixed, 0, labelLines);
	const Rect& p = l.picture;
	const float foot = bottomFor(area, p.x, p.x + p.w);
	l.text = {p.x + BAR_PAD, foot, p.w - 2 * BAR_PAD, p.y + p.h - BAR_PAD - foot};
	return l;
}

FieldGrid fieldGrid(const Rect& field, int cols, int rows, int widest) {
	constexpr float PAD = 1.5f, HEADING_H = 6.f;
	FieldGrid g;
	g.cols = cols;
	g.rows = rows;
	g.heading = {field.x + PAD, field.y + field.h - PAD - HEADING_H, field.w - 2 * PAD, HEADING_H};
	const float h = g.heading.y - field.y - 2 * PAD;
	g.cell = std::min((field.w - 2 * PAD) / static_cast<float>(std::max(widest, cols)), h / static_cast<float>(rows));
	const float w = g.cell * static_cast<float>(cols), gh = g.cell * static_cast<float>(rows);
	g.grid = {field.cx() - w / 2, g.heading.y - PAD - gh, w, gh};
	return g;
}

Rect fieldCells(const FieldGrid& g, int x, int y, int w, int h) {
	const auto fx = static_cast<float>(x), fy = static_cast<float>(y);
	const auto fw = static_cast<float>(w), fh = static_cast<float>(h);
	return {g.grid.x + fx * g.cell, g.grid.y + g.grid.h - (fy + fh) * g.cell, fw * g.cell, fh * g.cell};
}

std::optional<std::pair<int, int>> fieldCellAt(const FieldGrid& g, float x, float y) {
	if (!g.grid.contains(x, y))
		return std::nullopt;
	const int cx = std::min(static_cast<int>((x - g.grid.x) / g.cell), g.cols - 1);
	const int cy = std::min(static_cast<int>((g.grid.y + g.grid.h - y) / g.cell), g.rows - 1);
	return std::pair{cx, cy};
}

TalkLayout talkBoxLayout(const std::vector<TalkTitle>& titles, int page) {
	TalkLayout l;
	l.page = DIALOG_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const float top = l.band.y - GAP;
	const Rect face = {p.x + MARGIN, top - CARD_FACE, CARD_FACE, CARD_FACE};
	l.people.push_back({face, {face.x, face.y - CARD_LABEL_H, CARD_FACE, CARD_LABEL_H}});
	const float x = face.x + face.w + GAP, w = p.x + p.w - MARGIN - x;
	const float tilesH = tilesHeight(rowsOf(titles, w));
	placeTiles(l, {x, p.y + MARGIN, w, tilesH}, titles, page);
	const float textY = p.y + MARGIN + (tilesH > 0.f ? tilesH + GAP : 0.f);
	l.text = {x, textY, w, top - textY};
	return l;
}

namespace {
// The ys of the lines from `first` that fit, the first at `top`, none below `bottom`.
std::vector<float> talkTextYs(const std::vector<bool>& paragraph, size_t first, float top, float bottom) {
	std::vector<float> ys;
	float y = top;
	for (size_t i = first; i < paragraph.size(); i++) {
		if (i > first && paragraph[i])
			y -= TALK_TEXT_GAP;
		if (y < bottom)
			break;
		ys.push_back(y);
		y -= TALK_TEXT_LINE;
	}
	return ys;
}
} // namespace

TalkTextView talkTextView(const Rect& field, bool heading, const std::vector<bool>& paragraph, int scroll) {
	TalkTextView v;
	const float top = field.y + field.h - (heading ? TALK_HEADED_Y : TALK_HEADING_Y);
	const float bottom = field.y + TALK_TEXT_BOTTOM;
	const size_t lines = paragraph.size();
	size_t last = 0;
	while (last + 1 < lines && last + talkTextYs(paragraph, last, top, bottom).size() < lines)
		last++;
	v.lastFirst = static_cast<int>(last);
	v.first = std::clamp(scroll, 0, v.lastFirst);
	v.ys = talkTextYs(paragraph, static_cast<size_t>(v.first), top, bottom);
	v.above = v.first > 0;
	v.below = static_cast<size_t>(v.first) + v.ys.size() < lines;
	return v;
}

MonsterInfoLayout monsterInfoLayout(int numbers, int resistances) {
	constexpr float PICTURE = 36.f, NUMBERS_W = 35.f, RESISTANCES_W = 30.f, HEALTH_H = 2.2f;
	constexpr float PAD = 1.5f; // a field's edge to its text
	MonsterInfoLayout l;
	const float w = MARGIN + PICTURE + GAP + NUMBERS_W + GAP + RESISTANCES_W + MARGIN;
	l.page = {(CANVAS_W - w) / 2, SCREEN_BOTTOM + GAP, w, CANVAS_H - SCREEN_BOTTOM - 2 * GAP};
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.health = {p.x + MARGIN, l.title.y - 1.f - HEALTH_H, p.w - 2 * MARGIN, HEALTH_H};
	const float top = l.health.y - GAP, bottom = p.y + MARGIN;
	l.picture = {p.x + MARGIN, top - PICTURE, PICTURE, PICTURE};
	l.effects = {l.picture.x, bottom, PICTURE, l.picture.y - GAP - bottom};
	const float numbersH = static_cast<float>(numbers) * MONSTER_INFO_LINE + 2 * PAD;
	l.numbers = {l.picture.x + PICTURE + GAP, top - numbersH, NUMBERS_W, numbersH};
	const float resistancesH = static_cast<float>(resistances + 1) * MONSTER_INFO_LINE + 2 * PAD;
	l.resistances = {l.numbers.x + NUMBERS_W + GAP, top - resistancesH, RESISTANCES_W, resistancesH};
	return l;
}

namespace {
constexpr float ITEM_FRAME = 1.8f, ITEM_PAD = 2.f; // the frame, a field's edge
// The picture's column: the wide box's is a letter's or a book's, a cell or two.
float itemColumn(float width) { return width > ITEM_INFO_W ? 12.f : 22.f; }
} // namespace

float itemInfoTextW(float width) { return width - 2 * ITEM_FRAME - itemColumn(width) - 2 * ITEM_PAD; }

ItemInfoLayout itemInfoLayout(float width, float textH, float signsH, int cellsW, int cellsH) {
	constexpr float VALUE_GAP = 2.f, MARGIN_Y = 1.f; // above the value; the box to the screen's edges
	const float column = itemColumn(width);
	const float wanted = 2 * (ITEM_FRAME + ITEM_PAD) + ITEM_INFO_NAME + signsH + textH + VALUE_GAP + ITEM_INFO_LINE;
	const float most = CANVAS_H - SCREEN_BOTTOM - 2 * MARGIN_Y;
	const float h = std::min(std::max(wanted, ITEM_INFO_W / ITEM_INFO_ASPECT), most);
	ItemInfoLayout l;
	l.fits = wanted <= most;
	l.page = {(CANVAS_W - width) / 2, (CANVAS_H + SCREEN_BOTTOM - h) / 2, width, h};
	l.field = l.page.inset(ITEM_FRAME);
	const Rect& f = l.field;
	const float cw = static_cast<float>(cellsW), ch = static_cast<float>(cellsH);
	const float cell = std::min({ITEM_INFO_CELL, (column - ITEM_PAD) / cw, (f.h - 2 * ITEM_PAD) / ch});
	l.picture = {f.x + ITEM_PAD / 2 + (column - cw * cell) / 2, f.cy() - ch * cell / 2, cw * cell, ch * cell};
	const float x = f.x + ITEM_PAD + column, w = itemInfoTextW(width);
	l.title = {x, f.y + f.h - ITEM_PAD - ITEM_INFO_NAME, w, ITEM_INFO_NAME};
	l.signs = {x, l.title.y - signsH, w, signsH};
	l.value = {x, f.y + ITEM_PAD, w, ITEM_INFO_LINE};
	const float textMost = l.signs.y - l.value.y - l.value.h - (l.fits ? VALUE_GAP : ITEM_INFO_GAP);
	const float th = std::min(textH, textMost);
	l.text = {x, l.signs.y - th, w, th};
	return l;
}

SkillInfoLayout skillInfoLayout(float textH) {
	static_assert(SKILL_INFO_TEXT_W <= SKILL_INFO_W - 2 * (ITEM_FRAME + ITEM_PAD));
	constexpr float TITLE_GAP = 0.8f, MARGIN_Y = 1.f; // under the name; the box to the screen's edges
	constexpr float AROUND = 2 * (ITEM_FRAME + ITEM_PAD) + ITEM_INFO_NAME + TITLE_GAP;
	const float h = std::min(AROUND + textH, CANVAS_H - SCREEN_BOTTOM - 2 * MARGIN_Y);
	SkillInfoLayout l;
	l.page = {(CANVAS_W - SKILL_INFO_W) / 2, (CANVAS_H + SCREEN_BOTTOM - h) / 2, SKILL_INFO_W, h};
	l.field = l.page.inset(ITEM_FRAME);
	const Rect& f = l.field;
	const float x = f.cx() - SKILL_INFO_TEXT_W / 2;
	l.title = {x, f.y + f.h - ITEM_PAD - ITEM_INFO_NAME, SKILL_INFO_TEXT_W, ITEM_INFO_NAME};
	l.text = {x, f.y + ITEM_PAD, SKILL_INFO_TEXT_W, h - AROUND};
	return l;
}

int talkPersonAt(const TalkLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.people.size(); i++)
		if (layout.people[i].face.contains(x, y) || layout.people[i].label.contains(x, y))
			return static_cast<int>(i);
	return -1;
}

int talkOptionAt(const TalkLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.options.size(); i++)
		if (layout.options[i].contains(x, y))
			return static_cast<int>(i);
	return -1;
}

} // namespace ui
