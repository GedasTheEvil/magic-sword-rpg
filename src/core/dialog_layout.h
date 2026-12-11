#ifndef DIALOG_LAYOUT_H
#define DIALOG_LAYOUT_H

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

} // namespace ui

#endif
