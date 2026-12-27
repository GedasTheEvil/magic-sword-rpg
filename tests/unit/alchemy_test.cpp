// Alchemy (plan alchemy-base): alchemy.tsv's rows and checks, a brew in either order, a reagent in a bottle with no
// skill, the power per rank, the explosions (a pair not in the table, a rank too low, two potions with no Alchemy,
// white and dark below master) and their tiers, the drinks by power, the bottle an expert keeps, the brew dropped in a
// grid. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <format>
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

// Rūta, the herbalist, with Alchemy at `level` and `rank` (level 0: none), full health.
Character brewer(int level, Rank rank = Rank::Normal) {
	Character c = defaultParty(shipped().party).members[1];
	c.skills[static_cast<size_t>(Skill::Alchemy)] = {level, rank};
	c.health = c.healthMax;
	return c;
}

Brew brewOf(Character& c, const char* held, const char* target, Rng& rng) {
	return brew(shipped().tables, c, Item{.id = held}, Item{.id = target}, rng);
}

std::vector<std::string> alchemyErrors(const std::string& text) {
	MapErrors errors("alchemy.tsv");
	parseAlchemy(text, shipped().tables, errors);
	return errors.all();
}

} // namespace

TEST_CASE("alchemy: the skill's power is its level times its rank's factor, 1, 2, 3, 5; 0 unknown") {
	CHECK(skillPower({0, Rank::Normal}) == 0);
	CHECK(skillPower({3, Rank::Normal}) == 3);
	CHECK(skillPower({3, Rank::Expert}) == 6);
	CHECK(skillPower({3, Rank::Master}) == 9);
	CHECK(skillPower({3, Rank::Grandmaster}) == 15);
}

TEST_CASE("alchemy: every shipped row brews its result, in either order, at its rank") {
	const Tables& tables = shipped().tables;
	REQUIRE(tables.alchemy.size() >= 12);
	Rng rng;
	for (const AlchemyRow& row : tables.alchemy) {
		CAPTURE(row.line);
		Character c = brewer(row.rank ? 4 : 0, row.rank.value_or(Rank::Normal));
		for (const bool swapped : {false, true}) {
			const Brew b = brewOf(
				c,
				(swapped ? row.input2 : row.input1).c_str(),
				(swapped ? row.input1 : row.input2).c_str(),
				rng
			);
			CHECK(b.outcome == BrewOutcome::Brewed);
			CHECK(b.result.id == row.result);
			// brewPower: a basic reagent adds its 1; two potions of power 0 leave the brewer's.
			CHECK(b.result.power == skillPower(c.skill(Skill::Alchemy)) + (row.rank ? 0 : 1));
		}
		CHECK(c.health == c.healthMax);
	}
	// The plan's colours and mixes.
	CHECK(tables.mix("bilberry", "empty_bottle")->result == "essence_magic");
	CHECK(tables.mix("empty_bottle", "chanterelle")->result == "essence_health");
	CHECK(tables.mix("wormwood", "empty_bottle")->result == "essence_poison");
	CHECK(tables.mix("snowdrop", "empty_bottle")->result == "potion_white");
	CHECK(tables.mix("nightshade", "empty_bottle")->result == "potion_dark");
	CHECK(tables.mix("potion_white", "essence_poison")->result == "potion_antidote");
	CHECK(tables.mix("essence_health", "potion_white")->result == "potion_healing");
	CHECK(tables.mix("essence_magic", "potion_white")->result == "potion_mana");
}

TEST_CASE("alchemy: a reagent in a bottle needs no skill (its own power 1); the Alchemy power adds to it") {
	Rng rng;
	Character fighter = brewer(0);
	Brew b = brewOf(fighter, "bilberry", "empty_bottle", rng);
	CHECK(b.outcome == BrewOutcome::Brewed);
	CHECK(b.result == Item{.id = "essence_magic", .power = 1});
	CHECK(b.text == "Rūta brews the Essence of magic");
	Character herbalist = brewer(3);
	CHECK(brewOf(herbalist, "lingonberry", "empty_bottle", rng).result.power == 4);
	Character expert = brewer(3, Rank::Expert);
	CHECK(brewOf(expert, "essence_health", "potion_white", rng).result == Item{.id = "potion_healing", .power = 6});
}

