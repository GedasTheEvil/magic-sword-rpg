// An open chest's screen (plan chest-screen; src/rules/chest_screen.h): its layout, where the things lie, a click, a
// drag, Space, the pack full, the switch for a chest things are put into; every shipped chest's fullest roll fits.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/chest_screen.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/links.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/png_grid.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped SHIPPED = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return SHIPPED;
}

ItemCells cellsOf(const ItemRow& item) {
	static std::map<std::string, ItemCells> known;
	const auto it = known.find(item.id);
	return it != known.end() ? it->second : known[item.id] = itemCellsOf(item, MEDIA_DIR);
}

struct At {
	float x = 0.f, y = 0.f;
};

// The default party, its packs empty, before an open chest with these things.
struct Open {
	const ChestScreenLayout layout = chestScreen();
	Party party = defaultParty(shipped().party);
	ChestState chests;
	ChestInside inside;
	Rng rng{3};
	int selected = 0;

	Open(int gold, std::vector<ChestItem> items) {
		party.gold = 0;
		for (Character& c : party.members)
			c.inventory = {};
		MapState state;
		state.chests["a"] = {gold, std::move(items)};
		PlacedChest chest;
		chest.id = "a";
		chests.enter(state, {chest}, shipped().tables);
		inside.open(0, chests, by());
	}
	ChestOpener by() { return {shipped().tables, shipped().party, party, selected, rng, cellsOf}; }
	[[nodiscard]] At at(const std::string& id) const {
		for (const PlacedItem& p : inside.grid().items())
			if (p.item.id == id) {
				const ui::Rect r = gridRect(layout.grid, layout.cell, p.x, p.y, p.cells);
				return {r.x + layout.cell / 2, r.y + r.h - layout.cell / 2}; // its top left cell
			}
		FAIL("not in the grid: " << id);
		return {};
	}
	ChestAct release(At p, int portrait = -1) { return inside.release(layout, p.x, p.y, portrait, chests, by()); }
	ChestAct drag(At from, At to, int portrait = -1) {
		REQUIRE(inside.press(layout, from.x, from.y));
		return release(to, portrait);
	}
	ChestAct click(const std::string& id) { return drag(at(id), at(id)); }
	[[nodiscard]] size_t left() const { return chests.inside(0).items.size(); }
	[[nodiscard]] size_t pack(size_t member) const { return party.members[member].inventory.items().size(); }
	void fill(size_t member) {
		REQUIRE(party.members[member].inventory.place(Item{"sword"}, 0, 0, {GRID_WIDTH, GRID_HEIGHT}));
	}
};

using Sounds = ActionEvent::Kind;

} // namespace

TEST_CASE("chest-screen: the layout: a pack's cells on the chest's floor, over the message line") {
	const ChestScreenLayout l = chestScreen();
	CHECK(l.grid.w == doctest::Approx(l.cell * GRID_WIDTH));
	CHECK(l.grid.h == doctest::Approx(l.cell * GRID_HEIGHT));
	const ui::Rect canvas{0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM};
	for (const ui::Rect& r : {l.picture, l.exit, l.hint})
		CHECK(r.within(canvas));
	CHECK(l.grid.within(l.picture));
	CHECK(l.exit.x > l.picture.x + l.picture.w);
	CHECK(l.hint.y > l.exit.y + l.exit.h);
	for (const char* skin : {"birch", "wood-iron"}) {
		CAPTURE(skin);
		Paths::enterRootDir();
		int w = 0, h = 0;
		REQUIRE(readPngSize(std::string(MEDIA_DIR "textures/ui/") + skin + "/chest.png", w, h));
		CHECK(w == CHEST_PICTURE_W);
		CHECK(h == CHEST_PICTURE_H);
	}
}

