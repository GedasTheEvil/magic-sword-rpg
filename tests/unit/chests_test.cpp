// The dungeons' chests (plan dungeon-chests; src/rules/chests.h): a map's `chest` line and its errors, what is in one,
// opened once, what finds no room stays, the key, who is near enough, the save, an old save, the shipped ones.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/chests.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/world/links.h"
#include "../../src/world/map_check.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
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

PlacedChest read(const std::string& text, bool indoors = true) {
	MapErrors errors("m");
	const std::vector<MapLine> lines = splitMapLines(text);
	const std::optional<PlacedChest> chest = readPlacedChest(lines.at(0), indoors, errors);
	REQUIRE_MESSAGE(errors.empty(), errors.all()[0]);
	REQUIRE(chest);
	return *chest;
}

// A room with water over its lower west half, and `lines`: the errors of reading and checking it.
std::vector<std::string> roomErrors(const std::string& lines, IndoorMap* out = nullptr) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(
		"indoor room\ntextures cave_floor cave_ceiling cave_wall\nwater -0.5\nentrance in 7 0 1\n"
		"sector low floor -0.8 ceil 3 poly 0,0 4,0 4,4 0,4\nsector dry floor 0 ceil 3 poly 4,0 8,0 8,4 4,4\n" +
			lines,
		errors
	);
	checkIndoor(map, shipped().tables, errors);
	if (out != nullptr)
		*out = std::move(map);
	return errors.all();
}

bool has(const std::vector<std::string>& lines, const std::string& part) {
	return std::ranges::any_of(lines, [&](const std::string& l) { return l.contains(part); });
}

// The default party before chests, their stream and tables.
struct Opening {
	Party party = defaultParty(shipped().party);
	ChestState chests;
	Rng rng{3};
	ItemCells cells{1, 1};

	explicit Opening(std::vector<PlacedChest> placed, const MapState& state = {}) {
		party.gold = 0;
		chests.enter(state, std::move(placed), shipped().tables);
	}
	ChestState::Opened open(size_t i = 0, int selected = 0) {
		return chests.open(i, {shipped().tables, shipped().party, party, selected, rng, [this](const ItemRow&) {
								   return cells;
							   }});
	}
	[[nodiscard]] size_t carried() const {
		size_t n = 0;
		for (const Character& c : party.members)
			n += c.inventory.items().size();
		return n;
	}
};

const SaveTables& saveTables() {
	static const SaveTables t{shipped().tables, shipped().party, MEDIA_DIR};
	return t;
}

} // namespace

TEST_CASE("dungeon-chests: the line indoors and outdoors, and its errors") {
	const PlacedChest c = read(
		"chest nook 1 -2 3 level 3 yaw 90 gold 6d10 items 2 key granary_key holds dagger potion_mana"
	);
	CHECK(c.id == "nook");
	CHECK(c.y == doctest::Approx(-2.f));
	CHECK(c.z == doctest::Approx(3.f));
	CHECK(c.yawDeg == doctest::Approx(90.f));
	CHECK(c.level == 3);
	CHECK(c.gold == "6d10");
	CHECK(c.items == 2);
	CHECK(c.key == "granary_key");
	CHECK(c.holds == std::vector<std::string>{"dagger", "potion_mana"});
	const PlacedChest out = read("chest barrow 1 3 level 2", false);
	CHECK(out.z == doctest::Approx(3.f));
	CHECK(out.items == 1);
	CHECK(out.gold.empty());

	CHECK(roomErrors("chest a 6 0 2 level 1\nchest b 7 0 3 level 6 holds dagger\n").empty());
	CHECK(has(roomErrors("chest a 6 0 2 level 7\n"), "level must be 1 to 6"));
	CHECK(has(roomErrors("chest a 6 0 2 yaw 90\n"), "expected 'level'"));
	CHECK(has(roomErrors("chest a 6 0 2 level 1 gold much\n"), "no dice"));
	CHECK(has(roomErrors("chest a 6 0 2 level 1 holds\n"), "without its value"));
	CHECK(has(roomErrors("chest a 6 0 2 level 1 holds excalibur\n"), "unknown item 'excalibur'"));
	CHECK(has(roomErrors("chest a 6 0 2 level 1 key excalibur\n"), "unknown item 'excalibur'"));
	CHECK(has(roomErrors("chest a 6 0 2 level 1\nchest a 7 0 3 level 1\n"), "chest 'a' again"));
	CHECK(has(roomErrors("chest a 60 0 2 level 1\n"), "in no sector"));
	CHECK(has(roomErrors("chest a 6 1 2 level 1\n"), "does not stand on the floor"));
	CHECK(has(roomErrors("chest a 2 -0.8 2 level 1\n"), "stands in the water"));
}

