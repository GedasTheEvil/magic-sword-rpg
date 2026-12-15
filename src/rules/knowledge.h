#ifndef KNOWLEDGE_H
#define KNOWLEDGE_H

#include "character.h"
#include "party_tables.h"
#include "../world/talk.h"
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Knowledge (plan knowledge, design.md Party): what the party knows without a level or rank (a tongue, letters, rune
// lore, cartography), learned once from a teacher for gold, no skill points, no class limit. The party's, not a
// character's (Party::knowledge, shown on every Awards page: plan awards-page). Its rows: knowledge.tsv. GL-free;
// tests/unit/knowledge_test.cpp.

[[nodiscard]] bool knows(const Party& party, std::string_view id);

enum class LearnCheck : std::uint8_t { Ok, NotKnowledge, Known, Gold };
// Whether the party can learn `id` now: a knowledge row, not known yet, its price in the purse.
[[nodiscard]] LearnCheck canLearn(const PartyTables& tables, const Party& party, std::string_view id);
// Learns it if canLearn allows it: the price leaves the purse, the knowledge is the party's (its award). What
// canLearn said.
LearnCheck learn(const PartyTables& tables, Party& party, std::string_view id);
// The message line's text: "The party learns Cartography for 500 gold", "The party knows Cartography already",
// "Cartography costs 500 gold: the party has 120".
[[nodiscard]] std::string
learnText(const PartyTables& tables, const Party& party, std::string_view id, LearnCheck check);
// A teacher's tile ("Learn Cartography") and their offer under the greeting ("I can teach you Cartography for 500
// gold.").
[[nodiscard]] std::string learnTitle(const PartyTables& tables, std::string_view id);
[[nodiscard]] std::string learnOffer(const PartyTables& tables, std::string_view id);
// A new party's knowledge (the rows with start): the default party and the creation screen's Accept.
void giveStartKnowledge(const PartyTables& tables, Party& party);
// Every `teaches ID` names a knowledge row: errors as `<talkDir>/eitvilas.txt:12: teaches: ...`.
void checkTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

#endif
