#ifndef FORT_H
#define FORT_H

#include "character.h"
#include "fort_row.h"
#include "party_names.h"
#include "../world/map_state.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <map>
#include <string>
#include <string_view>
#include <vector>

// The party's fort at Vilkakalnis (plan fort-buildings, design/fort.md): what its buildings cost and bring (fort.tsv),
// who keeps them, its prosperity, its taxes. Orders are given on the steward's page (fort_page.h); what stands on a
// plot is map_stages.h's. A keeper is won by a talk's topic (`keeps`, talk.h) for gold, for a gift, or comes by
// themselves; won, they are the fort's for good, whatever stands. GL-free; tests/unit/fort_test.cpp.

constexpr const char* FORT_MAP = "vilkakalnis"; // the map with the fort's plots
constexpr const char* FORT_DWELLING = "fort_dwelling"; // the party rests there, its storage chest and the steward
constexpr const char* FORT_WORKSHOP = "fort_workshop"; // the engineers': won first, nothing is built without them
constexpr int TAX_WEEKS = 4; // the steward's chest holds the taxes of so many weeks
// The engineers in their workshop take so many fourths of a building's days.
constexpr int WORKSHOP_FOURTHS = 3;

// fort.tsv's columns: building, gold, tax, path, quest, keeper, gives, wants. Its own errors into `errors`.
std::vector<FortRow> parseFort(std::string_view text, MapErrors& errors);
// The table against the others: its buildings in plot_buildings.tsv, its quests, its keepers; every talk topic's
// `keeps` (its building in fort.tsv, its keeper, one topic a person) and `takes`; a `keeper` quest's building.
void checkFort(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& tablesDir,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

// Whether the building stands on one of the plots, not burnt.
[[nodiscard]] bool standsOn(const PlotWorks& works, std::string_view building, int day);
// 1 for each building that stands, the church too; a burnt one and a scaffold give none.
[[nodiscard]] int prosperity(const PlotWorks& works, int day);
// What the buildings that stand bring on a First Day.
[[nodiscard]] int weeklyTaxes(const PartyTables& tables, const PlotWorks& works, int day);
// The taxes of each First Day since the last look into the steward's chest, up to TAX_WEEKS weeks' worth of what
// stands.
void gatherTaxes(const PartyTables& tables, Party& party, const PlotWorks& works, int day);
// Out of the chest into the purse; how much.
int takeTaxes(Party& party);

// Whether the engineers are won: nothing can be ordered before.
[[nodiscard]] bool hasEngineers(const Party& party);
// How long the building takes now: sooner with the workshop standing.
[[nodiscard]] int fortDays(const Tables& tables, const PlotWorks& works, std::string_view building, int day);
// What can go up on the plot now, fort.tsv's order, whatever the purse holds.
[[nodiscard]] std::vector<const FortRow*> buildable(
	const PartyTables& partyTables,
	const Tables& tables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	const std::string& plot,
	int day
);

// An order given, or why not: the message line; `said`: what the steward says of the keeper to be found (the quest the
// order opened); empty: nothing.
struct FortOrder {
	bool done = false;
	std::string message, said;
};
FortOrder orderFort(
	const PartyTables& partyTables,
	const Tables& tables,
	Party& party,
	const RegionText& text,
	PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	int day
);

// The topic's `keeps`, taken by `npc`: they leave for the fort; a `keeper` quest that asks no more is met.
void winKeeper(const PartyTables& tables, Party& party, const Topic& topic, std::string_view npc);
// Whether the topic can be taken now: its building has no keeper yet, the party has what it takes.
[[nodiscard]] bool canKeep(const Party& party, const Topic& topic);

// Time has passed or the party has arrived: the taxes gathered, the keepers who come by themselves in, the `keeper`
// quests met. What to say of those met now: "The tavern has its keeper: back to Mantrimas".
std::vector<std::string>
settleFort(const Tables& tables, const PartyTables& partyTables, Party& party, const MapStates& maps, int day);

#endif
