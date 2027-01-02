// The family by the lake (plan family-easter-egg): a father and two sons on Laumežeris' far shore.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/talk.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

TEST_CASE("family-easter-egg: the three stand in Pagirys once each, with a portrait and a talk, and trade nothing") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
	const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
	REQUIRE(region.has_value());
	CHECK(errors.empty());
	for (const char* id : {"gediminas", "laurynas", "arnas"}) {
		CAPTURE(id);
		const NpcRow* row = tables->npc(id);
		REQUIRE(row != nullptr);
		CHECK(row->building.empty());
		CHECK(row->fights == "villager"); // the default: no fighter of their own
		CHECK(std::filesystem::exists(std::string("media/textures/npcs/laumkiemis/") + id + ".png"));
		REQUIRE(talk.contains(id));
		CHECK(talk.at(id).topics.size() >= 2);
		CHECK(talk.at(id).skills.empty());
		CHECK(talk.at(id).ranks.empty());
		CHECK(std::ranges::count(region->text.walkers, id, &PlacedWalker::id) == 1);
	}
}
