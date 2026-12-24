// The world's per-frame rules on the GameState (plan exploration-split, src/rules/world_update.h): the party's fall
// and wake, the kill goals' messages, the buffs' ends, the maxima. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/combat.h"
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

TEST_CASE("fall-damage: nothing under 6 m, then 10 % of maximum health for each full metre above 5") {
	CHECK(fallDamage(5.9f, 100) == 0);
	CHECK(fallDamage(6.f, 100) == 10);
	CHECK(fallDamage(5.9999f, 100) == 10); // a 6 m edge measured short
	CHECK(fallDamage(10.f, 100) == 50);
	CHECK(fallDamage(20.f, 100) == 100);
	CHECK(fallDamage(6.f, 9) == 1); // always hurts
}

TEST_CASE("fall-damage: everyone standing is hurt, never dead; the dead and the stoned untouched") {
	GameState g = game();
	for (Character& c : g.party.members)
		c.health = c.healthMax = 100;
	g.party.members[2].conditions.set(static_cast<size_t>(Condition::Dead));
	g.party.members[3].conditions.set(static_cast<size_t>(Condition::Stoned));
	CHECK(hurtByFall(g.party, 8.f, false) == "The party fell 8 m: 30 % of their health");
	CHECK(g.party.members[0].health == 70);
	CHECK(g.party.members[1].health == 70);
	CHECK(g.party.members[2].health == 100);
	CHECK(g.party.members[3].health == 100);

	CHECK(hurtByFall(g.party, 30.f, false) == "The party fell 30 m: 100 % of their health");
	const Character& c = g.party.members[0];
	CHECK(c.health == 1 - c.attribute(Attribute::Endurance));
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	CHECK_FALSE(c.conditions.test(static_cast<size_t>(Condition::Dead)));
	CHECK(partyDown(shipped().party, g.party));
	hurtByFall(g.party, 30.f, false); // already at the floor: no worse
	CHECK(c.health == 1 - c.attribute(Attribute::Endurance));
}

TEST_CASE("fall-damage: half into water, none with Feather Fall") {
	GameState g = game();
	for (Character& c : g.party.members)
		c.health = c.healthMax = 100;
	CHECK(hurtByFall(g.party, 10.f, true) == "The party fell 10 m into water: 25 % of their health");
	CHECK(g.party.members[0].health == 75);
	addBuff(g.party.buffs, Buff{.spell = "feather_fall", .effect = SpellEffect::FeatherFall, .until = 1e9});
	CHECK(hurtByFall(g.party, 20.f, false).empty());
	CHECK(g.party.members[0].health == 75);
}