TEST_CASE("dungeon-chests: its items are of its level or the one below, always so many; its gold by the level") {
	const Tables& t = shipped().tables;
	for (int level = 1; level <= MAX_TREASURE_LEVEL; level++) {
		PlacedChest c;
		c.level = level;
		c.items = 2;
		c.holds = {"dagger"};
		Rng rng(static_cast<std::uint64_t>(level));
		for (int i = 0; i < 60; i++) {
			const std::vector<std::string> items = chestItems(t, c, rng);
			REQUIRE(items.size() == 3);
			CHECK(items[2] == "dagger");
			for (size_t k = 0; k < 2; k++) {
				std::string error;
				const std::optional<Item> item = parseItem(t, items[k], error);
				REQUIRE_MESSAGE(item, error);
				const int at = treasureLevel(*t.item(item->id));
				CHECK((at == level || at == level - 1));
			}
			const int gold = chestGold(c, rng);
			CHECK(gold >= level * CHEST_GOLD_TIMES);
			CHECK(gold <= level * CHEST_GOLD_SIDES * CHEST_GOLD_TIMES);
		}
	}
	PlacedChest own;
	own.gold = "6d10";
	Rng rng(5);
	for (int i = 0; i < 60; i++) {
		const int gold = chestGold(own, rng);
		CHECK(gold >= 6);
		CHECK(gold <= 60);
	}
}

TEST_CASE("dungeon-chests: opened once: the gold in the purse, the items in the selected one's pack") {
	Opening o({read("chest a 0 0 0 level 1 gold 40 items 0 holds dagger potion_mana")});
	CHECK(o.chests.left() == 1);
	CHECK(o.chests.hint(0) == "Chest: Space to open");
	const ChestState::Opened first = o.open(0, 2);
	const std::string who = o.party.members[2].name;
	CHECK(first.opened);
	CHECK(first.took);
	CHECK(o.party.gold == 40);
	CHECK(o.party.members[2].inventory.items().size() == 2);
	CHECK(first.text.starts_with("The chest: 40 gold; " + who + " takes the "));
	CHECK(first.text.contains(" and the "));
	CHECK(o.chests.opened(0));
	CHECK(o.chests.empty(0));
	CHECK(o.chests.left() == 0);
	const ChestState::Opened again = o.open(0, 2);
	CHECK_FALSE(again.opened);
	CHECK_FALSE(again.took);
	CHECK(again.text == "The chest is empty");
	CHECK(o.party.gold == 40);
	CHECK(o.carried() == 2);
}

TEST_CASE("dungeon-chests: hired help takes its share of the gold") {
	Opening o({read("chest a 0 0 0 level 1 gold 100 items 0")});
	const HirelingRow& row = shipped().party.hirelings.front();
	REQUIRE(row.share > 0);
	o.party.hirelings.push_back({.npc = "", .profession = row.id});
	const ChestState::Opened done = o.open();
	CHECK(o.party.gold == 100 - row.share);
	CHECK(done.text.contains("of it to the hired help"));
}

TEST_CASE("dungeon-chests: what finds no room stays in it, tried again as it is opened again") {
	Opening o({read("chest a 0 0 0 level 1 gold 40 items 0 holds dagger")});
	o.cells = {99, 99};
	const ChestState::Opened first = o.open();
	CHECK(first.opened);
	CHECK(first.text.contains("no room for the Dagger"));
	CHECK_FALSE(o.chests.empty(0));
	CHECK(o.chests.hint(0) == "Chest: Space to take what is left in it");
	CHECK(o.open().text == "No room for the Dagger");
	CHECK(o.party.gold == 40);
	MapState state; // the party leaves the map and comes back
	o.chests.store(state);
	Opening back({read("chest a 0 0 0 level 1 gold 40 items 0 holds dagger")}, state);
	const ChestState::Opened then = back.open();
	CHECK_FALSE(then.opened);
	CHECK(then.took);
	CHECK(then.text.ends_with(" takes the Dagger"));
	CHECK(back.party.gold == 0);
	CHECK(back.chests.empty(0));
}

TEST_CASE("dungeon-chests: a locked one opens to a party with its key") {
	Opening o({read("chest a 0 0 0 level 1 gold 40 key granary_key")});
	const ChestState::Opened locked = o.open();
	CHECK_FALSE(locked.opened);
	CHECK(locked.text == "Locked: it takes the " + shipped().tables.item("granary_key")->name);
	CHECK_FALSE(o.chests.opened(0));
	CHECK(o.party.gold == 0);
	REQUIRE(o.party.members[3].inventory.place(Item{"granary_key"}, 0, 0, {1, 1}));
	CHECK(o.open().opened);
	CHECK(o.party.gold == 40);
}