TEST_CASE("chest-screen: the gold is a heap by its amount, each size with its picture") {
	CHECK(goldRow(1).picture == "gold_few");
	CHECK(goldRow(GOLD_HEAP_FROM).picture == "gold_heap");
	CHECK(goldRow(GOLD_HOARD_FROM).picture == "gold_hoard");
	shipped();
	int size = 0;
	for (const int amount : {1, GOLD_HEAP_FROM, GOLD_HOARD_FROM}) {
		const std::string file = itemPictureFile(goldRow(amount), MEDIA_DIR);
		CHECK_MESSAGE(std::filesystem::is_regular_file(file), file);
		const ItemCells cells = cellsOf(goldRow(amount));
		CHECK(cells.w * cells.h > size);
		size = cells.w * cells.h;
	}
	CHECK(shipped().tables.item(GOLD_ITEM) == nullptr); // no item of that id
	Party party = defaultParty(shipped().party);
	CHECK(goldInfo(shipped().party, party, 200).lines.empty());
	party.hirelings.push_back({.npc = "", .profession = shipped().party.hirelings.front().id});
	const ItemInfoBox box = goldInfo(shipped().party, party, 200);
	CHECK(box.name == "200 gold");
	REQUIRE(box.lines.size() == 1);
	CHECK(box.lines[0].starts_with("The hired help takes "));
}

TEST_CASE("chest-screen: a click takes an item into the selected one's pack, the gold into the purse") {
	Open o(40, {{"dagger"}, {"garnet"}});
	CHECK(o.inside.grid().items().size() == 3);
	CHECK(o.inside.waiting().empty());
	o.selected = 2;
	const ChestAct item = o.click("dagger");
	CHECK(item.text == o.party.members[2].name + " takes the Dagger");
	CHECK(item.event.kind == Sounds::PutDown);
	CHECK_FALSE(item.coins);
	CHECK(o.pack(2) == 1);
	CHECK(o.left() == 1);
	CHECK(o.inside.grid().items().size() == 2);
	const ChestAct gold = o.click(GOLD_ITEM);
	CHECK(gold.coins);
	CHECK(gold.text == "40 gold");
	CHECK(o.party.gold == 40);
	CHECK(o.pack(2) == 1);
	const ChestAct last = o.click("garnet");
	CHECK_FALSE(last.close); // Space alone closes it
	CHECK(o.chests.empty(0));
	CHECK(o.inside.chest() == 0);
}

TEST_CASE("chest-screen: dragged onto a portrait: that one's pack; the gold on any: the purse") {
	Open o(40, {{"dagger"}, {"garnet"}});
	const At bar{80.f, 5.f};
	CHECK(o.drag(o.at("dagger"), bar, 3).text == o.party.members[3].name + " takes the Dagger");
	CHECK(o.pack(3) == 1);
	CHECK(o.drag(o.at(GOLD_ITEM), bar, 1).coins);
	CHECK(o.party.gold == 40);
	// No room there: it stays where it was, though the next one has room.
	o.fill(1);
	const At was = o.at("garnet");
	const ChestAct refused = o.drag(was, bar, 1);
	CHECK(refused.text.starts_with("No room in " + o.party.members[1].name + "'s pack for the "));
	CHECK(refused.event.kind == Sounds::Refused);
	CHECK(o.left() == 1);
	CHECK(o.at("garnet").x == doctest::Approx(was.x));
	CHECK(o.at("garnet").y == doctest::Approx(was.y));
}