TEST_CASE("alchemy: explosions: two potions with no skill, a pair not in the table, white and dark below master") {
	Rng rng;
	Character c = brewer(0);
	Brew b = brewOf(c, "essence_poison", "potion_white", rng); // a normal row, no Alchemy
	CHECK(b.outcome == BrewOutcome::Exploded);
	CHECK(b.result.empty());
	CHECK(b.damage >= EXPLOSION_NONE.min());
	CHECK(b.damage <= EXPLOSION_NONE.max()); // two colours: the small tier
	CHECK(b.text == std::format("The mixture explodes! Rūta takes {} damage", b.damage));
	CHECK(c.health == c.healthMax - b.damage);
	Character expert = brewer(5, Rank::Expert);
	CHECK(brewOf(expert, "potion_white", "potion_dark", rng).outcome == BrewOutcome::Exploded); // grey: master's
	CHECK(brewOf(expert, "chanterelle", "potion_white", rng).outcome == BrewOutcome::Exploded); // no row
	// A healing potion (a normal mix) in it: the normal tier's dice.
	expert.health = expert.healthMax = 1000;
	b = brewOf(expert, "potion_healing", "essence_magic", rng);
	CHECK(b.outcome == BrewOutcome::Exploded);
	CHECK(b.damage >= EXPLOSION_DICE[0].min());
	CHECK(b.damage <= EXPLOSION_DICE[0].max());
	// Unconscious: no brew, nothing changes.
	c.conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(brewOf(c, "bilberry", "empty_bottle", rng).outcome == BrewOutcome::Refused);
}

TEST_CASE("alchemy: the same potion on itself is refused, every one at any skill: nothing lost, no damage") {
	Rng rng;
	int potions = 0;
	for (const ItemRow& row : shipped().tables.items) {
		if (row.kind != ItemKind::Potion)
			continue;
		CAPTURE(row.id);
		potions++;
		for (Character c : {brewer(0), brewer(10, Rank::Grandmaster)}) {
			const Brew b = brewOf(c, row.id.c_str(), row.id.c_str(), rng);
			CHECK(b.outcome == BrewOutcome::Refused);
			CHECK(b.text == "Both are the " + row.name + ": nothing to brew");
			CHECK(c.health == c.healthMax);
		}
	}
	CHECK(potions > 10);
}

TEST_CASE("alchemy: a rank too low explodes; the tiers by the rows that make an input") {
	Tables tables = shipped().tables;
	tables.alchemy.push_back({"potion_healing", "potion_mana", "potion_might", Rank::Master, 99});
	Rng rng;
	Character expert = brewer(9, Rank::Expert);
	Character master = brewer(9, Rank::Master);
	CHECK(
		brew(tables, expert, Item{.id = "potion_mana"}, Item{.id = "potion_healing"}, rng).outcome ==
		BrewOutcome::Exploded
	);
	CHECK(
		brew(tables, master, Item{.id = "potion_mana"}, Item{.id = "potion_healing"}, rng).outcome ==
		BrewOutcome::Brewed
	);
	CHECK_FALSE(mixTier(tables, "bilberry"));
	CHECK_FALSE(mixTier(tables, "empty_bottle"));
	CHECK_FALSE(mixTier(tables, "essence_magic"));
	CHECK(mixTier(tables, "potion_healing") == Rank::Normal);
	CHECK(mixTier(tables, "potion_might") == Rank::Master);
	CHECK(explosionDice(Rank::Grandmaster) == Dice{20, 10, 0});
}

TEST_CASE("alchemy: alchemy.tsv's checks: items, a potion result, the rank, each pair once") {
	const std::string head = "input1\tinput2\tresult\trank\n";
	CHECK(alchemyErrors(head + "bilberry\tempty_bottle\tessence_magic\tnone\n").empty());
	CHECK(
		alchemyErrors(head + "nope\tempty_bottle\tessence_magic\tnone\n") ==
		std::vector<std::string>{"alchemy.tsv:2: input1: 'nope' is not an item"}
	);
	CHECK(
		alchemyErrors(head + "bilberry\tempty_bottle\tsword\tnone\n") ==
		std::vector<std::string>{"alchemy.tsv:2: result: 'sword' is not a potion"}
	);
	CHECK(alchemyErrors(head + "bilberry\tempty_bottle\tessence_magic\tchief\n").size() == 1);
	CHECK(
		alchemyErrors(
			head + "bilberry\tempty_bottle\tessence_magic\tnone\nempty_bottle\tbilberry\tessence_health\tnone\n"
		) == std::vector<std::string>{"alchemy.tsv:3: input2: the pair again (first on line 2)"}
	);
}

TEST_CASE("alchemy: the drinks by power: +1 per 2 for healing and mana, an essence's flat 3, yellow poisons") {
	const Tables& tables = shipped().tables;
	Character c = brewer(0);
	c.health = 1;
	c.mana = 0;
	CHECK(drink(tables, c, Item{.id = "potion_healing", .power = 3}, 0.0).drank);
	CHECK(c.health == 1 + 6);
	CHECK(drink(tables, c, Item{.id = "potion_mana", .power = 10}, 0.0).drank);
	CHECK(c.mana == std::min(10, c.manaMax));
	c.health = 1;
	CHECK(drink(tables, c, Item{.id = "essence_health", .power = 15}, 0.0).drank);
	CHECK(c.health == 4);
	c.mana = 0;
	CHECK(drink(tables, c, Item{.id = "essence_magic", .power = 15}, 0.0).drank);
	CHECK(c.mana == std::min(3, c.manaMax));
	const Drink yellow = drink(tables, c, Item{.id = "essence_poison"}, 42.0);
	CHECK(yellow.text == "Rūta drinks the Essence of poison: it is poison");
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Poisoned)));
	CHECK(c.conditionSince[static_cast<size_t>(Condition::Poisoned)] == 42.0);
	CHECK(
		drink(tables, c, Item{.id = "potion_white"}, 0.0).text == "Rūta drinks the White potion: it tastes of nothing"
	);
	// A bought one: its row's power (the Healing potion's 10: + 10 health as before).
	CHECK(knownItem(*tables.item("potion_healing")).power == 10);
	CHECK(foundItem(tables, "potion_healing").power == 10);
	CHECK(potionAmount(*tables.item("potion_healing"), 10) == 10);
}

