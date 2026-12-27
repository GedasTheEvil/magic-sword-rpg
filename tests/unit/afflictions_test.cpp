// Conditions from monsters and what they do (plan party-conditions): the chance of a hit less the resistance, the drain
// by the clock that never kills, fumbles, no blow while afraid, no spell while insane, the rest of a diseased one, the
// herb woman's cure, the tables' columns.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/afflictions.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

struct World {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};

const World& world() {
	static const World w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables.has_value());
		REQUIRE(party.has_value());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return World{*tables, *party, talk};
	}();
	return w;
}

bool has(const Character& c, Condition k) { return c.conditions.test(static_cast<size_t>(k)); }

Party party() {
	Party p = defaultParty(world().party);
	for (Character& c : p.members) {
		c.resist = {};
		c.health = c.healthMax = 40;
	}
	return p;
}

MonsterRow biter(Condition condition, int percent) {
	MonsterRow row;
	row.name = "Biter";
	row.inflicts = {condition, percent};
	return row;
}

int chance(const Character& c, const MonsterRow& row) {
	return inflictChance(world().tables, world().party, c, row.inflicts);
}

} // namespace

TEST_CASE("party-conditions: a hit's chance, less that percent of it by the condition's resistance") {
	Party p = party();
	Character& c = p.members[0];
	const MonsterRow snake = biter(Condition::Poisoned, 40);
	const int bare = characterResistance(world().tables, c, DamageType::Poison);
	REQUIRE(bare == 0);
	CHECK(chance(c, snake) == 40);
	c.resist[static_cast<size_t>(Resistance::Poison)] = 50;
	CHECK(chance(c, snake) == 20);
	c.resist[static_cast<size_t>(Resistance::Poison)] = 100;
	CHECK(chance(c, snake) == 0);
	c.resist[static_cast<size_t>(Resistance::Poison)] = 0;
	c.resist[static_cast<size_t>(Resistance::Body)] = 100; // another type's: no help
	CHECK(chance(c, snake) == 40);
	CHECK(chance(c, biter(Condition::Diseased, 40)) == 0);
	CHECK(chance(c, MonsterRow{}) == 0);
}

TEST_CASE("party-conditions: a sure hit sets it once, with its minute; the dead and a guarded one are spared") {
	Party p = party();
	Character& c = p.members[0];
	Rng rng(3);
	const MonsterRow ghost = biter(Condition::Afraid, 100);
	const auto hit = [&](Character& who, double now) {
		return inflict(world().tables, world().party, who, ghost.inflicts, now, rng);
	};
	CHECK(hit(c, 100.0) == "; " + c.name + " is afraid");
	CHECK(has(c, Condition::Afraid));
	CHECK(hit(c, 200.0).empty()); // has it: its time stays
	CHECK(c.conditionSince[static_cast<size_t>(Condition::Afraid)] == doctest::Approx(100.0));

	p.members[1].conditions.set(static_cast<size_t>(Condition::Dead));
	CHECK(hit(p.members[1], 100.0).empty());

	Buff guard; // Steady Mind's from master
	guard.spell = "steady_mind";
	guard.effect = SpellEffect::Cure;
	guard.condition = Condition::Afraid;
	guard.until = 1000.0;
	p.members[2].buffs.push_back(guard);
	CHECK(hit(p.members[2], 100.0).empty());
	CHECK_FALSE(has(p.members[2], Condition::Afraid));
}

TEST_CASE("party-conditions: the drain follows the clock, however it is cut, and leaves the last point") {
	const ConditionRow& poison = world().party.condition(Condition::Poisoned);
	REQUIRE(poison.drain > 0);
	Party once = party();
	setCondition(once.members[0], Condition::Poisoned, 1000.0);
	Party often = once;
	const double end = 1000.0 + 5.0 * poison.every;
	drainConditions(world().party, once, 1000.0, end);
	CHECK(once.members[0].health == 40 - 5 * poison.drain);
	CHECK(once.members[1].health == 40);
	for (double at = 1000.0; at < end; at += 0.25)
		drainConditions(world().party, often, at, at + 0.25);
	CHECK(often.members[0].health == once.members[0].health);

	drainConditions(world().party, once, end, end + 100000.0); // a long journey
	CHECK(once.members[0].health == 1);
	CHECK_FALSE(has(once.members[0], Condition::Unconscious));

	once.members[0].health = -3; // unconscious already: no worse
	drainConditions(world().party, once, 0.0, end);
	CHECK(once.members[0].health == -3);
}

