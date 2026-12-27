// Ritterburg's people (plan order-commander), on the shipped tables, talk files and map: the commander's hall, who
// understands whom, the walkers on their ways and back.
#include "../../external/doctest/doctest.h"
// (its `awards` hold what a character knows: rules/character.h).
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/people_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/talk.h"
#include "../../src/world/walkers.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Town {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
	Region region;
};

const Town& town() {
	static const Town t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "ritterburg"), *tables, errors);
		CHECK(errors.empty());
		REQUIRE(region);
		return Town{*tables, *party, talk, *region};
	}();
	return t;
}

const NpcRow& person(const std::string& id) {
	const NpcRow* row = town().tables.npc(id);
	REQUIRE(row != nullptr);
	return *row;
}

using Strings = std::vector<std::string>;

} // namespace

TEST_CASE("order-commander: Konrad speaks Germanic only, his scribe the Olden tongue and Latin too") {
	CHECK(person("konrad").building == "commander_hall");
	CHECK(person("ludger").building == "commander_hall");
	CHECK(person("konrad").speaks == Strings{"germanic"});
	const auto& speaks = person("ludger").speaks;
	for (const char* tongue : {"olden", "latin"})
		CHECK(std::find(speaks.begin(), speaks.end(), tongue) != speaks.end());
	Party party = defaultParty(town().party);
	CHECK(understands(party, person("ludger"))); // everyone speaks the Olden tongue
	for (Character& c : party.members)
		std::erase(c.awards, "germanic");
	CHECK_FALSE(understands(party, person("konrad")));
	party.members[0].awards.push_back("germanic");
	CHECK(understands(party, person("konrad")));
}

TEST_CASE("order-commander: the hall's door is the convent house's, in the castle") {
	const auto& doors = town().region.text.doors;
	const auto it = std::find_if(doors.begin(), doors.end(), [](const auto& d) {
		return d.screen == "commander_hall";
	});
	REQUIRE(it != doors.end());
	CHECK(std::hypot(it->x - 290.f, it->z - 144.2f) < 1.f);
}

TEST_CASE(
	"order-commander: the town speaks Germanic, the village outside its walls Baltic; guards fight as men-at-arms"
) {
	int townsfolk = 0, balts = 0, guards = 0;
	for (const PlacedWalker& w : town().region.text.walkers) {
		CAPTURE(w.id);
		const NpcRow& row = person(w.id);
		const bool inside = w.x < 352.f;
		if (row.id == "anno" || row.id == "kuno")
			continue; // the monks (plan monk-walker) know the Olden tongue too: priest_walkers_test.cpp
		CHECK(row.speaks == (inside ? Strings{"germanic"} : Strings{"baltic"}));
		const bool guard = row.fights == "order_guard";
		(guard ? guards : inside ? townsfolk : balts)++;
	}
	CHECK(guards == 5);
	CHECK(townsfolk >= 8);
	CHECK(balts >= 4);
	const MonsterRow *order = town().tables.monster("order_guard"), *hunter = town().tables.monster("baltic_guard");
	REQUIRE(order != nullptr);
	REQUIRE(hunter != nullptr);
	CHECK(order->hp > 2 * hunter->hp);
}

TEST_CASE("order-commander: every walker gets to its way's end and back, the watches stand still") {
	const Town& t = town();
	std::vector<Obstacle> decor;
	for (const PlacedDecor& d : t.region.text.decor)
		for (const CollisionBox& box : t.tables.decorRow(d.id)->box.boxes)
			decor.push_back(Obstacle{box, d.x, t.region.heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	Walkers walkers(t.region, t.tables, decor, 7);
	const OutdoorGround outdoor(t.region);
	const ObstacleGround ground(outdoor, decor);
	const PartySpot party{20.f, 0.f, 20.f, 1.7f};
	const auto& placed = t.region.text.walkers;
	std::vector<bool> reached(placed.size(), false), back(placed.size(), false);
	std::vector<float> furthest(placed.size(), 0.f);
	for (float time = 0.f; time < 420.f; time += 0.05f) {
		walkers.update(t.region, ground, party, 0.05f);
		for (size_t i = 0; i < placed.size(); i++) {
			const Walker& w = walkers.all[i];
			const PlacedWalker& p = placed[i];
			const float home = std::hypot(w.x - p.x, w.z - p.z);
			furthest[i] = std::max(furthest[i], home);
			if (p.path.empty())
				continue;
			reached[i] = reached[i] || std::hypot(w.x - p.path.back().first, w.z - p.path.back().second) < 1.f;
			back[i] = back[i] || (reached[i] && home < 1.f);
		}
	}
	for (size_t i = 0; i < placed.size(); i++) {
		CAPTURE(placed[i].id);
		CAPTURE(walkers.all[i].x);
		CAPTURE(walkers.all[i].z);
		if (!placed[i].path.empty())
			CHECK(back[i]);
		else if (placed[i].radius > 0.f)
			CHECK(furthest[i] > 1.f);
		else
			CHECK(furthest[i] < 0.5f);
	}
}
