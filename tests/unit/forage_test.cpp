// Foraging (plan foraging): the `forage` line's parse and errors, the plant column's check, the spots' spread, the
// reach, picking (to whom, the next one with room, a full party) and the picked spots remembered per map.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/forage.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_state.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/item_row.h"
#include "../../src/world/decor_row.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

const PartyTables& partyTables() {
	static const PartyTables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> loaded = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

const std::string HEAD = "region r\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\n";

RegionText parsed(const std::string& lines, std::vector<std::string>& errors) {
	MapErrors e("r");
	RegionText text = parseRegionText(HEAD + lines, e);
	checkRegionIds(text, tables(), e);
	errors = e.all();
	return text;
}

// A party with empty grids.
Party emptyParty() {
	Party party = defaultParty(partyTables());
	for (Character& c : party.members)
		c.inventory = {};
	return party;
}

// Fills member m's grid with 1 x 1 whetstones.
void fill(Party& party, int m) {
	InventoryGrid& grid = party.members[static_cast<size_t>(m)].inventory;
	for (int y = 0; y < GRID_HEIGHT; y++)
		for (int x = 0; x < GRID_WIDTH; x++)
			grid.place(Item{.id = "whetstone"}, x, y, {});
}

// Spots made by hand, each its own key (forageSpots gives them their lines' keys).
std::vector<ForageSpot> keyed(std::vector<ForageSpot> spots) {
	for (size_t i = 0; i < spots.size(); i++)
		spots[i].key = "spot" + std::to_string(i);
	return spots;
}

} // namespace

TEST_CASE("forage line: an item, a place, a count and a radius; its errors") {
	std::vector<std::string> errors;
	const RegionText text = parsed("forage chanterelle 10 20 count 5 radius 3\nforage bilberry 30 40\n", errors);
	CHECK(errors.empty());
	REQUIRE(text.forage.size() == 2);
	CHECK(text.forage[0].item == "chanterelle");
	CHECK(text.forage[0].x == 10.f);
	CHECK(text.forage[0].z == 20.f);
	CHECK(text.forage[0].count == 5);
	CHECK(text.forage[0].radius == 3.f);
	CHECK(text.forage[1].count == 1);

	parsed("forage chanterelle 10 20 count 0\n", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("count must be 1 or more") != std::string::npos);
	parsed("forage chanterelle 10\n", errors);
	CHECK(errors.size() == 1);
	parsed("forage nothing 10 20\n", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("unknown item 'nothing'") != std::string::npos);
	parsed("forage sword 10 20\n", errors); // a real item, but nothing grows it
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("no plant") != std::string::npos);
}

TEST_CASE("forage plant column: a reagent's plant is a decor row") {
	Tables t;
	MapErrors errors("decor.tsv");
	t.decor = parseDecor("id\tname\tmodel\nbush\tBush\tbush\n", errors);
	const std::string head = "id\tname\tpicture\tmodel\ttexture\tvalue\tplant\n";
	addItems(t, parseItems(head + "berry\tBerry\t\t\t\t2\tbush\n", ItemKind::Reagent, errors), errors);
	CHECK(errors.empty());
	CHECK(t.item("berry")->plant == "bush");
	addItems(t, parseItems(head + "nut\tNut\t\t\t\t2\ttree\n", ItemKind::Reagent, errors), errors);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("plant: 'tree' is not in decor.tsv") != std::string::npos);
	CHECK(t.item("nut") == nullptr);
}

TEST_CASE("forage spots: a line's count spread within its radius, the same every time, each with its plant") {
	std::vector<std::string> errors;
	const RegionText text = parsed("forage chanterelle 50 60 count 6 radius 4\nforage bilberry 10 10\n", errors);
	const std::vector<ForageSpot> spots = forageSpots(text, tables());
	REQUIRE(spots.size() == 7);
	for (size_t i = 0; i < 6; i++) {
		CHECK(spots[i].item->id == "chanterelle");
		CHECK(spots[i].plant->id == "plant_chanterelle");
		CHECK(std::hypot(spots[i].x - 50.f, spots[i].z - 60.f) <= 4.f + 1e-4f);
	}
	CHECK(spots[0].x != spots[1].x);
	CHECK(spots[6].x == 10.f);
	CHECK(spots[6].z == 10.f);
	const std::vector<ForageSpot> again = forageSpots(text, tables());
	CHECK(again[3].x == spots[3].x);
	CHECK(again[3].yawDeg == spots[3].yawDeg);
}