TEST_CASE("chest-screen: dragged within the chest: moved; onto another thing: back, and why; off it: back") {
	Open o(40, {{"dagger"}, {"garnet"}});
	const auto cell = [&](int x, int y) {
		return At{
			o.layout.grid.x + (static_cast<float>(x) + 0.5f) * o.layout.cell,
			o.layout.grid.y + o.layout.grid.h - (static_cast<float>(y) + 0.5f) * o.layout.cell
		};
	};
	CHECK(o.drag(o.at("dagger"), cell(9, 4)).text.empty());
	REQUIRE(o.inside.grid().at(9, 4) != nullptr);
	CHECK(o.inside.grid().at(9, 4)->item.id == "dagger");
	const ChestAct on = o.drag(o.at("garnet"), cell(9, 4));
	CHECK(on.text.starts_with("No room there for the "));
	CHECK(on.event.kind == Sounds::Refused);
	CHECK(o.drag(o.at(GOLD_ITEM), {5.f, 60.f}).text.empty());
	CHECK(o.inside.grid().items().size() == 3);
	CHECK(o.left() == 2);
	CHECK(o.chests.inside(0).gold == 40);
	CHECK(o.party.gold == 0);
	// What was moved stays there when another thing is taken.
	o.click("garnet");
	CHECK(o.inside.grid().at(9, 4)->item.id == "dagger");
	// Carried round and let go where it was: no click.
	const At at = o.at("dagger");
	REQUIRE(o.inside.press(o.layout, at.x, at.y));
	o.inside.move(at.x + 20.f, at.y);
	CHECK(o.release(at).event.kind == Sounds::PutDown);
	CHECK(o.left() == 1);
}

TEST_CASE("chest-screen: closed with an item on the pointer: it is still in the chest") {
	Open o(0, {{"wedding_brooch"}});
	const At at = o.at("wedding_brooch");
	REQUIRE(o.inside.press(o.layout, at.x, at.y));
	CHECK(o.inside.grid().items().empty());
	CHECK_FALSE(o.inside.press(o.layout, at.x, at.y)); // one at a time
	o.inside.close();
	CHECK(o.inside.chest() == -1);
	CHECK(o.left() == 1);
	o.inside.open(0, o.chests, o.by());
	CHECK(o.inside.grid().items().size() == 1);
}

TEST_CASE("chest-screen: Space takes all that finds room, one on the pointer too, and closes an emptied chest") {
	Open o(40, {{"dagger"}, {"garnet"}});
	const At at = o.at("dagger");
	REQUIRE(o.inside.press(o.layout, at.x, at.y));
	const ChestAct all = o.inside.takeAll(o.chests, o.by());
	CHECK(all.close);
	CHECK(all.coins);
	CHECK(all.event.kind == Sounds::PutDown);
	CHECK(o.party.gold == 40);
	CHECK(o.pack(0) == 2);
	CHECK(o.chests.empty(0));

	Open full(40, {{"dagger"}});
	for (size_t m = 0; m < PARTY_SIZE; m++)
		full.fill(m);
	const ChestAct some = full.inside.takeAll(full.chests, full.by());
	CHECK_FALSE(some.close);
	CHECK(some.coins);
	CHECK(some.text == "40 gold; no room for the Dagger");
	CHECK(full.inside.grid().items().size() == 1);
	const ChestAct none = full.inside.takeAll(full.chests, full.by());
	CHECK_FALSE(none.close);
	CHECK(none.event.kind == Sounds::Refused);
}

TEST_CASE("chest-screen: nobody selected (all just fell): the first one's pack") {
	Open o(0, {{"dagger"}});
	o.selected = -1;
	CHECK(o.click("dagger").text == o.party.members[0].name + " takes the Dagger");
}

TEST_CASE("chest-screen: an item identified in the chest stays so, left in it or taken") {
	Open o(0, {{"ring_gem+of_might=3"}, {"dagger"}});
	const At ring = o.at("ring_gem");
	o.party.members[0].skills = {};
	CHECK_FALSE(o.inside.identify(o.layout, ring.x, ring.y, o.chests, o.by()).empty()); // no skill
	CHECK_FALSE(o.chests.inside(0).items[0].known);
	o.party.members[0].skills[static_cast<size_t>(Skill::IdentifyItem)] = {60, Rank::Grandmaster};
	CHECK(o.inside.identify(o.layout, ring.x, ring.y, o.chests, o.by()).contains("identifies the "));
	CHECK(o.chests.inside(0).items[0].known);
	CHECK(o.inside.identify(o.layout, ring.x, ring.y, o.chests, o.by()).empty()); // known by now
	o.inside.open(0, o.chests, o.by());
	o.click("ring_gem");
	REQUIRE(o.pack(0) == 1);
	CHECK(o.party.members[0].inventory.items().front().item.identified);
}

