#ifndef CAMP_H
#define CAMP_H

#include "character.h"
#include "inventory.h"
#include "party_names.h"
#include "quests.h"
#include "../world/map_stages.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include <functional>
#include <string>
#include <string_view>

// The steward, his tent and the locked road (plan fort-steward, design.md Quests, The steward): a way passed only with
// a follower and a thing in the packs, a follower who speaks up when the party comes where his quest is, a camp put up
// on a plot and slept in. GL-free; tests/unit/fort_steward_test.cpp.

// What the follower a region's edge asks for says of what is missing (`with NPC carrying ITEM until QUEST`); empty:
// the party may pass.
[[nodiscard]] std::string escortMissing(const RegionEdge& edge, const Tables& tables, const Party& party);

// A quest one of the followers has to speak of now, unasked: one of map `map` (its goal's), to be given or its goal
// met. Null: none.
[[nodiscard]] const QuestRow* followerQuest(const PartyTables& tables, const Party& party, std::string_view map);

// The quest whose camp the party at (x, z) can put up here and now (a `raise` goal): given, its item in the packs, on
// its plot or a step from it, nothing built there. Null: none.
[[nodiscard]] const QuestRow* campToRaise(
	const PartyTables& tables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	std::string_view map,
	float x,
	float z
);
// The hint there: "A level place: Space to put up the folded tent".
[[nodiscard]] std::string campHint(const Tables& tables, const QuestRow& quest);
// Puts it up: the item taken, the quest done and paid (talkQuest), its giver no follower any more: he stays before the
// plot. The camp itself stands once the map is staged anew.
QuestTalk raiseCamp(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const RegionText& text,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells
);

// Whether (x, z) is by a camp that stands: the party sleeps there and waits, enemies near or not.
[[nodiscard]] bool byCamp(const RegionText& text, const PlotWorks& works, const StageTime& time, float x, float z);

#endif
