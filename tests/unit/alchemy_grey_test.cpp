// The grey potion and its two (plan alchemy-grey): the rows at master and the explosion below, health and mana back
// every ten minutes (frame by frame and over a rest the same), the end, of a spell and a potion the stronger, the info
// line, never found. On the shipped tables. The save: save_game_test.cpp.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/afflictions.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/weapon_oils.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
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
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p};
	}();
	return s;
}
const Tables& T() { return shipped().tables; }
constexpr double NOW = 1000.0;
const Item SLOW_HEALING{.id = "potion_health_regen", .power = 20};
const Item DEEP_WELL{.id = "potion_mana_regen", .power = 20};

// The default party, its first member hurt and out of mana with room for all a potion gives.
Party hurtParty() {
	Party p = defaultParty(shipped().party);
	Character& c = p.members[0];
	c.healthMax = c.manaMax = 500;
	c.health = 10;
	c.mana = 0;
	c.buffs.clear();
	return p;
}

} // namespace

TEST_CASE(
	"alchemy-grey: white and dark make grey at master, grey and an essence the slow potions; an expert explodes"
) {
	const auto row = [](const std::string& a, const std::string& b, const std::string& result) {
		CAPTURE(result);
		const AlchemyRow* mix = T().mix(a, b);
		REQUIRE(mix != nullptr);
		CHECK(mix == T().mix(b, a));
		Rng rng;
		Character c = defaultParty(shipped().party).members[1];
		c.health = c.healthMax = 1000;
		const Item one{.id = a, .power = 10}, other{.id = b, .power = 12};
		c.skills[static_cast<size_t>(Skill::Alchemy)] = {7, Rank::Expert};
		CHECK(brew(T(), c, one, other, rng).outcome == BrewOutcome::Exploded);
		CHECK(c.health < 1000);
		c.skills[static_cast<size_t>(Skill::Alchemy)] = {7, Rank::Master};
		const Brew made = brew(T(), c, one, other, rng);
		CHECK(made.outcome == BrewOutcome::Brewed);
		CHECK(made.result == Item{.id = result, .power = 21});
	};
	row("potion_white", "potion_dark", "potion_grey");
	row("potion_grey", "essence_health", "potion_health_regen");
	row("potion_grey", "essence_magic", "potion_mana_regen");
	// Yellow and the elements: the user's open question, they explode for a master too.
	for (const char* id :
		 {"essence_poison", "essence_fire", "essence_earth", "essence_body", "essence_water", "essence_air"})
		CHECK(T().mix("potion_grey", id) == nullptr);
	CHECK(mixTier(T(), "potion_grey") == Rank::Master);
}

TEST_CASE("alchemy-grey: 3 health every 10 minutes at power 20, 20 times, frame by frame and over a rest the same") {
	Party p = hurtParty();
	Character& c = p.members[0];
	REQUIRE(drink(T(), c, SLOW_HEALING, NOW).drank);
	CHECK(c.health == 10); // nothing at once
	regenerate(p, NOW, NOW + 9.9);
	CHECK(c.health == 10);
	regenerate(p, NOW + 9.9, NOW + 10);
	CHECK(c.health == 13);
	Party rest = p;
	for (int m = 10; m < 480; m++)
		regenerate(p, NOW + m, NOW + m + 1);
	regenerate(rest, NOW + 10, NOW + 480);
	CHECK(c.health == 10 + 60);
	CHECK(rest.members[0].health == 10 + 60);
	CHECK(c.mana == 0);
}

TEST_CASE("alchemy-grey: the deep well gives mana the same way, up to the maximum, none to the dead") {
	Party p = hurtParty();
	Character& c = p.members[0];
	REQUIRE(drink(T(), c, DEEP_WELL, NOW).drank);
	regenerate(p, NOW, NOW + 100);
	CHECK(c.mana == 30);
	CHECK(c.health == 10);
	c.manaMax = 32;
	regenerate(p, NOW + 100, NOW + 150);
	CHECK(c.mana == 32);
	c.mana = 5;
	REQUIRE(setCondition(c, Condition::Dead, NOW));
	regenerate(p, NOW + 150, NOW + 200);
	CHECK(c.mana == 5);
}

TEST_CASE("alchemy-grey: a slow healing wakes an unconscious one") {
	Party p = hurtParty();
	Character& c = p.members[0];
	c.health = -2;
	updateHealthConditions(c);
	REQUIRE_FALSE(conscious(c));
	REQUIRE(drink(T(), c, SLOW_HEALING, NOW).drank);
	regenerate(p, NOW, NOW + 10);
	CHECK(c.health == 1);
	CHECK(conscious(c));
}

TEST_CASE("alchemy-grey: of Slow Mending and the potion the stronger counts, the weaker goes on after it") {
	const auto after = [](int mending, double until, double step) {
		Party p = hurtParty();
		Character& c = p.members[0];
		addBuff(c.buffs, Buff{"slow_mending", SpellEffect::Regen, Skill::Body, Rank::Expert, mending, until});
		REQUIRE(drink(T(), c, SLOW_HEALING, NOW).drank); // 3 a tick until NOW + 200
		for (double at = NOW; at < NOW + 480; at += step)
			regenerate(p, at, at + step);
		return c.health - 10;
	};
	for (const double step : {1.0, 480.0}) {
		CAPTURE(step);
		CHECK(after(2, NOW + 240, step) == 20 * 3 + 4 * 2); // the spell is weaker and longer
		CHECK(after(4, NOW + 100, step) == 10 * 4 + 10 * 3); // stronger and shorter
	}
}

TEST_CASE("alchemy-grey: the same potion again replaces the first, its end is said, its line in the info box") {
	GameState g;
	g.party = hurtParty();
	Character& c = g.party.members[0];
	REQUIRE(drink(T(), c, SLOW_HEALING, NOW).drank);
	REQUIRE(drink(T(), c, SLOW_HEALING, NOW + 50).drank);
	REQUIRE(drink(T(), c, DEEP_WELL, NOW + 50).drank);
	REQUIRE(c.buffs.size() == 2);
	CHECK(c.buffs[0].until == doctest::Approx(NOW + 250));
	g.time.minutes = NOW + 249;
	CHECK(endBuffs(T(), g).empty());
	g.time.minutes = NOW + 250;
	CHECK(endBuffs(T(), g) == std::vector<std::string>{"Potion of slow healing ends", "Potion of the deep well ends"});
	CHECK(potionText(*T().item("potion_health_regen"), 20) == "+3 health every 10 minutes for 3 h 20 min");
	CHECK(potionText(*T().item("potion_mana_regen"), 9) == "+1 mana every 10 minutes for 1 h 30 min");
	CHECK(potionText(*T().item("potion_grey"), 20).empty());
}

TEST_CASE(
	"alchemy-grey: the grey potion is never found, so it cannot stand in for a master's potion in Milda's quest"
) {
	CHECK(treasureLevel(*T().item("potion_grey")) == 0);
	CHECK(treasureLevel(*T().item("potion_health_regen")) == treasureLevel(*T().item("potion_attack")));
	for (const ShopRow& shop : shipped().party.shops)
		for (const auto& [item, count] : shop.stock)
			CHECK(item != "potion_grey");
}
