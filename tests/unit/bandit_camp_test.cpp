// The bandit camp in Pagirys (plan bandit-camp), the first lair, on the shipped map and tables: its door and the
// region's lead to each other, who holds it, what it pays, the brooch in the last chest, Butvilė's quest.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr const char* CAVE = "bandit-camp";
constexpr const char* BROOCH = "wedding_brooch"; // the item and the quest
constexpr int LAIR_GOLD = 1500; // its row in plan bandits-thieves

struct Shipped {
	Tables tables;
	PartyTables party;
	IndoorMap cave;
	Region land;
};

const Shipped& shipped() {
	static const Shipped SHIPPED = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::optional<IndoorMap> cave = loadIndoor(Paths::findDir(CONTENT_DIR "maps", CAVE), *tables, errors);
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
		CHECK(errors.empty());
		REQUIRE(cave);
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(*cave), std::move(*land)};
	}();
	return SHIPPED;
}

// Those of the lair: the cave's and the camp's outside (`id camp_...` in region.map).
std::vector<PlacedMonster> lair() {
	std::vector<PlacedMonster> all = shipped().cave.monsters;
	std::ranges::copy_if(shipped().land.text.monsters, std::back_inserter(all), [](const PlacedMonster& m) {
		return m.key.starts_with("camp_");
	});
	return all;
}

int count(const char* id) {
	int n = 0;
	for (const PlacedMonster& m : lair())
		n += m.id == id ? m.count : 0;
	return n;
}

int average(const Dice& d) { return d.count * (d.sides + 1) / 2 + d.bonus; }

} // namespace

TEST_CASE("bandit-camp: the plank door behind the fire and the cave's way out lead to each other") {
	const Shipped& s = shipped();
	const auto door = std::ranges::find(s.land.text.doors, CAVE, &RegionDoor::map);
	REQUIRE(door != s.land.text.doors.end());
	CHECK(s.cave.entrance(door->entrance) != nullptr);
	REQUIRE(s.cave.doors.size() == 1);
	CHECK(s.cave.doors[0].exit);
	CHECK(s.cave.doors[0].map == "pagirys");
}

TEST_CASE("bandit-camp: seven bandits, two archers, a leader and no captain; a kill stays dead, outside too") {
	CHECK(count("bandit") == 7);
	CHECK(count("bandit_archer") == 2);
	CHECK(count("bandit_leader") == 1);
	CHECK(count("bandit_captain") == 0);
	const Shipped& s = shipped();
	CHECK(s.tables.monster("bandit_leader")->hp > s.tables.monster("bandit")->hp);
	int outside = 0;
	for (const PlacedMonster& m : s.land.text.monsters)
		if (m.key.starts_with("camp_")) {
			outside++;
			CHECK(m.once);
		}
	CHECK(outside == 1); // the watchman
}

TEST_CASE("bandit-camp: about 1500 gold in all, within 20 %: purses, chests and what the chests hold to sell") {
	const Shipped& s = shipped();
	int gold = 0, goods = 0;
	for (const PlacedChest& c : s.cave.chests) {
		const std::optional<Dice> dice = parseDice(c.gold);
		REQUIRE(dice);
		gold += average(dice.value_or(Dice{}));
		for (const std::string& id : c.holds)
			goods += s.tables.item(id)->value;
	}
	for (const PlacedMonster& m : lair())
		gold += m.count * average(s.tables.monster(m.id)->gold);
	CAPTURE(gold);
	CAPTURE(goods);
	CHECK(gold + goods >= LAIR_GOLD * 8 / 10);
	CHECK(gold + goods <= LAIR_GOLD * 12 / 10);
}

TEST_CASE("bandit-camp: two chests; the leader's alone is trapped and holds the brooch") {
	const Shipped& s = shipped();
	REQUIRE(s.cave.chests.size() == 2);
	for (const PlacedChest& c : s.cave.chests) {
		CAPTURE(c.id);
		CHECK(std::ranges::contains(c.holds, BROOCH) == (c.id == "den"));
		CHECK(c.trap.empty() == (c.id != "den"));
	}
}

TEST_CASE("bandit-camp: Butvilė asks for her brooch, waits, takes it: 200 gold, 800 experience, +3 with the Balts") {
	const Shipped& s = shipped();
	Party p = defaultParty(s.party);
	const QuestRow* quest = s.party.quest(BROOCH);
	REQUIRE(quest != nullptr);
	CHECK(std::ranges::contains(questsOf(s.party, p, "butvile"), quest)); // from the start
	const auto talk = [&] {
		return talkQuest(s.tables, s.party, p, 0, *quest, [](const ItemRow&) { return ItemCells{}; });
	};
	CHECK(talk().said == quest->offer);
	CHECK(talk().said == quest->waiting);
	const int gold = p.gold;
	const auto experience = p.members[0].experience;
	InventoryGrid& grid = p.members[1].inventory;
	const auto cell = grid.freeCell(ItemCells{});
	REQUIRE(cell);
	const auto [column, row] = cell.value_or(std::pair{0, 0});
	CHECK(grid.place(Item{.id = BROOCH}, column, row, ItemCells{}));
	CHECK(talk().said == quest->done);
	CHECK(p.gold == gold + 200);
	CHECK(p.members[0].experience == experience + 800);
	CHECK(questDone(p, BROOCH));
	CHECK(countInGrids(p, BROOCH) == 0);
	CHECK(quest->reputation.empty()); // the default: +3 with the faction of the land
	CHECK(s.land.text.header.faction.value == "baltic");
}

TEST_CASE("bandit-camp: no word of the devil worshippers in the first region") {
	const Shipped& s = shipped();
	const QuestRow* quest = s.party.quest(BROOCH);
	REQUIRE(quest != nullptr);
	std::string words = quest->offer + quest->waiting + quest->done + quest->log + s.tables.item(BROOCH)->description;
	for (const std::string& shout : s.tables.monster("bandit_leader")->shouts)
		words += shout;
	for (const char* secret : {"devil", "Devil", "Saturn", "worship", "stranger", "black"}) {
		CAPTURE(secret);
		CHECK(words.find(secret) == std::string::npos);
	}
}
