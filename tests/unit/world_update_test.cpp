// The world's per-frame rules on the GameState (plan exploration-split, src/rules/world_update.h): the party's fall
// and wake, the kill goals' messages, the buffs' ends, the maxima. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/world_update.h"
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

GameState game() {
	GameState g;
	g.party = defaultParty(shipped().party);
	g.mapDir = CONTENT_DIR "maps/regions/pagirys/";
	return g;
}

} // namespace

TEST_CASE("world update: the whole party down fades out DOWN_FADE_SECONDS, then wakes with half its gold") {
	GameState g = game();
	g.party.gold = 100;
	CHECK_FALSE(updateDown(g, false, 1.f).fell);
	CHECK(g.downFor < 0.f);
	const DownStep fell = updateDown(g, true, 0.5f);
	CHECK(fell.fell);
	CHECK_FALSE(fell.woke);
	CHECK(g.downFor == doctest::Approx(0.5f));
	CHECK_FALSE(updateDown(g, true, 1.f).fell); // counted once
	const DownStep woke = updateDown(g, true, DOWN_FADE_SECONDS);
	CHECK(woke.woke);
	CHECK(g.downFor < 0.f);
	CHECK(g.waking);
	CHECK(g.party.gold == 50);
}

TEST_CASE("world update: a kill goal met on its map says to go back to the giver, once given") {
	const auto cleared = [](const std::vector<std::string>&) { return true; };
	const QuestRow& q = *shipped().party.quest("granary_rats");
	GameState g = game();
	CHECK(questGoalsMet(shipped().tables, shipped().party, g, cleared).empty()); // not given: met, no message
	GameState given = game();
	talkQuest(shipped().tables, shipped().party, given.party, 0, q, [](const ItemRow&) { return ItemCells{}; });
	const std::vector<std::string> said = questGoalsMet(shipped().tables, shipped().party, given, cleared);
	REQUIRE(said.size() == 1);
	CHECK(said[0] == "Quest goal met: back to " + shipped().tables.npc(q.giver)->name);
	CHECK(questGoalsMet(shipped().tables, shipped().party, given, cleared).empty()); // once
}

TEST_CASE("world update: a buff ended by the clock says so") {
	GameState g = game();
	Rng rng(1);
	g.party.members[1].skills[static_cast<size_t>(Skill::Fire)] = {2, Rank::Normal};
	REQUIRE(castOnParty(
				shipped().tables,
				shipped().party,
				g.party,
				1,
				-1,
				*shipped().tables.spell("torchlight"),
				g.time.minutes,
				rng
	)
				.worked);
	CHECK(endBuffs(shipped().tables, g).empty());
	g.time.minutes += 120; // 2 hours at level 2
	CHECK(endBuffs(shipped().tables, g) == std::vector<std::string>{"Torchlight ends"});
}
