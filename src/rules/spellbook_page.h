#ifndef SPELLBOOK_PAGE_H
#define SPELLBOOK_PAGE_H

// The spellbook's page (plan magic-normal-spells, design.md Magic), GL-free: on ui::SPELLBOOK_PAGE of the 160 x 100
// canvas, the acting character's schools as tabs down the left, the spells it knows of the tab's school as rows
// (the icon, the name, the mana cost), each with a set tile (Z: the quick spell) at its right end. A click on a row
// picks the spell, on a tab shows its school, on a set tile sets (or clears) the quick spell. Drawn by
// src/game/spellbook_view.*; tests/unit/spellbook_page_test.cpp.

#include "../core/ui_layout.h"
#include <cstdint>
#include <vector>

constexpr int SPELLBOOK_ROWS = 6; // the spells a tab shows (normal rank: 3 a school)

struct SpellbookLayout {
	ui::Rect band, title, field, hint;
	std::vector<ui::Rect> tabs; // a school each, top down
	std::vector<ui::Rect> rows; // a spell each, top down
	std::vector<ui::Rect> setTiles; // a row's quick spell tile
};
// For `tabs` schools and `rows` spells (at most SPELLBOOK_ROWS shown).
[[nodiscard]] SpellbookLayout spellbookLayout(int tabs, int rows);

struct SpellbookHit {
	enum class Kind : std::uint8_t { None, Tab, Spell, Set };
	Kind kind = Kind::None;
	int index = -1; // the tab's or the row's
};
// What a canvas point is on.
[[nodiscard]] SpellbookHit spellbookAt(const SpellbookLayout& layout, float x, float y);

#endif
