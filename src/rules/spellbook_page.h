#ifndef SPELLBOOK_PAGE_H
#define SPELLBOOK_PAGE_H

// The spellbook's page (plan magic-normal-spells, design.md Magic; MM6's look), GL-free: on ui::SPELLBOOK_PAGE of the
// 160 x 100 canvas, a parchment page with one school shown: a 3 x 4 grid, the school's picture in its first cell, its
// spells in the others (a fixed slot each: the school's rows in spells.tsv's order; an unknown one's slot empty), a
// picture with its name under it in a small font. The known schools' bookmarks down the page's right edge, the Quick
// spell and Close buttons along its bottom. Drawn by src/game/spellbook_view.*; tests/unit/magic_test.cpp.

#include "../core/ui_layout.h"
#include "../world/tables_fwd.h"
#include "../world/spell_row.h"
#include <array>
#include <cstdint>
#include <vector>

constexpr int SPELLBOOK_CELLS = SPELLBOOK_SLOTS + 1; // the school's picture, then the spells

struct SpellbookLayout {
	ui::Rect page; // the parchment
	std::array<ui::Rect, SPELLBOOK_CELLS> cells; // left to right, top down; 0: the school's picture
	std::array<ui::Rect, SPELLBOOK_CELLS> pictures; // in its cell: a spell's square, the school's 2:1 frame
	std::array<ui::Rect, SPELLBOOK_CELLS> names; // under the picture
	std::vector<ui::Rect> tabs; // a school each, top down, off the page's right edge
	ui::Rect quick, close; // the buttons
};
// For `tabs` schools.
[[nodiscard]] SpellbookLayout spellbookLayout(int tabs);

struct SpellbookHit {
	enum class Kind : std::uint8_t { None, Tab, School, Spell, Quick, Close };
	Kind kind = Kind::None;
	int index = -1; // the tab's; the spell's slot (0 to SPELLBOOK_SLOTS - 1)
};
// What a canvas point is on: a spell's picture or name, a tab, a button, the school's picture.
[[nodiscard]] SpellbookHit spellbookAt(const SpellbookLayout& layout, float x, float y);

#endif
