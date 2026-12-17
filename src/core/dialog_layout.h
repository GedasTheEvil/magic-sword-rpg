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
// text field, under it the option tiles (topics, Leave), four to a row. The walker's talk box (plan village-walkers):
// the same parts in a box over the view, its one person's portrait left of the text. GL-free.
struct PersonCard {
	Rect face; // the portrait
	Rect label; // the name under it
};
struct TalkLayout {
	Rect page; // the box (the talk box), or the screen's canvas
	Rect band, title;
	std::vector<PersonCard> people;
	Rect text;
	std::vector<Rect> options;
};

constexpr int TALK_ROW_TILES = 4; // option tiles a row
[[nodiscard]] TalkLayout buildingLayout(int people, int options);
[[nodiscard]] TalkLayout talkBoxLayout(int options);
// The person (their card) or the option under a canvas point; -1 for none.
[[nodiscard]] int talkPersonAt(const TalkLayout& layout, float x, float y);
[[nodiscard]] int talkOptionAt(const TalkLayout& layout, float x, float y);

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

} // namespace ui

#endif
