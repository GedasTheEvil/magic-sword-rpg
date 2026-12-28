#ifndef BUILDERS_H
#define BUILDERS_H

#include "character.h"
#include "party_names.h"
#include "../world/map_state.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include <string>
#include <string_view>
#include <vector>

// The buildings quests ask for (plan fort-church, design.md Quests): a goal `build BUILDING MAP PLOT [by WHO...]` is
// met once that building stands on that plot, whoever ordered it. With `by`, the party brings one craftsman of each
// trade there as followers (hired by a talk topic with `follow` and `price`) and they raise it: the building ordered,
// they stay by it until it stands, then go home. Which of them came is kept in QuestProgress::pieces: from the order
// on. GL-free; tests/unit/fort_church_test.cpp.

// Whether the person may join the party by a talk's topic: not one who is away already (hirelings.h), and a craftsman
// of a quest's building only while that quest is given, nothing ordered, and nobody of their trade with the party.
[[nodiscard]] bool mayJoin(const PartyTables& tables, const Party& party, std::string_view npc);

// The quest whose building the party at (x, z) can have raised here: given, by craftsmen, nothing ordered yet, its plot
// free and within a few metres. Null: none.
[[nodiscard]] const QuestRow* siteHere(
	const Tables& tables,
	const PartyTables& partyTables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	float x,
	float z,
	int day
);
// The status bar's hint there: who is missing yet, or that Space begins.
[[nodiscard]] std::string siteHint(const Tables& tables, const Party& party, const QuestRow& quest);
// Begins it if a craftsman of each trade is there and the party does not stand on the plot itself: the building ordered
// (sooner with one who has haste), they stay beside it. `begun`: whether it did; what the message line says.
struct SiteWork {
	bool begun = false;
	std::string message;
};
SiteWork startBuilding(
	const Tables& tables,
	Party& party,
	const RegionText& text,
	PlotWorks& works,
	const QuestRow& quest,
	float x,
	float z,
	int day
);

// Time has passed or the party has arrived: each `build` goal whose building stands is met from now on, given or not,
// and its craftsmen are at home again (one killed at the site lies there). What to say of the given ones now met:
// "The church stands: back to Father Dietmar".
std::vector<std::string>
buildingsDone(const Tables& tables, const PartyTables& partyTables, Party& party, const MapStates& maps, int day);

#endif
