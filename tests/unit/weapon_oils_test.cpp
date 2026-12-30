// Weapon oils (plan weapon-oils): the Poison oil's mix and coat, applying (a new coat replaces the old), the refusals,
// the drop on a weapon in the grid and on the doll, the extra damage per hit (a bow's shot too), resisted and immune,
// the coat running out, the save round trip and an old save. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/weapon_oils.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <algorithm>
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
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p};
	}();
	return s;
}
const Tables& T() { return shipped().tables; }

Party party() {
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		c.inventory = {};
	return p;
}

Item oil(int power) { return Item{.id = "poison_oil", .power = power}; }
Item& hand(Character& c) { return c.doll[static_cast<size_t>(Slot::MainHand)]; }
constexpr double NOW = 1000.0;

} // namespace

TEST_CASE("weapon-oils: poison and dark make the oil, at normal rank; drunk, it poisons") {
	const AlchemyRow* mix = T().mix("potion_dark", "essence_poison");
	REQUIRE(mix != nullptr);
	CHECK(mix->result == "poison_oil");
	CHECK(mix->rank == Rank::Normal);
	Character c = party().members[0];
	const Drink d = drink(T(), c, oil(4), NOW);
	CHECK(d.drank);
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Poisoned)));
}

TEST_CASE("weapon-oils: a coat's damage and time by the oil's power; a new coat replaces the old") {
	const Character darius = party().members[0];
	Item sword{"sword"};
	const Coating first = coatWeapon(T(), darius, sword, oil(0), NOW);
	CHECK(first.done);
	CHECK(first.text == "Darius coats the Bronze sword with the Poison oil");
	CHECK(sword.coat == Coat{DamageType::Poison, 2, NOW + 60});
	CHECK(coatWeapon(T(), darius, sword, oil(10), NOW + 5).done);
	CHECK(sword.coat == Coat{DamageType::Poison, 4, NOW + 5 + 160}); // not added up
	CHECK(oilText(*T().item("poison_oil"), 10) == "Coats a weapon: poison damage +4 for 2 h 40 min");
	CHECK(coatText(sword.coat, NOW + 100) == "Coated: poison damage +4, 1 h 5 min left");
	CHECK(coatText(sword.coat, NOW + 164.5) == "Coated: poison damage +4, 1 min left");
	CHECK(
		std::ranges::contains(
			itemInfoBox(T(), shipped().party, sword, nullptr, NOW + 45).lines,
			"Coated: poison damage +4, 2 h left"
		)
	);
	const ItemInfoBox box = itemInfoBox(T(), shipped().party, oil(10));
	CHECK(box.type == "Weapon oil");
	CHECK(std::ranges::contains(box.lines, "Coats a weapon: poison damage +4 for 2 h 40 min"));
}

TEST_CASE("weapon-oils: only a weapon, whole, by one who can; refused, nothing changes") {
	const ItemRow& row = *T().item("poison_oil");
	CHECK(oils(row, *T().item("bow")));
	CHECK(oils(row, *T().item("crossbow")));
	CHECK_FALSE(oils(row, *T().item("leather_armour")));
	CHECK_FALSE(oils(row, *T().item("round_shield")));
	CHECK_FALSE(oils(*T().item("potion_healing"), *T().item("sword")));
	Character darius = party().members[0];
	Item sword{"sword"};
	sword.broken = true;
	const Coating broken = coatWeapon(T(), darius, sword, oil(4), NOW);
	CHECK_FALSE(broken.done);
	CHECK(broken.text == "The Bronze sword is broken: mend it first");
	sword.broken = false;
	darius.conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(coatWeapon(T(), darius, sword, oil(4), NOW).text == "Darius cannot do that now");
	CHECK_FALSE(sword.coat.on());
}

