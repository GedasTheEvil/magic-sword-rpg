// Medvėgalis' bajoras and sanctuary (plan pagan-chief): Skirmantas in his hall on the fort, the krivis and the
// vaidilutės at the grove; who understands whom.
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

std::vector<std::string> idsIn(const char* building) {
	std::vector<std::string> ids;
	for (const NpcRow* n : shipped().tables.peopleIn(building))
		ids.push_back(n->id);
	return ids;
}

} // namespace

TEST_CASE("pagan-chief: the hall and the sanctuary stand in Medvėgalis, each with its door and its people") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "medvegalis"),
		shipped().tables,
		errors
	);
	REQUIRE(region.has_value());
	for (const char* building : {"chief_hall", "grove_sanctuary"}) {
		CAPTURE(building);
		CHECK(std::ranges::count(region->text.doors, building, &RegionDoor::screen) == 1);
	}
	CHECK(idsIn("chief_hall") == std::vector<std::string>{"skirmantas", "eirimas"});
	CHECK(idsIn("grove_sanctuary") == std::vector<std::string>{"almantas", "austeja"});
	CHECK(std::ranges::count(region->text.walkers, "rasa", &PlacedWalker::id) == 1);
}

TEST_CASE("pagan-chief: they speak Baltic only, the krivis the Olden tongue too") {
	for (const char* id : {"skirmantas", "austeja", "rasa"}) {
		CAPTURE(id);
		CHECK(shipped().tables.npc(id)->speaks == std::vector<std::string>{"baltic"});
	}
	CHECK(shipped().tables.npc("almantas")->speaks == std::vector<std::string>{"baltic", "olden"});

	Party party = defaultParty(shipped().party);
	CHECK(understands(party, *shipped().tables.npc("skirmantas")));
	for (Character& c : party.members)
		std::erase(c.awards, "baltic");
	CHECK_FALSE(understands(party, *shipped().tables.npc("skirmantas")));
	CHECK(understands(party, *shipped().tables.npc("almantas")));
}

TEST_CASE("pagan-chief: each has something to say") {
	for (const char* id : {"skirmantas", "almantas", "austeja", "rasa"}) {
		CAPTURE(id);
		CHECK(shipped().talk.at(shipped().tables.npc(id)->talk).topics.size() >= 3);
	}
}
