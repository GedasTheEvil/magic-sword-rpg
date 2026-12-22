#ifndef DIALOG_LAYOUT_H
#define DIALOG_LAYOUT_H

#include <optional>
#include <utility>
#include <vector>
#include "ui_layout.h"

// A dialog page on the 160 x 100 canvas, above the party bar (plan map-links): a framed page, a title over an
// ornament band, a picture on the left (the building screen) or none (a question: the travel prompt), a text field,
// and a row of option tiles under the text. GL-free; drawn by src/game/link_screens.cpp.
namespace ui {

constexpr Rect DIALOG_PAGE = {28.f, 28.f, 104.f, 68.f}; // with a picture: the spellbook page's place
constexpr Rect QUESTION_PAGE = {38.f, 40.f, 84.f, 38.f};
// An option tile; narrower where the options would not fit across the text.
constexpr float DIALOG_TILE_W = 22.f, DIALOG_TILE_H = 7.f, DIALOG_TILE_GAP = 2.f;

struct DialogLayout {
	Rect page;
	Rect band; // the ornament band under the title
	Rect title; // the title's strip (its label is as wide as the text)
	Rect picture; // zero size without one
	Rect text; // the text's field
	std::vector<Rect> options; // the tiles, left to right
};

[[nodiscard]] DialogLayout dialogLayout(bool picture, int options);
// The option under a canvas point; -1 for none.
[[nodiscard]] int dialogOptionAt(const DialogLayout& layout, float x, float y);

// A building's screen with its people (plan village-npcs, MM's): on the full screen's 160 x 100 canvas, the title
// over its band; left the people, a card each (a portrait over a name label), two to a row from the top; right the
// text field, under it the option tiles (topics, Leave), four slots to a row. The walker's talk box (plan
// village-walkers): the same parts in a box over the view, its one person's portrait left of the text. GL-free.
struct PersonCard {
	Rect face; // the portrait
	Rect label; // the name under it
};
struct TalkLayout {
	Rect page; // the box (the talk box), or the screen's canvas
	Rect band, title;
	std::vector<PersonCard> people;
	Rect text;
	std::vector<Rect> options; // the tiles shown
	std::vector<int> taken; // per tile: the option it takes (its index in the titles), or TALK_MORE
	Rect tiles; // the tiles' area (the wheel pages over it)
	int tilePage = 0, tilePages = 1; // the tiles' page shown (0: the first) of how many
};

// Talk tiles that fit (plan talk-tiles-fit): a title too wide for one slot takes two slots of its row (to the next
// row when its row has one left); short ones keep one. At most TALK_ROWS rows: when the tiles need more they go on
// pages, Leave fixed in the last slot of the last row, "More (page/pages)" before it (a click or the wheel turns the
// page, the last back to the first).
constexpr int TALK_ROW_TILES = 4; // slots a row
constexpr int TALK_ROWS = 2;
constexpr int TALK_MORE = -1; // a tile's option: the More tile
constexpr float TALK_TILE_PAD = 1.5f; // a tile's edge to its title, each side
// A tile's icon (plan talk-tile-icons): about a capital letter high, at the tile's left (ui::iconWell); its well, from
// the tile's edge to the icon's right one, is the title's no more.
constexpr float TALK_ICON = 2.4f;
constexpr float TALK_ICON_INSET = (DIALOG_TILE_H - TALK_ICON) / 2;
constexpr float TALK_ICON_WELL = TALK_ICON_INSET + TALK_ICON;
// A tile's title, its widths on the canvas: the text, and its icon's well (plan talk-tile-icons; 0: none).
struct TalkTitle {
	float text = 0.f;
	float icon = 0.f;
};
// A tile on a page: the option (TALK_MORE: More), its row (0 the top) and slot, the slots it spans.
struct TalkSlot {
	int option = 0;
	int row = 0, col = 0, span = 1;
};
// The slots a title takes in a slot `slotW` wide: 1 or 2.
[[nodiscard]] int talkSpan(const TalkTitle& title, float slotW);
// The options' tiles on pages, by their spans (Leave last): one page when they fit TALK_ROWS rows, else pages each
// ending in More and Leave. The order kept.
[[nodiscard]] std::vector<std::vector<TalkSlot>> talkPages(const std::vector<int>& spans);
// The titles (Leave last) on page `page` (clamped to the pages: a page gone shows the last).
[[nodiscard]] TalkLayout buildingLayout(int people, const std::vector<TalkTitle>& titles, int page = 0);
[[nodiscard]] TalkLayout talkBoxLayout(const std::vector<TalkTitle>& titles, int page = 0);
// The person (their card) or the tile under a canvas point (its index in `options`); -1 for none.
[[nodiscard]] int talkPersonAt(const TalkLayout& layout, float x, float y);
[[nodiscard]] int talkOptionAt(const TalkLayout& layout, float x, float y);

// The talk's text (plan house-text-overflow): the small font's lines under the person's name, only whole ones inside
// the text's field; what does not fit is reached by scrolling a line at a time (the wheel over the field). A line's y
// is its glyphs' bottom. GL-free.
constexpr float TALK_TEXT_LINE = 3.6f; // a line of the small font
constexpr float TALK_TEXT_GAP = 1.6f; // more above a paragraph
constexpr float TALK_TEXT_PAD = 3.f; // the field's sides to its text
constexpr float TALK_TEXT_MARK_W = 2.f; // more at the right, for the ^ and v marks
constexpr float TALK_HEADING_Y = 6.f; // the field's top down to the name's y
constexpr float TALK_HEADED_Y = 11.5f; // and to the first line's under it
constexpr float TALK_TEXT_BOTTOM = 1.f; // the lowest line's y above the field's bottom
struct TalkTextView {
	int first = 0; // the first line shown: the scroll, clamped
	int lastFirst = 0; // the scroll's end: from there the last line shows
	std::vector<float> ys; // a y per line shown, from `first` down
	bool above = false, below = false; // lines not shown
};
// The lines that show of a text in `field`, scrolled by `scroll` lines; `paragraph` says per line whether it starts a
// new one (a gap above it, none above the top line shown). `heading`: the name stands above the text.
[[nodiscard]] TalkTextView
talkTextView(const Rect& field, bool heading, const std::vector<bool>& paragraph, int scroll);

// A shop's page (plan village-shops, MM's): the building screen's title and band; left the keeper's card (smaller to
// make room) with the option tiles two to a row under it (Buy, Sell, Identify, Back); right the field across the rest,
// from the band down to the bottom, for a grid. GL-free.
[[nodiscard]] TalkLayout shopLayout(int options);
// A grid of cols x rows cells in a field: a heading line on top, the grid centred under it, its cells square and as
// large as `widest` columns and the rows allow (the shelf and a character's pack share one cell size). Cells count
// from the top left, x right and y down (the inventory's).
struct FieldGrid {
	Rect heading; // a line of text
	Rect grid;
	float cell = 1.f;
	int cols = 1, rows = 1;
};
[[nodiscard]] FieldGrid fieldGrid(const Rect& field, int cols, int rows, int widest);
// The canvas rect of w x h cells at cell (x, y).
[[nodiscard]] Rect fieldCells(const FieldGrid& g, int x, int y, int w, int h);
// The cell under a canvas point; none outside the grid.
[[nodiscard]] std::optional<std::pair<int, int>> fieldCellAt(const FieldGrid& g, float x, float y);

// The rest screen (plan calendar): on the full screen's canvas, the dialog page (DIALOG_PAGE) with its title and band;
// left a square of sky (the sundial: the sun's or the moon's place), right the text field (the date, the time, the
// season, the food), the option tiles in a row across the bottom. GL-free.
struct RestLayout {
	Rect page, band, title;
	Rect sky; // a square
	Rect text;
	std::vector<Rect> options; // left to right
};
[[nodiscard]] RestLayout restLayout(int options);

// The monster info box (plan monster-info, MM8's): over the view, above the party bar, while the right button is held
// on a monster. The name's strip on top, the health bar under it; left the picture (a dark square: the model drawn
// live) with the effects' field under it; right two fields: the numbers, and the resistances under their heading.
// GL-free.
constexpr float MONSTER_INFO_LINE = 3.6f; // a line of the small font
constexpr float MONSTER_INFO_CHAR = 1.3f; // the small font's letters at most, on average: the columns are counted in it
struct MonsterInfoLayout {
	Rect page, title, health;
	Rect picture; // a square
	Rect effects; // "Effects" and its lines
	Rect numbers; // a line each
	Rect resistances; // the heading, then a line each
};
[[nodiscard]] MonsterInfoLayout monsterInfoLayout(int numbers, int resistances);

// The item info box (plan item-info-box, MM8's): over the middle of the screen, above the party bar, while the right
// button is held on an item. Left the picture, centred in its column; right from the top the name, a rune item's signs,
// the text's lines, and at the bottom the value. Its width is fixed, its height grows with the text. GL-free.
constexpr float ITEM_INFO_W = 84.f, ITEM_INFO_WIDE = 112.f; // the wide one: a letter's, its picture's column narrower
constexpr float ITEM_INFO_TALL = 46.f; // a usual box taller than this takes the wide one
constexpr float ITEM_INFO_ASPECT = 2.4f; // at most this wide for its height
// The box's own fonts (their sizes), smaller than the screens' body and small text, and their lines' heights: the name,
// the type and the numbers, the texts.
constexpr float ITEM_INFO_NAME_FONT = 4.f, ITEM_INFO_LINE_FONT = 2.8f, ITEM_INFO_TEXT_FONT = 2.4f;
constexpr float ITEM_INFO_NAME = 5.f, ITEM_INFO_LINE = 3.2f, ITEM_INFO_TEXT = 2.6f;
constexpr float ITEM_INFO_GAP = 0.9f; // above a paragraph
constexpr float ITEM_INFO_CELL = 6.2f; // a picture's grid cell: as large as in the character's grid
struct ItemInfoLayout {
	Rect page, field; // the panel, the field in its frame
	Rect picture; // its cells at ITEM_INFO_CELL, smaller when they do not fit the column
	Rect title, signs, text, value; // the right column
	// False: the lines are taller than the space above the party bar; `text` is what they get, set closer.
	bool fits = true;
};
// The right column's width in a box `width` wide.
[[nodiscard]] float itemInfoTextW(float width);
// The box for lines `textH` high in all, signs' rows `signsH` high (0: none) and a picture of cellsW x cellsH cells.
[[nodiscard]] ItemInfoLayout itemInfoLayout(float width, float textH, float signsH, int cellsW, int cellsH);

} // namespace ui

#endif