TEST_CASE("weapon-oils: a hit adds the coat's damage beside the enchantment's; the bow's coat is the shot's") {
	Character c = party().members[0];
	Rng rng(3);
	hand(c) = Item{"sword"};
	hand(c).coat = {DamageType::Poison, 3, NOW};
	std::vector<DamagePart> parts = rollEnchantmentDamage(T(), c, Blow::Melee, rng);
	REQUIRE(parts.size() == 1);
	CHECK(parts[0].type == DamageType::Poison);
	CHECK(parts[0].amount == 3);
	CHECK(rollEnchantmentDamage(T(), c, Blow::Shot, rng).empty());
	hand(c).enchantment = "of_fire";
	parts = rollEnchantmentDamage(T(), c, Blow::Melee, rng);
	REQUIRE(parts.size() == 2);
	CHECK(parts[0].type == DamageType::Fire);
	CHECK(parts[1].type == DamageType::Poison);
	hand(c).broken = true; // it gives nothing
	CHECK(rollEnchantmentDamage(T(), c, Blow::Melee, rng).empty());
	Item& bow = c.doll[static_cast<size_t>(Slot::Ranged)];
	bow = Item{"bow"};
	bow.coat = {DamageType::Poison, 2, NOW};
	CHECK(rollEnchantmentDamage(T(), c, Blow::Shot, rng).size() == 1);
	// The monster's poison resistance cuts it.
	MonsterRow rat = T().monsters.front();
	rat.resist[static_cast<size_t>(DamageType::Poison)] = 50;
	CHECK(resistedDamage(rat, DamageType::Poison, 4) == 2);
	rat.resist[static_cast<size_t>(DamageType::Poison)] = IMMUNE;
	CHECK(resistedDamage(rat, DamageType::Poison, 4) == 0);
}

TEST_CASE("weapon-oils: a coat wears off at its time, worn or in the grid, with a message") {
	Party p = party();
	hand(p.members[0]) = Item{"sword"};
	hand(p.members[0]).coat = {DamageType::Poison, 3, NOW + 10};
	Item dagger{"dagger"};
	dagger.coat = {DamageType::Poison, 3, NOW + 20};
	REQUIRE(p.members[1].inventory.place(dagger, 0, 0, {}));
	CHECK(expireCoats(T(), p, NOW + 9.9).empty());
	CHECK(expireCoats(T(), p, NOW + 10) == std::vector<std::string>{"The poison on Darius's Bronze sword wears off"});
	CHECK_FALSE(hand(p.members[0]).coat.on());
	CHECK(p.members[1].inventory.at(0, 0)->item.coat.on());
	CHECK(expireCoats(T(), p, NOW + 20) == std::vector<std::string>{"The poison on Rūta's Dagger wears off"});
	CHECK(p.members[1].inventory.at(0, 0)->item == Item{"dagger"});
}

TEST_CASE("weapon-oils: the oil dropped on a weapon in the grid or worn is used up; beside it on the doll, drunk") {
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Rng rng;
	Party p = party();
	Character& c = p.members[0];
	const auto cells = [&](const char* id) { return pictures.cells(*T().item(id)); };
	const auto middle = [&](int x, int y) {
		const ui::Rect r = gridRect(l, x, y, {});
		return std::pair{r.cx(), r.cy()};
	};
	const auto [ox, oy] = middle(0, 0);
	const auto [sx, sy] = middle(5, 0);
	REQUIRE(c.inventory.place(Item{"dagger"}, 5, 0, cells("dagger")));
	const auto pour = [&](float x, float y) {
		REQUIRE(c.inventory.place(oil(10), 0, 0, cells("poison_oil")));
		const std::optional<HeldItem> held = pickUp(T(), p, 0, l, pictures, ox, oy);
		REQUIRE(held);
		const DropTarget t = dropTarget(l, T(), c, *held, x, y, -1, &pictures);
		return std::pair{t.on, drop(T(), shipped().party, p, 0, *held, t, pictures, rng, NOW).text};
	};
	const auto [on, said] = pour(sx, sy);
	CHECK(on == DropOn::Oil);
	CHECK(said == "Darius coats the Dagger with the Poison oil");
	CHECK(c.inventory.items().size() == 1); // the oil used up
	CHECK(c.inventory.at(5, 0)->item.coat.damage == 4);

	// Worn: a point of the sword's picture on the doll.
	hand(c) = Item{"sword"};
	float wx = -1.f, wy = -1.f;
	for (float y = l.doll.y; y < l.doll.y + l.doll.h && wx < 0.f; y += 0.5f)
		for (float x = l.doll.x; x < l.doll.x + l.doll.w; x += 0.5f)
			if (dollItemAt(l, T(), c, pictures, x, y) == static_cast<int>(Slot::MainHand)) {
				wx = x;
				wy = y;
				break;
			}
	REQUIRE(wx >= 0.f);
	CHECK(pour(wx, wy).first == DropOn::Oil);
	CHECK(hand(c).coat.on());
	CHECK_FALSE(c.conditions.test(static_cast<size_t>(Condition::Poisoned)));
	CHECK(pour(l.doll.x + 0.2f, l.doll.y + 0.2f).first == DropOn::Doll);
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Poisoned)));

	// A broken weapon refuses: the oil goes back.
	c.inventory.at(5, 0)->item.broken = true;
	CHECK(pour(sx, sy).second == "The Dagger is broken: mend it first");
	CHECK(c.inventory.at(0, 0)->item == oil(10));
}
