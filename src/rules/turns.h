#ifndef TURNS_H
#define TURNS_H

#include "character.h"
#include "party_names.h"
#include "../world/map_lines.h"
#include <string>
#include <string_view>
#include <vector>

// Story turns (plan saturn-signs, design/quests.md): a point of the story that several quests done make, named once in
// turns.tsv. A turn reached stands in Party::quests as a quest done, for good, so a map line's `from`/`until`, a talk
// gate (`turn:ID`, or `quest:ID:done`), a quest's `needs`, an edge's or a coach's `needs` name it as they name a quest.
// No message, no scene: the world changes on the party's next arrival. GL-free; tests/unit/saturn_signs_test.cpp.

// A row of turns.tsv.
struct TurnRow {
	std::string id; // never a quests.tsv id
	std::vector<std::string> needs; // quests.tsv ids, or turns above it: all of them done
	std::string text; // what it means in the story, for the reader of the table
	int line = 0;
};

// turns.tsv's columns: turn, needs, text. A turn again, or a need on a turn below it (or itself), is an error.
std::vector<TurnRow> parseTurns(std::string_view text, MapErrors& errors);
// Against quests.tsv: an id that is a quest's, a need that is neither a quest nor a turn above.
void checkTurns(const PartyTables& tables, MapErrors& errors);
// Every turn whose needs are all done is reached (table order: one turn's reach may reach the next).
void reachTurns(const PartyTables& tables, Party& party);

#endif