TEST_CASE("dungeon-chests: opened from 2 m, looking its way, in sight, on its own floor") {
	Opening o({read("chest a 0 0 0 level 1 items 0")});
	Body body;
	body.z = 1.8f;
	CHECK(o.chests.inReach(body, 0.f, {}) == 0);
	CHECK(o.chests.inReach(body, 180.f, {}) == -1); // behind
	CHECK(o.chests.reaches(0, body, {}));
	const ChestState::Sees wall = [](float, float, float) { return false; };
	CHECK(o.chests.inReach(body, 0.f, wall) == -1);
	CHECK_FALSE(o.chests.reaches(0, body, wall));
	body.z = 2.2f;
	CHECK(o.chests.inReach(body, 0.f, {}) == -1);
	body.z = 1.8f;
	body.feet = 3.f; // a gallery over it
	CHECK(o.chests.inReach(body, 0.f, {}) == -1);
	body.feet = 0.f;
	o.open(); // empty: nothing to come in reach of, a click still finds it
	CHECK(o.chests.inReach(body, 0.f, {}) == -1);
	const std::optional<ChestState::Hit> hit = o.chests.pick({0.f, 0.3f, 5.f, 0.f, 0.f, -1.f});
	REQUIRE(hit);
	CHECK(hit->chest == 0);
	CHECK(hit->distance > 4.f);
	CHECK_FALSE(o.chests.pick({3.f, 0.3f, 5.f, 0.f, 0.f, -1.f}));
}

TEST_CASE("dungeon-chests: saved and loaded: opened, what is left in it") {
	GameState g = newGameState(shipped().party, defaultParty(shipped().party), {.mapDir = "pagirys"});
	g.maps["bog-cave"].chests = {{"bank", {"dagger", "ring_gem+of_might=3"}}, {"nook", {}}};
	SaveHead head;
	head.map = g.mapDir;
	const std::string text = writeSave(g, head);
	std::string error;
	std::vector<std::string> warnings;
	const auto back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->maps.at("bog-cave").chests == g.maps.at("bog-cave").chests);
}

TEST_CASE("dungeon-chests: a save of a dungeon visited before there were chests loads with all of them shut") {
	std::string text, error;
	REQUIRE(readWholeFile("tests/saves/v1-dungeons.sav", text));
	std::vector<std::string> warnings;
	SaveHead head;
	const auto back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	for (const char* name : {"bog-cave", "fire-proving-grounds"}) {
		CAPTURE(name);
		REQUIRE(back->maps.contains(name));
		CHECK_FALSE(back->maps.at(name).kills.empty());
		std::vector<std::string> errors;
		const auto map = loadIndoor(Paths::findDir(CONTENT_DIR "maps", name), shipped().tables, errors);
		REQUIRE(map);
		ChestState chests;
		chests.enter(back->maps.at(name), map->chests, shipped().tables);
		CHECK(chests.left() == static_cast<int>(map->chests.size()));
		CHECK(chests.left() >= 2);
	}
}

TEST_CASE("dungeon-chests: the map checker names a chest nobody gets to; the shipped ones are in reach") {
	CheckedMap room;
	room.dir = "maps/room";
	room.tables = &shipped().tables;
	room.indoor.emplace();
	const std::string far = "sector far floor 0 ceil 3 poly 20,0 24,0 24,4 20,4\nchest b 22 0 2 level 1\n";
	REQUIRE(roomErrors("chest a 7 0 3 level 1\n" + far, &*room.indoor).empty());
	const MapReport report = checkMap(room, [](const std::string&) { return nullptr; });
	CHECK(has(report.errors, "chest b at 22,2 is out of reach"));
	CHECK_FALSE(has(report.errors, "chest a"));
	for (const char* name : {"bat-cave", "bog-cave", "fire-proving-grounds"}) {
		CAPTURE(name);
		CheckedMap map;
		map.dir = Paths::findDir(CONTENT_DIR "maps", name);
		map.tables = &shipped().tables;
		std::vector<std::string> errors;
		map.indoor = loadIndoor(map.dir, shipped().tables, errors);
		REQUIRE(errors.empty());
		CHECK_FALSE(map.indoor->chests.empty());
		CHECK_FALSE(has(checkMap(map, [](const std::string&) { return nullptr; }).errors, "chest"));
	}
}