TEST_CASE("forage reach: the nearest unpicked spot in front within reach, or underfoot") {
	ForageState f;
	const ItemRow* item = tables().item("bilberry");
	const DecorRow* plant = tables().decorRow("plant_bilberry");
	// The party at (10, 10) looking north (-z): one spot 2 m ahead, one 1.5 m behind, one 0.5 m to the side.
	f.enter(MapState{}, keyed({{item, plant, 10.f, 8.f}, {item, plant, 10.f, 11.5f}, {item, plant, 10.5f, 10.f}}));
	CHECK(f.inReach(10.f, 10.f, 0.f) == 2); // underfoot: any way
	CHECK(f.inReach(10.f, 12.f, 0.f) == 1); // now 0.5 m ahead
	CHECK(f.inReach(10.f, 15.f, 0.f) == -1); // all too far
	CHECK(f.inReach(10.f, 12.6f, 0.f) == 1); // 1.1 m ahead...
	CHECK(f.inReach(10.f, 12.6f, 180.f) == -1); // ...behind once it turns
	CHECK(f.reaches(0, 10.f, 10.f));
	CHECK_FALSE(f.reaches(0, 10.f, 13.f));
}

TEST_CASE("forage pick: into the selected one's grid, else the next one's; a full party picks nothing") {
	ForageState f;
	const ItemRow* item = tables().item("chanterelle");
	const DecorRow* plant = tables().decorRow("plant_chanterelle");
	const ForageSpot spot{item, plant};
	f.enter(MapState{}, keyed({{item, plant, 0.f, 0.f}, {item, plant, 1.f, 0.f}, {item, plant, 2.f, 0.f}}));
	Party party = emptyParty();
	CHECK(f.left() == 3);
	CHECK(f.pick(0, tables(), party, 2, {}) == 2);
	CHECK(party.members[2].inventory.items().size() == 1);
	CHECK(party.members[2].inventory.items()[0].item.id == "chanterelle");
	CHECK(f.picked(0));
	CHECK(f.left() == 2);
	CHECK(f.pick(0, tables(), party, 2, {}) == -1); // once
	CHECK(pickText(party, spot, 2) == party.members[2].name + " picks Chanterelle");

	fill(party, 3); // the selected one full: the next, round to the first
	CHECK(f.pick(1, tables(), party, 3, {}) == 0);
	for (int m = 0; m < PARTY_SIZE; m++)
		fill(party, m);
	CHECK(f.pick(2, tables(), party, 0, {}) == -1);
	CHECK_FALSE(f.picked(2));
	CHECK(pickText(party, spot, -1) == "No room for the Chanterelle");
}

TEST_CASE("forage knowledge (plan foraging-knowledge): no conscious member knows foraging, nothing is picked") {
	ForageState f;
	const ItemRow* item = tables().item("chanterelle");
	const DecorRow* plant = tables().decorRow("plant_chanterelle");
	const ForageSpot spot{item, plant};
	f.enter(MapState{}, keyed({{item, plant, 0.f, 0.f}}));
	Party party = emptyParty();
	REQUIRE(canForage(party)); // Rūta, the herbalist
	CHECK(plantHint(party, spot) == plant->name + ": Space to pick");
	std::erase(party.members[1].awards, std::string(FORAGING));
	CHECK_FALSE(canForage(party));
	CHECK(plantHint(party, spot) == plant->name + ": nobody in the party knows how to pick it");
	CHECK(f.pick(0, tables(), party, 0, {}) == -1);
	CHECK_FALSE(f.picked(0));
	CHECK(party.members[0].inventory.items().empty());
	CHECK(pickText(party, spot, -1) == "Nobody in the party knows how to forage the Chanterelle");
	party.members[3].awards.emplace_back(FORAGING); // learned from Žieda
	CHECK(f.pick(0, tables(), party, 0, {}) == 0);
	party.members[3].health = 0; // unconscious: the party no longer knows it
	updateHealthConditions(party.members[3]);
	CHECK_FALSE(canForage(party));
}

