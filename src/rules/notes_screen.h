#ifndef NOTES_SCREEN_H
#define NOTES_SCREEN_H

// The notes' screen (plan party-notes), GL-free, on the 160 x 100 canvas: one for the whole party, its title, a tab a
// section, a panel of lines that scrolls (text_lines.h). Drawn by src/game/notes_view.*; tests/unit/notes_test.cpp.

#include "character.h"
#include "text_lines.h"
#include "../core/ui_layout.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

enum class NotesTab : std::uint8_t { Quests, Potions, Trainers };
inline constexpr std::array<const char*, 3> NOTES_TAB_NAMES = {"Quests", "Potions", "Trainers"};

struct NotesLine {
	std::string text;
	std::string info; // the right-click's text, its first line the whole row; empty: none
	bool heading = false;
	bool more = false; // the text goes on from the line above
	int entry = 0; // its text's number: every line of one text is pointed at together
	ui::Rect rect;
};

// The section's texts, uncut: headings and rows.
// Quests: "Current quests", the quests given and not done, the bounties taken, the followers; "Completed quests", the
// quest awards the party holds in the order earned, the bounties' sum. Potions: a heading a rank, "Essence of health +
// White potion = Potion of healing" a row. Trainers: "Visvaldas: expert, grandmaster Earth magic, in northern
// Medvėgalis", by the skills' order.
[[nodiscard]] std::vector<NotesLine> notesLines(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::map<std::string, Talk>& talk,
	const Party& party,
	NotesTab tab
);

struct NotesLayout {
	ui::Rect title, close;
	std::array<ui::Rect, NOTES_TAB_NAMES.size()> tabs; // by NotesTab
	ui::Rect panel;
	std::vector<NotesLine> lines; // the ones shown, top down
	int scroll = 0, maxScroll = 0; // clamped; 0: everything fits
};
[[nodiscard]] NotesLayout notesLayout(const std::vector<NotesLine>& texts, int scroll = 0, const TextSplit& split = {});
// The row with a right-click text under a canvas point; null: none.
[[nodiscard]] const NotesLine* notesLineAt(const NotesLayout& layout, float x, float y);

#endif
