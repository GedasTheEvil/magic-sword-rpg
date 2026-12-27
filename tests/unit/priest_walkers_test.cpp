// The walkers of the three faiths (plans monk-walker, orthodox-priest-walker, vaidila-walker): placed on their maps,
// the tongues they speak, something to say, no services and no lessons (whoever walks outside can be killed).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/people_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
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

Region regionOf(const std::string& map) {
	std::vector<std::string> errors;
	std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", map), shipped().tables, errors);
	REQUIRE(region.has_value());
	return *region;
}

// `id` walks `map` once, speaks `tongues`, has topics and teaches nothing; a new party (the Olden tongue) understands.
void checkWalker(const std::string& id, const std::string& map, const std::vector<std::string>& tongues) {
	CAPTURE(id);
	CHECK(std::ranges::count(regionOf(map).text.walkers, id, &PlacedWalker::id) == 1);
	const NpcRow& row = *shipped().tables.npc(id);
	CHECK(row.building.empty());
	CHECK(row.speaks == tongues);
	CHECK(understands(defaultParty(shipped().party), row));
	const Talk& talk = shipped().talk.at(id);
	CHECK(talk.topics.size() >= 4);
	CHECK(talk.skills.empty());
	CHECK(talk.ranks.empty());
}

} // namespace

TEST_CASE("monk-walker: Brother Anno and the novice Kuno walk Ritterburg") {
	checkWalker("anno", "ritterburg", {"germanic", "olden", "latin"});
	checkWalker("kuno", "ritterburg", {"germanic", "olden"});
}

TEST_CASE("orthodox-priest-walker: Father Iona walks Belozersk, another than the church's priest") {
	checkWalker("iona", "belozersk", {"slavic", "olden"});
	CHECK(shipped().tables.npc("savva")->building == "belozersk_church");
}

TEST_CASE("vaidila-walker: Mintautas walks Medvėgalis' grove, a goat by the fire") {
	checkWalker("mintautas", "medvegalis", {"baltic", "olden"});
	const Region region = regionOf("medvegalis");
	CHECK(std::ranges::any_of(region.text.monsters, [](const auto& m) {
		return m.id == "goat" && std::hypot(m.x - 392, m.z - 196) < 20;
	}));
}
