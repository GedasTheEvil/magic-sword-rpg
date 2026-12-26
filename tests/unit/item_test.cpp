// Unidentified items (plan unidentified-items): which are found unidentified, their "Unknown" names, their magic off
// until identified, the Identify item skill's power by rank, the item cells of party_default.tsv.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/character.h"
#include "../../src/rules/item.h"
#include "../../src/world/tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include <climits>
#include <optional>
#include <string>
#include <vector>

namespace {

Tables smallTables() {
	MapErrors errors("t.tsv");
	Tables t;
	const std::string head = "id\tname\tpicture\tmodel\ttexture\tvalue";
	addItems(
		t,
		parseItems(head + "\tskill\tdamage\nsword\tSword\t\t\t\t100\tsword\t3d3\n", ItemKind::Melee, errors),
		errors
	);
	addItems(
		t,
		parseItems(
			head + "\tslot\tskill\tarmour\nhelm\tHelm\t\t\t\t20\thead\tmedium_armour\t2\n",
			ItemKind::Armour,
			errors
		),
		errors
	);
	addItems(
		t,
		parseItems(
			head + "\tslot\nring\tRing\t\t\t\t50\tring\namulet\tAmulet\t\t\t\t40\tneck\n",
			ItemKind::Jewellery,
			errors
		),
		errors
	);
	addItems(
		t,
		parseItems(
			head + "\tidentify\nheal\tHealing\t\t\t\t25\t\nmight\tMight\t\t\t\t60\t3\n",
			ItemKind::Potion,
			errors
		),
		errors
	);
	addItems(t, parseItems(head + "\nberry\tBerry\t\t\t\t2\n", ItemKind::Reagent, errors), errors);
	t.enchantments = parseEnchantments(
		"id\tname\tapplies\teffect\tamount\tlevels\tprice_factor\n"
		"of_might\tof Might\tany\tmight\t1d5\t1-4\t1.5\n"
		"of_fire\tof Fire\tweapon\tdamage_fire\t1d6\t2-6\t2\n"
		"of_ward\tof the Ward\tworn\tresist_fire\t2d5+5\t4-6\t1.5\n",
		errors
	);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	return t;
}

Character identifier(int level, Rank rank) {
	Character c;
	c.name = "Eglė";
	c.skills[static_cast<size_t>(Skill::IdentifyItem)] = {level, rank};
	return c;
}

} // namespace

TEST_CASE("found unidentified: an enchanted item, or one whose identify column is above 0") {
	const Tables t = smallTables();
	CHECK(foundItem(t, "sword").identified);
	CHECK(identifyDifficulty(t, {"sword"}) == 0);
	CHECK(foundItem(t, "heal").identified); // identify empty: known
	CHECK_FALSE(foundItem(t, "might").identified);
	CHECK(identifyDifficulty(t, {"might"}) == 3);
	const Item ring = foundItem(t, "ring", "of_might", 3);
	CHECK_FALSE(ring.identified);
	CHECK(identifyDifficulty(t, ring) == 1); // the enchantment's lowest level
	CHECK(identifyDifficulty(t, foundItem(t, "helm", "of_ward", 12)) == 4);
}

TEST_CASE("an unidentified item: 'Unknown' and its type, its magic off, its value hidden by the screens") {
	const Tables t = smallTables();
	Item ring = foundItem(t, "ring", "of_might", 3);
	CHECK(itemName(t, ring) == "Unknown ring");
	CHECK(activeEnchantment(t, ring) == nullptr); // the magic does not work
	ring.identified = true;
	CHECK(itemName(t, ring) == "Ring of Might");
	REQUIRE(activeEnchantment(t, ring) != nullptr);
	CHECK(activeEnchantment(t, ring)->effect == Effect::Might);
	CHECK(enchantmentText(*activeEnchantment(t, ring), ring.amount) == "Might +3");
	CHECK(itemValue(t, ring) == 75); // 50 x 1.5
	CHECK(itemValue(t, {"sword"}) == 100);

	CHECK(unknownName(*t.item("sword")) == "Unknown sword");
	CHECK(unknownName(*t.item("helm")) == "Unknown helm");
	CHECK(unknownName(*t.item("amulet")) == "Unknown amulet");
	CHECK(unknownName(*t.item("might")) == "Unknown potion");
	CHECK(unknownName(*t.item("berry")) == "Unknown item");
	CHECK(enchantmentText(*t.enchantment("of_fire"), 0) == "Fire damage 1d6");
	CHECK(enchantmentText(*t.enchantment("of_ward"), 12) == "Fire resistance +12");
}

TEST_CASE("Identify item: level times the rank's factor, grandmaster anything; at the item's difficulty or above") {
	const Tables t = smallTables();
	CHECK(identifyPower({}) == 0);
	CHECK(identifyPower({3, Rank::Normal}) == 3);
	CHECK(identifyPower({4, Rank::Expert}) == 8);
	CHECK(identifyPower({7, Rank::Master}) == 21);
	CHECK(identifyPower({10, Rank::Grandmaster}) == INT_MAX);

	Item potion = foundItem(t, "might"); // difficulty 3
	Character none = identifier(0, Rank::Normal);
	CHECK(identify(t, none, potion) == IdentifyCheck::NoSkill);
	Character novice = identifier(2, Rank::Normal);
	CHECK(identify(t, novice, potion) == IdentifyCheck::TooHard);
	CHECK_FALSE(potion.identified);
	Character expert = identifier(2, Rank::Expert);
	CHECK(identify(t, expert, potion) == IdentifyCheck::Ok);
	CHECK(potion.identified);
	CHECK(identify(t, expert, potion) == IdentifyCheck::Known);
	Item sword{"sword"};
	CHECK(canIdentify(t, none, sword) == IdentifyCheck::Known); // plain: always known
}

TEST_CASE("an item in a table cell: id, id+enchantment, id+enchantment=amount") {
	const Tables t = smallTables();
	std::string error;
	CHECK(parseItem(t, "sword", error) == Item{"sword"});
	CHECK(parseItem(t, "ring+of_might=4", error) == Item{"ring", "of_might", 4, false});
	CHECK(parseItem(t, "ring+of_might", error)->amount == 3); // the middle of 1d5
	CHECK(parseItem(t, "sword+of_fire", error) == Item{"sword", "of_fire", 0, false});

	const auto fails = [&](const char* text, const char* why) {
		error.clear();
		CHECK_MESSAGE(!parseItem(t, text, error), text);
		CHECK_MESSAGE(error.find(why) != std::string::npos, error);
	};
	fails("spoon", "no item 'spoon'");
	fails("ring+of_luck", "no enchantment 'of_luck'");
	fails("ring+of_fire", "'ring' cannot carry 'of_fire' (applies: weapon)");
	fails("berry+of_might", "'berry' cannot carry 'of_might'");
	fails("ring+of_might=6", "not a number from 1 to 5");
	fails("ring+of_might=x", "not a number from 1 to 5");
	fails("sword+of_fire=3", "a damage enchantment takes no amount");
}
