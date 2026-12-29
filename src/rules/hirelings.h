#ifndef HIRELINGS_H
#define HIRELINGS_H

#include "character.h"
#include "party_names.h"
#include "../core/rng.h"
#include "../world/map_lines.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Hired help and quest followers (plan hirelings, design.md Party). A hireling: a person whose talk has a `hire
// PROFESSION` line (hirelings.tsv), hired for a fee into one of the party's HIRELING_SLOTS; they leave their place,
// take a share of the gold found and help by their profession until dismissed, then stand at their place again. A
// follower: a person a talk's topic makes follow the party (`follow ID`) and another leaves at a place (`stays ID X
// Z`): no limit, no bonus, no share. GL-free; tests/unit/hirelings_test.cpp.

constexpr int HIRELING_SLOTS = 2;

// hirelings.tsv's rows; its errors into `errors`.
std::vector<HirelingRow> parseHirelings(std::string_view text, MapErrors& errors);

// The talk files' `hire`, `follow` and `stays` lines: a profession of the table, on nobody who gives or takes a quest,
// keeps a shop or shares a talk file; who `stays` somewhere is a person with a walker's model; every craftsman of a
// quest's building can be hired in their own talk (plan fort-church). Errors as
// `<talkDir>/tauras.txt:5: ...`.
void checkHires(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

// Whether the person walks with the party, hired or following: not at their place.
[[nodiscard]] bool withParty(const Party& party, std::string_view npc);
// Whether they are not at their place: with the party, or left somewhere (stay).
[[nodiscard]] bool away(const Party& party, std::string_view npc);
// They left their place to keep a building of the party's fort (plan fort-buildings).
[[nodiscard]] bool leftForFort(const Party& party, std::string_view npc);
[[nodiscard]] bool follows(const Party& party, std::string_view npc);

enum class HireCheck : std::uint8_t { Ok, Slots, Gold };
[[nodiscard]] HireCheck canHire(const Party& party, const HirelingRow& row);
// The fee paid, the person in the first free slot, if canHire allows it; what canHire said.
HireCheck hire(const PartyTables& tables, Party& party, std::string_view npc, const HirelingRow& row);
// The slot's person goes home: out of the party, their help gone. False: nobody there.
bool dismiss(const PartyTables& tables, Party& party, int slot);

// Who is in the building `id` now, npcs.tsv's order: those who moved in are there, those who moved out or walk with the
// party are not (plan fort-steward: the steward, from the duke's hall to his tent).
[[nodiscard]] std::vector<const NpcRow*> peopleAt(const Tables& tables, const Party& party, std::string_view id);

// The portraits left of the party's: the hired ones by their slots, then the followers (plan fort-steward), npcs.tsv
// ids.
[[nodiscard]] std::vector<std::string> company(const Party& party);

// A follower joins (once), leaves for the building they live in, or stays at (x, z) on `map` from now on.
void follow(Party& party, std::string_view npc);
void leave(Party& party, std::string_view npc);
void stay(Party& party, std::string_view npc, std::string_view map, float x, float z);

// What the hired ones do for the party (Party::help, Character::aid), set anew: after a hire, a dismissal, and each
// frame (a loaded game's).
void applyHelp(const PartyTables& tables, Party& party);

// The hired help's cut of `gold` found: the shares' percent, rounded up, never more than half; 0 with nobody hired.
[[nodiscard]] int hirelingsCut(const PartyTables& tables, const Party& party, int gold);

// The slot's person casts their spell on the living member who lost the most health, once a calendar day (`day`). The
// message line's text, a refusal's too (their work, for one who casts nothing); a refusal keeps the day's cast.
std::string askHireling(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int slot,
	int day,
	double now,
	Rng& rng
);

// The talk's lines: "Cook for hire: 150 gold, then 2% of the gold you find. A rest eats 1 food less, never below 1.";
// the tile's title: "Hire for 150", "Two are hired already".
[[nodiscard]] std::string hireOffer(const HirelingRow& row);
[[nodiscard]] std::string hireTitle(const HirelingRow& row, HireCheck check);
// The dismissal's question: "Mingailė, cook, 2% of the gold found. A rest eats 1 food less, never below 1. Send them
// home?".
[[nodiscard]] std::string dismissQuestion(const Tables& tables, const PartyTables& partyTables, const Hireling& h);
// "Following: Eckart, Tilman"; empty: nobody follows.
[[nodiscard]] std::string followersText(const Tables& tables, const Party& party);

#endif