TEST_CASE("party-conditions: the game's drain starts at the clock it finds (a new game, a load)") {
	GameState g;
	g.party = party();
	setCondition(g.party.members[0], Condition::Poisoned, 0.0);
	g.time.minutes = 5000.0;
	drainParty(world().party, g);
	CHECK(g.party.members[0].health == 40);
	g.time.minutes += world().party.condition(Condition::Poisoned).every;
	drainParty(world().party, g);
	CHECK(g.party.members[0].health == 40 - world().party.condition(Condition::Poisoned).drain);
}

TEST_CASE("party-conditions: the cursed fumble about as often as the table says, the others never") {
	Party p = party();
	Rng rng(5);
	const auto count = [&](const Character& c) {
		int n = 0;
		for (int i = 0; i < 2000; i++)
			n += fumbles(world().party, c, rng) ? 1 : 0;
		return n;
	};
	setCondition(p.members[1], Condition::Poisoned, 0.0);
	CHECK(count(p.members[0]) == 0);
	CHECK(count(p.members[1]) == 0);
	setCondition(p.members[0], Condition::Cursed, 0.0);
	const int expected = 20 * world().party.condition(Condition::Cursed).fumble;
	CHECK(count(p.members[0]) == doctest::Approx(expected).epsilon(0.15));
}

TEST_CASE("party-conditions: the afraid strike no blow, a bow still shoots; the insane cast nothing") {
	Party p = party();
	Character& c = p.members[0];
	c.doll = {};
	CHECK(chooseBlow(world().tables, c, 1.f, 1.f) == Blow::Melee);
	setCondition(c, Condition::Afraid, 0.0);
	CHECK(chooseBlow(world().tables, c, 1.f, 1.f) == Blow::None);
	const auto bow = std::ranges::find(world().tables.items, ItemKind::Ranged, &ItemRow::kind);
	REQUIRE(bow != world().tables.items.end());
	for (Item& worn : c.doll) // at the bow's own place, whichever it is
		worn.id = bow->id;
	CHECK(chooseBlow(world().tables, c, 1.f, 1.f) == Blow::Shot);

	const SpellRow& spell = world().tables.spells.front();
	Character& caster = p.members[1];
	caster.spells = {spell.id};
	caster.mana = 100;
	CHECK(canCast(world().party, caster, spell, false) == CastCheck::Ok);
	setCondition(caster, Condition::Insane, 0.0);
	CHECK(canCast(world().party, caster, spell, false) == CastCheck::Insane);
}

TEST_CASE("party-conditions: a rest gives the diseased mana but no health, and wakes them") {
	Party p = party();
	for (Character& c : p.members) {
		c.health = 7;
		c.mana = 0;
	}
	setCondition(p.members[0], Condition::Diseased, 0.0);
	setCondition(p.members[1], Condition::Diseased, 0.0);
	p.members[1].health = -2;
	updateHealthConditions(p.members[1]);
	rested(p);
	CHECK(p.members[0].health == 7);
	CHECK(p.members[0].mana == p.members[0].manaMax);
	CHECK(has(p.members[0], Condition::Diseased));
	CHECK(p.members[1].health == 1);
	CHECK_FALSE(has(p.members[1], Condition::Unconscious));
	CHECK(p.members[2].health == 40);
}

TEST_CASE("party-conditions: a party all paralysed or stoned wakes able to fight") {
	Party p = party();
	for (Character& c : p.members)
		c.conditions.set(static_cast<size_t>(Condition::Paralysed));
	p.members[0].conditions.set(static_cast<size_t>(Condition::Stoned));
	REQUIRE(partyDown(world().party, p));
	wakeParty(p);
	CHECK_FALSE(partyDown(world().party, p));
}

