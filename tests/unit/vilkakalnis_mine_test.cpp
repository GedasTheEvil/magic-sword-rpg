// The old mine under Vilkakalnis (plan vilkakalnis-mine), on the shipped map and tables: its door and the region's lead
// to each other, who holds it, what it pays, the clues lie where nobody can miss them for good, the gate has no way in;
// the steward's two quests in their order, met by the nykštukai alone; no text names who bought.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/tsv.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr const char* MINE = "vilkakalnis-mine";
constexpr const char* CLUES[] = {"tally_loads", "black_wire", "foreign_cloth", "black_cube"};

struct Shipped {
	Tables tables;
	PartyTables party;
	IndoorMap mine;
	Region land;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::optional<IndoorMap> mine = loadIndoor(Paths::findDir(CONTENT_DIR "maps", MINE), *tables, errors);
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", "vilkakalnis"), *tables, errors);
		CHECK(errors.empty());
		REQUIRE(mine);
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(*mine), std::move(*land)};
	}();
	return s;
}

const QuestRow& quest(const char* id) {
	const QuestRow* row = shipped().party.quest(id);
	REQUIRE(row != nullptr);
	return *row;
}

QuestTalk talk(Party& party, const char* id) {
	return talkQuest(shipped().tables, shipped().party, party, 0, quest(id), [](const ItemRow&) {
		return ItemCells{};
	});
}

bool offers(const Party& party, const char* id) {
	return std::ranges::contains(questsOf(shipped().party, party, "mantrimas"), &quest(id));
}

void done(Party& party, const char* id) { party.quests[id] = {.given = true, .met = true, .done = true}; }

} // namespace

TEST_CASE("vilkakalnis-mine: the plank door in the hill's foot and the mine's way out lead to each other") {
	const Shipped& s = shipped();
	const auto door = std::ranges::find(s.land.text.doors, MINE, &RegionDoor::map);
	REQUIRE(door != s.land.text.doors.end());
	CHECK(s.mine.entrance(door->entrance) != nullptr);
	REQUIRE(s.mine.doors.size() == 1); // and no other way out: the city's gate is shut
	CHECK(s.mine.doors[0].exit);
	CHECK(s.mine.doors[0].map == "vilkakalnis");
	CHECK(std::ranges::contains(s.mine.decor, "city_gate", &PlacedDecor::id));
}

TEST_CASE("vilkakalnis-mine: the four clues can all be found, none behind the secret door, the cloth in the hoard") {
	const Shipped& s = shipped();
	for (const char* clue : CLUES) {
		CAPTURE(clue);
		REQUIRE(s.tables.item(clue) != nullptr);
		const bool lies = std::ranges::contains(s.mine.items, clue, &LyingItem::item);
		const auto chest = std::ranges::find_if(s.mine.chests, [&](const PlacedChest& c) {
			return std::ranges::contains(c.holds, clue);
		});
		CHECK(lies != (chest != s.mine.chests.end()));
		if (chest != s.mine.chests.end())
			CHECK(chest->id == "hoard");
	}
	CHECK(s.mine.traps.size() == 2);
	CHECK(std::ranges::count_if(s.mine.chests, [](const PlacedChest& c) { return !c.trap.empty(); }) == 4);
}

TEST_CASE("vilkakalnis-mine: about 5000 gold in all: chests, purses and what the hoards hold to sell") {
	const Shipped& s = shipped();
	const auto average = [](const Dice& d) { return d.count * (d.sides + 1) / 2 + d.bonus; };
	int gold = 0, goods = 0;
	for (const PlacedChest& c : s.mine.chests) {
		const std::optional<Dice> dice = parseDice(c.gold);
		REQUIRE(dice);
		gold += average(*dice);
		for (const std::string& id : c.holds)
			goods += s.tables.item(id)->value;
	}
	for (const PlacedMonster& m : s.mine.monsters)
		gold += m.count * average(s.tables.monster(m.id)->gold);
	CAPTURE(gold);
	CAPTURE(goods);
	CHECK(gold + goods >= 4500);
	CHECK(gold + goods <= 5500);
}

TEST_CASE(
	"vilkakalnis-mine: the steward asks after the village; met by the last nykštukas, vermin or not; then the trade"
) {
	const Shipped& s = shipped();
	Party p = defaultParty(s.party);
	CHECK_FALSE(offers(p, "fort_mine"));
	for (const char* id : {"answer_call", "dukes_errand", "steward_roof", "fort_way", "fort_tent"})
		done(p, id);
	CHECK_FALSE(offers(p, "fort_mine"));
	done(p, "fort_village");
	CHECK(offers(p, "fort_mine"));
	CHECK_FALSE(offers(p, "fort_mine_trade"));
	CHECK(talk(p, "fort_mine").said == quest("fort_mine").offer);

	Monsters monsters(MonsterGround(s.mine), s.tables, {}, 1);
	const auto cleared = [&](const std::vector<std::string>& ids, const std::string& /*keys*/) {
		return std::ranges::none_of(monsters.all, [&](const Monster& m) {
			return m.alive() && std::ranges::contains(ids, m.row->id);
		});
	};
	int last = -1;
	for (int i = 0; i < static_cast<int>(monsters.all.size()); i++) {
		const Monster& m = monsters.all[static_cast<size_t>(i)];
		if (!m.row->model.starts_with("nykstukas"))
			continue;
		if (last >= 0)
			monsters.kill(last);
		last = i;
	}
	REQUIRE(last >= 0);
	CHECK(markKills(s.party, p, MINE, cleared).empty()); // one still digs
	monsters.kill(last);
	CHECK(markKills(s.party, p, MINE, cleared).size() == 1);
	CHECK(std::ranges::any_of(monsters.all, &Monster::alive)); // the rats and the bats of the old face
	const int purse = p.gold;
	CHECK(talk(p, "fort_mine").said == quest("fort_mine").done);
	CHECK(p.gold == purse + quest("fort_mine").gold);

	CHECK(talk(p, "fort_mine_trade").said == quest("fort_mine_trade").offer);
	for (const char* clue : CLUES) {
		CHECK(talk(p, "fort_mine_trade").said == quest("fort_mine_trade").waiting);
		InventoryGrid& grid = p.members[1].inventory;
		const auto cell = grid.freeCell(ItemCells{});
		REQUIRE(cell);
		CHECK(grid.place(Item{.id = clue}, cell->first, cell->second, ItemCells{}));
	}
	CHECK(talk(p, "fort_mine_trade").said == quest("fort_mine_trade").done);
	for (const char* clue : CLUES)
		CHECK(countInGrids(p, clue) == 0); // he keeps them
	CHECK(questDone(p, "fort_mine_trade"));
}

TEST_CASE("vilkakalnis-mine: somebody bought here, and no text says who") {
	const Shipped& s = shipped();
	std::string words = s.mine.header.title.value;
	for (const char* id : {"fort_mine", "fort_mine_trade"}) {
		const QuestRow& q = quest(id);
		words += q.offer + q.waiting + q.done + q.log;
	}
	for (const char* clue : CLUES)
		words += s.tables.item(clue)->description;
	words += s.tables.item("black_iron")->description;
	std::ifstream in(Paths::find(CONTENT_DIR "talk", "mantrimas.txt"));
	words.append(std::istreambuf_iterator<char>(in), {});
	CHECK(words.find("Whoever bought here") != std::string::npos);
	for (const char* secret : {"devil", "Devil", "Saturn", "worship", "raid", "the great one", "sky-iron"}) {
		CAPTURE(secret);
		CHECK(words.find(secret) == std::string::npos);
	}
}
