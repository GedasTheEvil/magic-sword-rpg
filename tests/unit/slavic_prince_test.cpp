// Belozersk's boyar and people (plan slavic-prince): Mstislav and his steward in the terem, the townsfolk in the
// streets; who understands whom.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/people_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

const std::vector<std::string> WALKERS{"ratibor", "dobrava", "nekras", "putyata", "milava", "gostomysl"};

} // namespace

TEST_CASE("slavic-prince: the terem has its door and its two people, the townsfolk walk Belozersk") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "belozersk"),
		shipped().tables,
		errors
	);
	REQUIRE(region.has_value());
	CHECK(std::ranges::count(region->text.doors, "prince_terem", &RegionDoor::screen) == 1);
	std::vector<std::string> inside;
	for (const NpcRow* n : shipped().tables.peopleIn("prince_terem"))
		inside.push_back(n->id);
	CHECK(inside == std::vector<std::string>{"mstislav", "tverdislav"});
	for (const std::string& id : WALKERS) {
		CAPTURE(id);
		CHECK(std::ranges::count(region->text.walkers, id, &PlacedWalker::id) == 1);
	}
}

TEST_CASE("slavic-prince: all speak Slavic, only the steward the Olden tongue too") {
	Party party = defaultParty(shipped().party);
	for (Character& c : party.members)
		std::erase(c.awards, "slavic");
	std::vector<std::string> ids = WALKERS;
	ids.push_back("mstislav");
	for (const std::string& id : ids) {
		CAPTURE(id);
		CHECK(shipped().tables.npc(id)->speaks == std::vector<std::string>{"slavic"});
		CHECK_FALSE(understands(party, *shipped().tables.npc(id)));
	}
	CHECK(understands(party, *shipped().tables.npc("tverdislav")));

	party.members[0].awards.push_back("slavic");
	CHECK(understands(party, *shipped().tables.npc("mstislav")));
}

TEST_CASE("slavic-prince: each has something to say") {
	for (const char* id : {"mstislav", "tverdislav"}) {
		CAPTURE(id);
		CHECK(shipped().talk.at(id).topics.size() >= 4);
	}
	for (const std::string& id : WALKERS) {
		CAPTURE(id);
		CHECK(shipped().talk.at(id).topics.size() >= 2);
	}
}
