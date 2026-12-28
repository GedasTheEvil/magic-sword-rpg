// bin/tablecheck (plan data-tables): loads every table in content/tables/ (the party's too, plan party-stats) and every
// map in content/maps/ (regions and indoor maps), and checks that every model, texture and picture they name exists,
// the default party's starting items (plan inventory-screen) and the quests against the tables (plan village-quests).
// Prints the errors (`file:line: column: message`) and exits 1 on any; silent and 0 when all is well. `make check` runs
// it. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/tablecheck

#include "../../src/core/paths.h"
#include "../../src/rules/bounties.h"
#include "../../src/rules/character.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/shops.h"
#include "../../src/world/indoor.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <print>
#include <string>
#include <vector>

int main() {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	const std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
	if (tables) {
		checkTableFiles(*tables, TABLES_DIR, MEDIA_DIR, errors);
		if (partyTables) { // the starting items: known, with room in the grids (plan inventory-screen)
			Party party = defaultParty(*partyTables);
			giveStartingItems(*tables, *partyTables, TABLES_DIR, MEDIA_DIR, party, errors);
			checkQuests(*partyTables, *tables, TABLES_DIR, CONTENT_DIR "maps", errors); // plan village-quests
			checkCoachQuests(*partyTables, *tables, TABLES_DIR, errors); // plan travel-locks
			checkShops(*partyTables, *tables, TABLES_DIR, errors); // plan village-shops
			checkTongues(*partyTables, *tables, TABLES_DIR, errors); // plan languages
			const std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
			checkBounties(
				*partyTables,
				*tables,
				talk,
				TABLES_DIR,
				TALK_DIR,
				CONTENT_DIR "maps",
				errors
			); // monthly-bounties
		}
		for (const std::string& map : Paths::mapDirs(CONTENT_DIR "maps"))
			if (std::filesystem::exists(map + "/indoor.map"))
				loadIndoor(map, *tables, errors);
			else
				loadRegion(map, *tables, errors);
	}
	for (const std::string& e : errors)
		std::println(stderr, "{}", e);
	if (!errors.empty())
		std::println(stderr, "tablecheck: {} error{}", errors.size(), errors.size() == 1 ? "" : "s");
	return errors.empty() ? 0 : 1;
}