TEST_CASE("chest-screen: what does not fit waits, and shows once there is room") {
	Open o(0, {{"dagger"}, {"garnet"}});
	const auto huge = [&] {
		return ChestOpener{shipped().tables, shipped().party, o.party, 0, o.rng, [](const ItemRow&) {
							   return ItemCells{GRID_WIDTH, GRID_HEIGHT};
						   }};
	};
	o.inside.open(0, o.chests, huge());
	CHECK(o.inside.grid().items().size() == 1);
	CHECK(o.inside.waiting().size() == 1);
	const At at = o.at("dagger");
	REQUIRE(o.inside.press(o.layout, at.x, at.y));
	CHECK(o.inside.release(o.layout, at.x, at.y, -1, o.chests, huge()).text.ends_with("takes the Dagger"));
	CHECK(o.inside.waiting().empty());
	REQUIRE(o.inside.grid().items().size() == 1);
	CHECK(o.inside.grid().items()[0].item.id == "garnet");
}

TEST_CASE("chest-screen: a find's chest takes nothing out of a pack; the switch for a storage chest does") {
	const ChestScreenLayout l = chestScreen();
	HeldItem held{.item = Item{"dagger"}, .cells = {1, 2}, .member = 1};
	const float x = l.grid.x + 4.5f * l.cell, y = l.grid.y + l.grid.h - 3.5f * l.cell;
	CHECK(chestDrop(l, held, x, y, -1, 0.f).on == ChestDropOn::Nowhere);
	const ChestDrop put = chestDrop(l, held, x, y, -1, 0.f, true);
	CHECK(put.on == ChestDropOn::Grid);
	CHECK(put.x == 4);
	CHECK(put.y == 3);
	held.member = FROM_CHEST;
	CHECK(chestDrop(l, held, x, y, -1, 0.f).on == ChestDropOn::Take);
	CHECK(chestDrop(l, held, x, y, -1, 20.f).on == ChestDropOn::Grid);
	CHECK(chestDrop(l, held, x, y, 2, 0.f).member == 2);
	CHECK(chestDrop(l, held, 5.f, 60.f, -1, 20.f).on == ChestDropOn::Nowhere);
}

TEST_CASE("chest-screen: every shipped chest's fullest roll fits its grid") {
	const Tables& tables = shipped().tables;
	int chests = 0;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(CONTENT_DIR "maps")) {
		const std::string file = entry.path().filename().string();
		std::vector<std::string> errors;
		std::vector<PlacedChest> placed;
		if (file == "indoor.map") {
			if (const auto map = loadIndoor(entry.path().parent_path().string(), tables, errors))
				placed = map->chests;
		} else if (file == "region.map") {
			if (const auto region = loadRegion(entry.path().parent_path().string(), tables, errors))
				placed = region->text.chests;
		}
		for (const PlacedChest& chest : placed) {
			CAPTURE(entry.path().string());
			CAPTURE(chest.id);
			chests++;
			// The largest thing its level can roll, `items` times, the largest heap, what it holds.
			const ItemRow* largest = nullptr;
			for (const ItemRow& row : tables.items) {
				const int level = treasureLevel(row);
				const auto area = [](const ItemRow& r) { return cellsOf(r).w * cellsOf(r).h; };
				if ((level == chest.level || level == chest.level - 1) && level > 0 &&
					(largest == nullptr || area(row) > area(*largest)))
					largest = &row;
			}
			REQUIRE(largest != nullptr);
			std::vector<ChestItem> items(static_cast<size_t>(chest.items), ChestItem{largest->id});
			for (const std::string& id : chest.holds)
				items.push_back({id});
			const size_t things = items.size() + 1;
			const Open open(GOLD_HOARD_FROM, std::move(items));
			CHECK(open.inside.waiting().empty());
			CHECK(open.inside.grid().items().size() == things);
		}
	}
	CHECK(chests >= 15);
}