TEST_CASE("alchemy: in the grid: a reagent dropped on a bottle brews in its cell; a drink's bottle kept by an expert") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Rng rng;
	Party party = defaultParty(pt);
	Character& ruta = party.members[1];
	ruta.inventory = {};
	ruta.skills[static_cast<size_t>(Skill::Alchemy)] = {3, Rank::Normal};
	const auto cell = [&](int x, int y) {
		const ui::Rect r = gridRect(l, x, y, {});
		return std::pair{r.cx(), r.cy()};
	};
	const auto cells = [&](const char* id) { return pictures.cells(*tables.item(id)); };
	REQUIRE(ruta.inventory.place(Item{.id = "empty_bottle"}, 4, 2, cells("empty_bottle")));
	REQUIRE(ruta.inventory.place(Item{.id = "bilberry"}, 0, 0, cells("bilberry")));
	auto [px, py] = cell(0, 0);
	std::optional<HeldItem> held = pickUp(tables, party, 1, l, pictures, px, py);
	REQUIRE(held);
	auto [bx, by] = cell(4, 3); // the bottle's lower cell
	DropTarget t = dropTarget(l, tables, ruta, *held, bx, by, -1);
	CHECK(t.on == DropOn::Mix);
	CHECK(drop(tables, pt, party, 1, *held, t, pictures, rng, 0.0).text == "Rūta brews the Essence of magic");
	REQUIRE(ruta.inventory.items().size() == 1);
	CHECK(ruta.inventory.at(4, 2)->item == Item{.id = "essence_magic", .power = 4});
	// Not a brew: a sword over the essence is just no room.
	REQUIRE(ruta.inventory.place(Item{.id = "dagger"}, 0, 0, cells("dagger")));
	held = pickUp(tables, party, 1, l, pictures, px, py);
	CHECK(dropTarget(l, tables, ruta, *held, bx, by, -1).on == DropOn::Grid);
	putBack(party, *held);
	// The same potion on it: refused, both stay where they were.
	const Item second{.id = "essence_magic", .power = 7};
	REQUIRE(ruta.inventory.take(0, 0));
	REQUIRE(ruta.inventory.place(second, 0, 0, cells("essence_magic")));
	held = pickUp(tables, party, 1, l, pictures, px, py);
	REQUIRE(held);
	t = dropTarget(l, tables, ruta, *held, bx, by, -1);
	CHECK(
		drop(tables, pt, party, 1, *held, t, pictures, rng, 0.0).text ==
		"Both are the Essence of magic: nothing to brew"
	);
	REQUIRE(ruta.inventory.at(0, 0) != nullptr);
	CHECK(ruta.inventory.at(0, 0)->item == second);
	CHECK(ruta.inventory.at(4, 2)->item == Item{.id = "essence_magic", .power = 4});
	ruta.inventory.take(0, 0);
	// Drunk on the doll: a normal alchemist breaks the bottle, an expert keeps it where the potion was.
	ruta.mana = 0;
	std::tie(px, py) = cell(4, 2);
	const auto drinkIt = [&] {
		held = pickUp(tables, party, 1, l, pictures, px, py);
		REQUIRE(held);
		t = dropTarget(l, tables, ruta, *held, l.doll.cx(), l.doll.cy(), -1);
		return drop(tables, pt, party, 1, *held, t, pictures, rng, 0.0).text;
	};
	CHECK(drinkIt() == "Rūta drinks the Essence of magic");
	CHECK(ruta.inventory.at(4, 2) == nullptr);
	ruta.skills[static_cast<size_t>(Skill::Alchemy)] = {3, Rank::Expert};
	REQUIRE(ruta.inventory.place(Item{.id = "essence_magic"}, 4, 2, cells("essence_magic")));
	CHECK(drinkIt() == "Rūta drinks the Essence of magic");
	REQUIRE(ruta.inventory.at(4, 2) != nullptr);
	CHECK(ruta.inventory.at(4, 2)->item.id == "empty_bottle");
	// The info box shows a potion's power.
	CHECK(
		itemInfoBox(tables, pt, Item{.id = "essence_health", .power = 3}).lines == std::vector<std::string>{"Power: 3"}
	);
}