TEST_CASE("party-conditions: Žieda cures weakness, poison and disease for her price; her tile shows only when needed") {
	const NpcRow* zieda = world().tables.npc("zieda");
	const BuildingRow* house = world().tables.building("herb_woman");
	REQUIRE(zieda != nullptr);
	REQUIRE(house != nullptr);
	REQUIRE(house->cure > 0);
	const Talker who{zieda, &world().talk.at(zieda->talk), nullptr, house};
	Party p = party();
	p.gold = house->cure;
	// Her tile, after her quest's (plan talk-tiles-order); none: Leave.
	const auto cure = [&] {
		const std::vector<TalkOption> tiles = talkOptions(who, p, world().tables, world().party);
		const auto it = std::ranges::find(tiles, TalkOption::Kind::Cure, &TalkOption::kind);
		return it != tiles.end() ? *it : tiles.back();
	};
	CHECK(cure().kind != TalkOption::Kind::Cure);
	setCondition(p.members[0], Condition::Diseased, 0.0);
	setCondition(p.members[0], Condition::Cursed, 0.0);
	setCondition(p.members[2], Condition::Poisoned, 0.0);
	p.members[0].health = 5;
	REQUIRE(cure().kind == TalkOption::Kind::Cure);
	CHECK(cure().enabled);
	const TalkAct done = act(cure(), who, p, world().tables, world().party, 0, [](const ItemRow&) {
		return ItemCells{};
	});
	CHECK_FALSE(done.message.empty());
	CHECK(p.gold == 0);
	CHECK_FALSE(has(p.members[0], Condition::Diseased));
	CHECK(has(p.members[0], Condition::Cursed)); // the temple's
	CHECK_FALSE(has(p.members[2], Condition::Poisoned));
	CHECK(p.members[0].health == 5);
	setCondition(p.members[1], Condition::Weak, 0.0);
	CHECK_FALSE(cure().enabled); // the purse is empty
	CHECK_FALSE(cureParty(p, house->cure));
}

TEST_CASE("party-conditions: the `inflicts` cell and its errors; the plague rat's disease; no early paralysis") {
	const MonsterRow* rat = world().tables.monster("rat_plague");
	REQUIRE(rat != nullptr);
	CHECK(rat->inflicts.condition == Condition::Diseased);
	CHECK(rat->inflicts.percent > 0);
	for (const MonsterRow& m : world().tables.monsters) {
		CAPTURE(m.id);
		CHECK(m.inflicts.condition != Condition::Paralysed);
		CHECK(m.inflicts.condition != Condition::Stoned);
	}
	for (const char* cell : {"poisoned", "poisoned 20", "sleepy 20%", "dead 5%", "poisoned 0%", "poisoned 20% x"}) {
		CAPTURE(cell);
		MapErrors errors("m");
		(void)parseMonsters(
			std::string(
				"id\tname\tfamily\ttier\tmodel\tsize\thp\tdamage\tinflicts\nrat\tRat\trat\t1\trat\t1\t5\t1d2\t"
			) + cell +
				"\n",
			errors
		);
		CHECK(errors.all().size() == 1);
	}
}

TEST_CASE("monster-spells: paralysis wears off after 120 minutes, or with a rest; the others stay") {
	CHECK(world().party.condition(Condition::Paralysed).wears == 120);
	for (const ConditionRow& row : world().party.conditions)
		CHECK((row.condition == Condition::Paralysed || row.wears == 0));
	Party p = party();
	setCondition(p.members[0], Condition::Paralysed, 100.0);
	setCondition(p.members[0], Condition::Cursed, 100.0);
	setCondition(p.members[1], Condition::Paralysed, 150.0);
	drainConditions(world().party, p, 100.0, 219.0);
	CHECK(has(p.members[0], Condition::Paralysed));
	drainConditions(world().party, p, 219.0, 220.0);
	CHECK_FALSE(has(p.members[0], Condition::Paralysed));
	CHECK(has(p.members[0], Condition::Cursed));
	CHECK(has(p.members[1], Condition::Paralysed));
	rested(p);
	CHECK_FALSE(has(p.members[1], Condition::Paralysed));
	CHECK(has(p.members[0], Condition::Cursed));
}

TEST_CASE("magic-master-self: Ward of the Flesh keeps off five ills, one less each time, then it is gone") {
	Party p = party();
	Character& c = p.members[0];
	Rng rng(1);
	const auto bitten = [&](Condition k) { return inflict(world().tables, world().party, c, {k, 100}, 1000.0, rng); };
	addBuff(c.buffs, {"ward_of_flesh", SpellEffect::Ward, Skill::Body, Rank::Master, 2, 2000.0});
	CHECK(bitten(Condition::Afraid).contains("afraid")); // no ill of the flesh
	CHECK(bitten(Condition::Poisoned) == "; Darius is warded from being poisoned");
	CHECK_FALSE(has(c, Condition::Poisoned));
	CHECK(bitten(Condition::Stoned) == "; Darius is warded from being stoned, the ward is used up");
	CHECK_FALSE(has(c, Condition::Stoned));
	CHECK(c.buffs.empty());
	CHECK(bitten(Condition::Diseased) == "; Darius is diseased");
	CHECK(has(c, Condition::Diseased));
}