TEST_CASE("forage memory: the spots picked on a map stay picked when the party comes back; other maps are their own") {
	ForageState f;
	const ItemRow* item = tables().item("chanterelle");
	const DecorRow* plant = tables().decorRow("plant_chanterelle");
	const std::vector<ForageSpot> spots = keyed({{item, plant, 0.f, 0.f}, {item, plant, 1.f, 0.f}});
	Party party = emptyParty();
	MapStates maps; // as GameState::maps: stored on leaving (plan game-state-complete)
	f.enter(maps["pagirys"], spots);
	f.pick(1, tables(), party, 0, {});
	f.store(maps["pagirys"]);
	f.enter(maps["other"], spots);
	CHECK(f.left() == 2);
	f.store(maps["other"]);
	f.enter(maps["pagirys"], spots);
	CHECK(f.left() == 1);
	CHECK(f.picked(1));
	CHECK(f.inReach(1.f, 0.f, 0.f) == 0);
}

TEST_CASE("forage: the shipped Pagirys grows every reagent, enough for the herb woman's quest") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), tables(), errors);
	REQUIRE(region.has_value());
	const std::vector<ForageSpot> spots = forageSpots(region->text, tables());
	for (const char* id :
		 {"chanterelle", "bilberry", "lingonberry", "st_johns_wort", "wormwood", "linden_blossom", "fly_agaric"})
		CHECK_MESSAGE(std::ranges::any_of(spots, [&](const ForageSpot& s) { return s.item->id == id; }), id);
	CHECK(std::ranges::count_if(spots, [](const ForageSpot& s) { return s.item->id == "chanterelle"; }) >= 5);
	CHECK(std::ranges::count_if(spots, [](const ForageSpot& s) { return s.item->id == "bilberry"; }) >= 5);
}

// plan promotion-quests: `item` lines, an item lying on a map (a quest's bell by the road).
TEST_CASE("lying items: read outdoors and indoors, taken once by anyone, saved by their key") {
	MapErrors errors("m");
	const std::vector<MapLine> lines = splitMapLines("item bell 3 4 yaw 90 id bell_road\nitem bell 1 0.5 2");
	REQUIRE(lines.size() == 2);
	const std::optional<LyingItem> out = readLyingItem(lines[0], false, errors);
	const std::optional<LyingItem> in = readLyingItem(lines[1], true, errors);
	REQUIRE(out);
	REQUIRE(in);
	CHECK(out->yawDeg == 90.f);
	CHECK(out->key == "bell_road");
	CHECK(in->y == 0.5f);
	CHECK(in->z == 2.f);

	ItemRow row;
	row.id = "bell";
	row.name = "Bell";
	row.kind = ItemKind::Quest;
	Tables t = tables();
	t.items.push_back(row);
	checkLyingItems({*out}, t, errors); // nothing to draw
	CHECK(errors.all().size() == 1);
	t.items.back().lies = "plant_chanterelle";
	checkLyingItems({*out, *in}, t, errors);
	CHECK(errors.all().size() == 1);

	const std::vector<ForageSpot> spots = lyingSpots({*out, *in}, t);
	REQUIRE(spots.size() == 2);
	CHECK(spots[0].key != spots[1].key);
	Party party = emptyParty();
	for (Character& c : party.members)
		std::erase(c.awards, std::string(FORAGING));
	ForageState f;
	f.enter(MapState{}, spots);
	CHECK(f.left() == 0); // no plants
	CHECK(plantHint(party, spots[0]) == "Bell: Space to pick up");
	CHECK(f.inReach(3.f, 5.f, 0.f) == 0);
	CHECK(f.pick(0, t, party, 1, {}) == 1);
	CHECK(pickText(party, spots[0], 1) == party.members[1].name + " picks up the Bell");
	CHECK(f.pick(0, t, party, 1, {}) == -1);
	MapState state;
	f.store(state);
	ForageState again; // back on the map
	again.enter(state, spots);
	CHECK(again.picked(0));
	CHECK_FALSE(again.picked(1));
	for (int m = 0; m < PARTY_SIZE; m++)
		fill(party, m);
	CHECK(again.pick(1, t, party, 0, {}) == -1);
	CHECK(pickText(party, spots[1], -1) == "No room for the Bell");
}
