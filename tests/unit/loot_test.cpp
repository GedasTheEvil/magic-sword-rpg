// What a corpse carries (plan monster-loot; src/rules/loot.h).

#include "../../external/doctest/doctest.h"
#include "../../src/rules/loot.h"
#include "../../src/core/paths.h"
#include "../../src/rules/item.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {
const Tables& T() {
	static const std::optional<Tables> tables = [] {
		std::vector<std::string> errors;
		return loadTables(CONTENT_DIR "tables/", errors);
	}();
	REQUIRE(tables);
	return *tables;
}

MonsterRow carrier(int percent, int level) {
	MonsterRow m;
	m.treasurePercent = percent;
	m.treasureLevel = level;
	return m;
}
} // namespace

TEST_CASE("monster-loot: an item's treasure level: by its value, its own column, never for a key or a rune stone") {
	CHECK(treasureLevel(*T().item("hunting_knife")) == 1);
	CHECK(treasureLevel(*T().item("axe")) == 2);
	CHECK(treasureLevel(*T().item("sword")) == 3);
	CHECK(treasureLevel(*T().item("plate_armour")) == 4);
	CHECK(treasureLevel(*T().item("knights_plate")) == 6);
	CHECK(treasureLevel(*T().item("leitis_armour")) == 0);
	CHECK(treasureLevel(*T().item("leitis_spear")) == 0);
	CHECK(treasureLevel(*T().item("rune_fire_bolt")) == 0);
	CHECK(treasureLevel(*T().item("granary_key")) == 0);
	CHECK(treasureLevel(*T().item("chanterelle")) == 0);
}

TEST_CASE("monster-loot: the roll keeps to the monster's level and the one below, in items and enchantments") {
	for (int level = 1; level <= MAX_TREASURE_LEVEL; level++) {
		Rng rng(static_cast<std::uint64_t>(level));
		std::set<ItemKind> kinds;
		int magic = 0;
		for (int i = 0; i < 400; i++) {
			const std::string text = rollLoot(T(), carrier(100, level), rng);
			std::string error;
			const std::optional<Item> item = parseItem(T(), text, error);
			CAPTURE(text);
			REQUIRE_MESSAGE(item, error);
			const ItemRow& row = *T().item(item->id);
			const int at = treasureLevel(row);
			CHECK((at == level || at == level - 1));
			kinds.insert(row.kind);
			if (item->enchantment.empty())
				continue;
			magic++;
			const EnchantmentRow& e = *T().enchantment(item->enchantment);
			CHECK(e.levelMin <= level);
			CHECK(e.levelMax >= level);
			CHECK(canCarry(row, e));
			CHECK_FALSE(item->identified);
		}
		CHECK(!kinds.empty());
		if (level <= 5)
			CHECK(magic > 0);
	}
}

TEST_CASE("monster-loot: the chance is the row's; the same seed gives the same item; most vermin carry none") {
	Rng rng(7);
	int found = 0;
	for (int i = 0; i < 1000; i++)
		found += rollLoot(T(), carrier(30, 2), rng).empty() ? 0 : 1;
	CHECK(found > 230);
	CHECK(found < 370);
	Rng a(3), b(3);
	CHECK(rollLoot(T(), carrier(100, 3), a) == rollLoot(T(), carrier(100, 3), b));
	CHECK(rollLoot(T(), *T().monster("rat"), a).empty());
	CHECK(T().monster("drowned_walker")->treasureLevel == 2);
	CHECK(T().monster("drowned_walker")->treasurePercent == 40);
}

TEST_CASE("repair-identify-in-use: every effect has an enchantment row; the old six keep their ids") {
	for (size_t e = 0; e < EFFECT_NAMES.size(); e++) {
		CAPTURE(EFFECT_NAMES[e]);
		CHECK(std::ranges::any_of(T().enchantments, [&](const EnchantmentRow& row) {
			return static_cast<size_t>(row.effect) == e;
		}));
	}
	for (const char* key : {
			 "ring_gem+of_might=3",
			 "amulet+of_health=7",
			 "sword+of_fire",
			 "bow+of_frost",
			 "iron_helm+of_protection=2",
			 "leather_armour+of_fire_ward=12",
		 }) {
		CAPTURE(key);
		std::string error;
		const std::optional<Item> item = parseItem(T(), key, error);
		REQUIRE_MESSAGE(item, error);
		CHECK(itemKey(*item) == key);
	}
}

TEST_CASE("repair-identify-in-use: loot of treasure levels 1 to 4 brings up the new enchantments") {
	Rng rng(3);
	std::set<std::string> seen;
	for (int level = 1; level <= 4; level++)
		for (int i = 0; i < 4000; i++) {
			std::string error;
			const std::optional<Item> item = parseItem(T(), rollLoot(T(), carrier(100, level), rng), error);
			if (item)
				seen.insert(item->enchantment);
		}
	for (const EnchantmentRow& e : T().enchantments)
		if (e.levelMin <= 4) {
			CAPTURE(e.id);
			CHECK(seen.contains(e.id));
		}
}

TEST_CASE("repair-identify-in-use: whoever breaks gear stands on a shipped map or guards a town") {
	std::set<std::string> placed;
	for (const auto& file : std::filesystem::recursive_directory_iterator(CONTENT_DIR "maps")) {
		if (file.path().extension() != ".map" || file.path().string().contains("/test/"))
			continue;
		std::ifstream in(file.path());
		std::string word, id;
		for (std::string line; std::getline(in, line);)
			if (std::istringstream words(line); words >> word >> id && word == "monster")
				placed.insert(id);
	}
	for (const NpcRow& npc : T().npcs)
		placed.insert(npc.fights);
	for (const MonsterRow& m : T().monsters)
		if (m.breaks > 0) {
			CAPTURE(m.id);
			CHECK(placed.contains(m.id));
		}
	for (const char* id : {"ooze", "drowned_walker", "withered_keeper", "bear_old", "order_guard", "leitis_guard"}) {
		CAPTURE(id);
		CHECK(T().monster(id)->breaks > 0);
	}
}
