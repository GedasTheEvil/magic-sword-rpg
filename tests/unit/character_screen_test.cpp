// The character's screen (plan inventory-screen): its layout on the canvas, where the pointer is on it, the drag and
// drop of items (within the grid, onto the doll, onto a portrait), the refusal messages and the item info box (plan
// item-skill-ranks), the starting items. On the shipped tables and pictures.
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/core/ui_layout.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/inventory.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <array>

using ui::Rect;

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

// The default party with empty grids.
Party emptyParty() { return defaultParty(shipped().party); }

Rng testRng; // an explosion's roll (plan alchemy-base)

ItemCells cellsOf(const char* id) { return itemCellsOf(*shipped().tables.item(id), MEDIA_DIR); }

constexpr int MAIN_HAND = static_cast<int>(Slot::MainHand);
constexpr int OFF_HAND = static_cast<int>(Slot::OffHand);
constexpr int BODY = static_cast<int>(Slot::Body);
constexpr int FIRST_RING = static_cast<int>(Slot::Ring);

// A point inside a grid cell (x from the left, y from the top).
std::pair<float, float> cellPoint(const CharacterScreenLayout& l, int x, int y) {
	const Rect r = gridRect(l, x, y, {});
	return {r.cx(), r.cy()};
}

} // namespace

TEST_CASE("the character's screen: MM7's layout, the grid 14 x 9 left, the buttons under it, the doll's panel right") {
	const CharacterScreenLayout l = characterScreen();
	const Rect canvas = {0, 0, ui::CANVAS_W, ui::CANVAS_H};
	CHECK(l.page.within(canvas));
	CHECK(l.doll.within(l.page));
	CHECK(l.grid.within(l.page));
	CHECK(l.title.within(l.doll));
	CHECK_FALSE(l.doll.overlaps(l.grid));
	CHECK(l.grid.x + l.grid.w < l.doll.x); // the grid left
	CHECK(l.grid.w == doctest::Approx(l.cell * GRID_WIDTH));
	CHECK(l.grid.h == doctest::Approx(l.cell * GRID_HEIGHT));
	// The doll's picture at the grid's scale: an item is as large on the doll as in the grid.
	CHECK(l.doll.w == doctest::Approx(DOLL_PICTURE_W * l.cell / ITEM_CELL_PIXELS));
	CHECK(l.doll.h == doctest::Approx(DOLL_PICTURE_H * l.cell / ITEM_CELL_PIXELS));
	CHECK(l.doll.h > l.grid.h); // the tall panel
	for (size_t b = 0; b < l.buttons.size(); b++) {
		CAPTURE(b);
		const Rect& r = l.buttons[b];
		CHECK(r.within(l.page));
		CHECK(r.y + r.h < l.grid.y); // under the grid
		CHECK(buttonAt(l, r.cx(), r.cy()) == static_cast<ScreenButton>(b));
		if (b > 0)
			CHECK_FALSE(r.overlaps(l.buttons[b - 1]));
	}
	CHECK(buttonAt(l, l.grid.cx(), l.grid.cy()) == std::nullopt);
	// The party bar and its message line stay clear of the page in any window: 4:3, 16:9, 21:9, taller.
	for (const auto& [w, h] : {std::pair{1024, 768}, {1280, 720}, {2560, 1080}, {800, 1000}}) {
		CAPTURE(w);
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, w, h);
		const ui::PartyBarLayout bar = ui::partyBar(100.f * static_cast<float>(w) / static_cast<float>(h));
		const float messageTop = (bar.message.y + bar.message.h) / 100.f; // of the window's height
		const float pageBottom = (l.page.y - area.y) / area.h;
		CHECK(pageBottom > messageTop);
		CHECK(l.page.within(ui::screenArea(w, h))); // on the full screen's ground (plan full-screen-screens)
	}
}

// The user (2026-12-19): a spell book or rune stone takes 2 x 2 cells of the grid, its picture 128 x 128.
TEST_CASE("the grid: a spell book and a rune stone take 2 x 2 cells") {
	for (const char* id : {"book_torchlight", "book_heal", "rune_fire_bolt", "rune_far_sight"}) {
		CAPTURE(id);
		const ItemCells c = cellsOf(id);
		CHECK(c.w == 2);
		CHECK(c.h == 2);
	}
}

TEST_CASE("the character's screen: grid cells under the pointer, the items' rects") {
	const CharacterScreenLayout l = characterScreen();
	const Rect& g = l.grid;
	CHECK(gridCellAt(l, g.x + 0.1f, g.y + g.h - 0.1f) == std::pair{0, 0}); // the top left
	CHECK(gridCellAt(l, g.x + g.w - 0.1f, g.y + 0.1f) == std::pair{GRID_WIDTH - 1, GRID_HEIGHT - 1});
	CHECK(gridCellAt(l, g.x - 0.5f, g.cy()) == std::nullopt);
	CHECK(gridCellAt(l, l.doll.cx(), l.doll.cy()) == std::nullopt);
	const Rect sword = gridRect(l, 2, 1, {1, 4});
	CHECK(sword.w == doctest::Approx(l.cell));
	CHECK(sword.h == doctest::Approx(4 * l.cell));
	CHECK(gridCellAt(l, sword.cx(), sword.y + sword.h - 0.1f) == std::pair{2, 1}); // its top cell
	CHECK(gridCellAt(l, sword.cx(), sword.y + 0.1f) == std::pair{2, 4}); // its bottom cell
}

namespace {

// A picture of w x h cells, opaque where `opaque` says (pixel x, y from its top left).
template <typename F> AlphaMask maskOf(int w, int h, F opaque) {
	AlphaMask m{w * ITEM_CELL_PIXELS, h * ITEM_CELL_PIXELS, {}};
	m.alpha.resize(static_cast<size_t>(m.width) * static_cast<size_t>(m.height));
	for (int y = 0; y < m.height; y++)
		for (int x = 0; x < m.width; x++)
			m.alpha[static_cast<size_t>(y) * static_cast<size_t>(m.width) + static_cast<size_t>(x)] = opaque(x, y) ? 255
																												   : 0;
	return m;
}

// The canvas point of a doll picture's pixel (x, y from its top left).
std::pair<float, float> pixelPoint(const CharacterScreenLayout& l, const DollLayer& layer, int x, int y) {
	const float px = l.pixel();
	return {
		layer.rect.x + (static_cast<float>(x) + 0.5f) * px,
		layer.rect.y + layer.rect.h - (static_cast<float>(y) + 0.5f) * px
	};
}

const DollLayer& layerOf(const std::vector<DollLayer>& layers, int position) {
	const auto it = std::ranges::find_if(layers, [&](const DollLayer& d) {
		return d.part == DollPart::Item && d.position == position;
	});
	REQUIRE(it != layers.end());
	return *it;
}

// A point on the doll where the item at `position` is drawn and on top (its shipped picture).
std::pair<float, float>
onItem(const CharacterScreenLayout& l, const Tables& tables, const Character& c, ItemPictures& pictures, int position) {
	const std::vector<DollLayer> layers = dollLayers(l, tables, c, pictures);
	const DollLayer& layer = layerOf(layers, position);
	for (int y = layer.h / 2; y < layer.h; y++)
		for (int x = 0; x < layer.w; x++) {
			const auto [px, py] = pixelPoint(l, layer, x, y);
			if (dollItemAt(l, tables, c, pictures, px, py) == position)
				return {px, py};
		}
	FAIL("no pixel of it on top");
	return {};
}

} // namespace

TEST_CASE("the paper doll: its layers back to front, placed by doll_offset, else on the slot's place") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Party party = emptyParty();
	Character& c = party.members[0];
	// Bare: the figure alone, the whole frame.
	std::vector<DollLayer> layers = dollLayers(l, tables, c, pictures);
	REQUIRE(layers.size() == 1);
	CHECK(layers[0].part == DollPart::Figure);
	CHECK(layers[0].rect.x == doctest::Approx(l.doll.x));
	CHECK(layers[0].rect.y == doctest::Approx(l.doll.y));
	CHECK(layers[0].rect.w == doctest::Approx(l.doll.w));
	CHECK(layers[0].rect.h == doctest::Approx(l.doll.h));
	c.doll[static_cast<size_t>(Slot::Cloak)] = Item{"wool_cloak"};
	c.doll[BODY] = Item{"plate_armour"};
	c.doll[MAIN_HAND] = Item{"sword"};
	c.doll[OFF_HAND] = Item{"round_shield"};
	c.doll[FIRST_RING + 2] = Item{"ring_band"};
	layers = dollLayers(l, tables, c, pictures);
	std::vector<std::pair<DollPart, int>> order;
	for (const DollLayer& d : layers)
		order.emplace_back(d.part, d.position);
	CHECK(
		order == std::vector<std::pair<DollPart, int>>{
					 {DollPart::Item, static_cast<int>(Slot::Cloak)},
					 {DollPart::Figure, -1},
					 {DollPart::Item, BODY},
					 {DollPart::Item, OFF_HAND},
					 {DollPart::Item, MAIN_HAND},
					 {DollPart::Fist, -1},
					 {DollPart::Item, FIRST_RING + 2},
				 }
	);
	// A rendered item at its row's doll_offset, its picture's size; a ring (none) centred on its place.
	const ItemRow& plate = *tables.item("plate_armour");
	REQUIRE(plate.dollPlaced);
	const DollLayer& body = layerOf(layers, BODY);
	CHECK(std::pair{body.x, body.y} == std::pair{plate.dollX, plate.dollY});
	CHECK(body.w == pictures.cells(plate).w * ITEM_CELL_PIXELS);
	CHECK(body.rect.w == doctest::Approx(static_cast<float>(pictures.cells(plate).w) * l.cell));
	REQUIRE_FALSE(tables.item("ring_band")->dollPlaced);
	const DollLayer& ring = layerOf(layers, FIRST_RING + 2);
	const auto [ax, ay] = dollAnchor(FIRST_RING + 2);
	CHECK(std::pair{ring.x + ring.w / 2, ring.y + ring.h / 2} == std::pair{ax, ay});
	CHECK(ring.rect.within(l.doll));
	for (int p = 0; p < DOLL_POSITIONS; p++) {
		const auto [x, y] = dollAnchor(p);
		CHECK((x > 0 && x < DOLL_PICTURE_W && y > 0 && y < DOLL_PICTURE_H));
	}
}

TEST_CASE("the paper doll: the pointer takes the topmost item whose picture covers the pixel under it") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	// The plate's picture opaque in its left half only; the sword's in its top row of cells only.
	pictures.set("plate_armour", maskOf(4, 4, [](int x, int) { return x < 2 * ITEM_CELL_PIXELS; }));
	pictures.set("sword", maskOf(2, 5, [](int, int y) { return y < ITEM_CELL_PIXELS; }));
	Party party = emptyParty();
	Character& c = party.members[0];
	c.doll[BODY] = Item{"plate_armour"};
	c.doll[MAIN_HAND] = Item{"sword"};
	const std::vector<DollLayer> layers = dollLayers(l, tables, c, pictures);
	const DollLayer& plate = layerOf(layers, BODY);
	const DollLayer& sword = layerOf(layers, MAIN_HAND);
	const auto [lx, ly] = pixelPoint(l, plate, 10, 200);
	CHECK(dollItemAt(l, tables, c, pictures, lx, ly) == BODY); // its opaque half
	const auto [rx, ry] = pixelPoint(l, plate, 3 * ITEM_CELL_PIXELS, 200);
	CHECK(dollItemAt(l, tables, c, pictures, rx, ry) == -1); // see-through, nothing under it
	// Where both pictures cover a pixel, the sword's (drawn later) wins; under its see-through part, the plate.
	// A column of the sword's picture over the plate's opaque half, and every row of it over the plate.
	int column = -1;
	for (int x = 0; x < sword.w && column < 0; x++)
		if (const int px = sword.x + x - plate.x; px >= 0 && px < 2 * ITEM_CELL_PIXELS)
			column = x;
	REQUIRE(column >= 0);
	int checked = 0;
	for (int y = 0; y < sword.h; y++) {
		const int py = sword.y + y - plate.y; // that row in the plate's picture
		if (py < 0 || py >= plate.h)
			continue;
		const auto [bx, by] = pixelPoint(l, sword, column, y);
		CHECK(dollItemAt(l, tables, c, pictures, bx, by) == (y < ITEM_CELL_PIXELS ? MAIN_HAND : BODY));
		checked++;
	}
	CHECK(checked > ITEM_CELL_PIXELS); // both cases met
	// Off the doll's panel: nothing.
	CHECK(dollItemAt(l, tables, c, pictures, l.grid.cx(), l.grid.cy()) == -1);
	// The pointer keeps the cell of the picture it took the item by.
	const auto [sx, sy] = pixelPoint(l, sword, ITEM_CELL_PIXELS + 3, 3);
	REQUIRE(dollItemAt(l, tables, c, pictures, sx, sy) == MAIN_HAND);
	const std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, sx, sy);
	REQUIRE(held);
	CHECK(held->item.id == "sword");
	CHECK(std::pair{held->grabX, held->grabY} == std::pair{1, 0});
	CHECK(c.doll[MAIN_HAND].empty());
}

TEST_CASE("drag and drop: within the grid, by the cell it was taken by; refused, it goes back") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Party party = emptyParty();
	Character& darius = party.members[0];
	const ItemCells swordCells = cellsOf("sword");
	REQUIRE(darius.inventory.place(Item{"sword"}, 0, 0, swordCells));
	REQUIRE(darius.inventory.place(Item{"plate_armour"}, 9, 0, cellsOf("plate_armour")));
	const auto [px, py] = cellPoint(l, 0, 2); // the sword's third row
	CHECK_FALSE(pickUp(tables, party, 0, l, pictures, l.grid.x + 4.5f * l.cell, l.grid.y + 0.1f)); // no item
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, px, py);
	REQUIRE(held);
	CHECK(held->item.id == "sword");
	CHECK(held->grabY == 2);
	CHECK(darius.inventory.items().size() == 1); // out of the grid while held
	// Dropped with the pointer on cell (5, 3): its top left at (5, 1).
	const auto [dx, dy] = cellPoint(l, 5, 3);
	DropTarget t = dropTarget(l, tables, darius, *held, dx, dy, -1);
	CHECK(t.on == DropOn::Grid);
	CHECK(std::pair{t.x, t.y} == std::pair{5, 1});
	CHECK(drop(tables, shipped().party, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	REQUIRE(darius.inventory.at(5, 1 + swordCells.h - 1) != nullptr);
	CHECK(darius.inventory.at(5, 1)->item.id == "sword");
	// Over the armour: refused, back at (5, 1).
	held = pickUp(tables, party, 0, l, pictures, dx, dy);
	REQUIRE(held);
	const auto [ax, ay] = cellPoint(l, 9, 2);
	t = dropTarget(l, tables, darius, *held, ax, ay, -1);
	CHECK(
		drop(tables, shipped().party, party, 0, *held, t, pictures, testRng, 0.0).text ==
		"No room there for the Bronze sword"
	);
	CHECK(darius.inventory.at(5, 1)->item.id == "sword");
	// Nowhere (off the page): back without a word.
	held = pickUp(tables, party, 0, l, pictures, dx, dy);
	t = dropTarget(l, tables, darius, *held, 1.f, 99.f, -1);
	CHECK(t.on == DropOn::Nowhere);
	CHECK(drop(tables, shipped().party, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	CHECK(darius.inventory.at(5, 1)->item.id == "sword");
}

TEST_CASE("drag and drop: onto the doll anywhere by the equip rule, off it again; the refusals say why") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Party party = emptyParty();
	Character& darius = party.members[0]; // a fighter: sword, light armour, shield; no heavy armour
	REQUIRE(darius.inventory.place(Item{"sword"}, 0, 0, cellsOf("sword")));
	REQUIRE(darius.inventory.place(Item{"plate_armour"}, 2, 0, cellsOf("plate_armour")));
	REQUIRE(darius.inventory.place(Item{"spear"}, 6, 0, cellsOf("spear")));
	// Anywhere on the doll's panel (a corner of the room): the item's own slot.
	const float cx = l.doll.x + 1.f, cy = l.doll.y + 1.f;
	const auto [sx, sy] = cellPoint(l, 0, 0);
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, sx, sy);
	REQUIRE(held);
	DropTarget t = dropTarget(l, tables, darius, *held, cx, cy, -1);
	CHECK(t.on == DropOn::Doll);
	CHECK(t.position == MAIN_HAND);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	CHECK(darius.doll[MAIN_HAND].id == "sword");
	// No heavy armour skill: refused, back in the grid.
	const auto [ax, ay] = cellPoint(l, 2, 0);
	held = pickUp(tables, party, 0, l, pictures, ax, ay);
	t = dropTarget(l, tables, darius, *held, l.doll.cx(), l.doll.cy(), -1);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text == "Darius has no Heavy armour skill");
	CHECK(darius.doll[BODY].empty());
	CHECK(darius.inventory.at(2, 0)->item.id == "plate_armour");
	// Off the doll: the sword, where it is drawn; then the spear (both hands) goes on.
	giveSkill(pt, darius, Skill::Spear, Rank::Normal);
	const auto [qx, qy] = cellPoint(l, 6, 0);
	const auto [mx, my] = onItem(l, tables, darius, pictures, MAIN_HAND);
	held = pickUp(tables, party, 0, l, pictures, mx, my);
	REQUIRE(held);
	CHECK(held->item.id == "sword");
	CHECK(held->position == MAIN_HAND);
	CHECK(darius.doll[MAIN_HAND].empty());
	const auto [ex, ey] = cellPoint(l, 11, 4); // its top left within the grid, whichever cell it was taken by
	t = dropTarget(l, tables, darius, *held, ex, ey, -1);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	held = pickUp(tables, party, 0, l, pictures, qx, qy);
	t = dropTarget(l, tables, darius, *held, cx, cy, -1);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	CHECK(darius.doll[MAIN_HAND].id == "spear");
	// Over the room where no item is drawn: nothing to take.
	CHECK_FALSE(pickUp(tables, party, 0, l, pictures, cx, cy));
}

// Plan inventory-ux: a worn item dropped on a taken slot swaps in, the old one into the grid; the real rules refuse.
TEST_CASE("drag and drop: onto a taken slot, the worn item swaps out into the grid") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	// Pick the item at grid cell (x, y) and drop it on the doll.
	const auto onDoll = [&](Party& party, int x, int y) {
		const auto [px, py] = cellPoint(l, x, y);
		const std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, px, py);
		REQUIRE(held);
		const DropTarget t = dropTarget(l, tables, party.members[0], *held, l.doll.cx(), l.doll.cy(), -1);
		CHECK(t.on == DropOn::Doll);
		return drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text;
	};
	const auto inGrid = [](const Character& c, const char* id) {
		return std::ranges::any_of(c.inventory.items(), [&](const PlacedItem& p) { return p.item.id == id; });
	};

	SUBCASE("body armour") {
		Party party = emptyParty();
		Character& darius = party.members[0];
		darius.doll[BODY] = Item{"leather_armour"};
		REQUIRE(darius.inventory.place(Item{"plate_armour"}, 0, 0, cellsOf("plate_armour")));
		giveSkill(pt, darius, Skill::HeavyArmour, Rank::Normal);
		CHECK(onDoll(party, 0, 0).empty());
		CHECK(darius.doll[BODY].id == "plate_armour");
		CHECK(inGrid(darius, "leather_armour"));
		CHECK_FALSE(inGrid(darius, "plate_armour"));
	}
	SUBCASE("a ring with every ring taken: the first one swaps out") {
		Party party = emptyParty();
		Character& c = party.members[0];
		for (int r = 0; r < RING_SLOTS; r++)
			c.doll[static_cast<size_t>(FIRST_RING + r)] = Item{"ring_band"};
		REQUIRE(c.inventory.place(Item{"ring_gem"}, 0, 0, cellsOf("ring_gem")));
		CHECK(onDoll(party, 0, 0).empty());
		CHECK(c.doll[FIRST_RING].id == "ring_gem");
		CHECK(c.doll[FIRST_RING + 1].id == "ring_band");
		CHECK(inGrid(c, "ring_band"));
	}
	SUBCASE("a two-handed weapon over a sword and a shield takes off both; a shield over it takes it off") {
		Party party = emptyParty();
		Character& darius = party.members[0];
		giveSkill(pt, darius, Skill::Spear, Rank::Normal);
		darius.doll[MAIN_HAND] = Item{"sword"};
		darius.doll[OFF_HAND] = Item{"round_shield"};
		REQUIRE(darius.inventory.place(Item{"spear"}, 0, 0, cellsOf("spear")));
		CHECK(onDoll(party, 0, 0).empty());
		CHECK(darius.doll[MAIN_HAND].id == "spear");
		CHECK(darius.doll[OFF_HAND].empty());
		CHECK(inGrid(darius, "sword"));
		CHECK(inGrid(darius, "round_shield"));
		const PlacedItem* shield = nullptr;
		for (const PlacedItem& p : darius.inventory.items())
			if (p.item.id == "round_shield")
				shield = &p;
		REQUIRE(shield != nullptr);
		CHECK(onDoll(party, shield->x, shield->y).empty());
		CHECK(darius.doll[OFF_HAND].id == "round_shield");
		CHECK(darius.doll[MAIN_HAND].empty());
		CHECK(inGrid(darius, "spear"));
	}
	SUBCASE("no room in the grid for what comes off: refused, nothing changes") {
		Party party = emptyParty();
		Character& darius = party.members[0];
		darius.doll[BODY] = Item{"plate_armour"};
		giveSkill(pt, darius, Skill::HeavyArmour, Rank::Normal);
		const ItemCells leather = cellsOf("leather_armour");
		const ItemCells plate = cellsOf("plate_armour");
		// The leather armour's cells come free while it is held, too few for the plate.
		REQUIRE(plate.w * plate.h > leather.w * leather.h);
		REQUIRE(darius.inventory.place(Item{"leather_armour"}, 0, 0, leather));
		for (int y = 0; y < GRID_HEIGHT; y++)
			for (int x = 0; x < GRID_WIDTH; x++)
				if (x >= leather.w || y >= leather.h)
					REQUIRE(darius.inventory.place(Item{"bilberry"}, x, y, {1, 1}));
		CHECK(onDoll(party, 0, 0) == "No room in Darius's pack for the Plate armour");
		CHECK(darius.doll[BODY].id == "plate_armour");
		CHECK(darius.inventory.at(0, 0)->item.id == "leather_armour");
	}
	SUBCASE("no skill: still refused with the skill's message") {
		Party party = emptyParty();
		Character& darius = party.members[0];
		darius.doll[BODY] = Item{"leather_armour"};
		REQUIRE(darius.inventory.place(Item{"plate_armour"}, 0, 0, cellsOf("plate_armour")));
		CHECK(onDoll(party, 0, 0) == "Darius has no Heavy armour skill");
		CHECK(darius.doll[BODY].id == "leather_armour");
		CHECK(darius.inventory.at(0, 0)->item.id == "plate_armour");
	}
}

// Plan inventory-ux: a potion dropped on the doll is drunk by that character.
TEST_CASE("drag and drop: a potion on the doll is drunk, its effect applies, it is used up") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Party party = emptyParty();
	Character& egle = party.members[3];
	const auto drinkAt = [&](const char* id, bool identified = true) {
		REQUIRE(egle.inventory.place(Item{.id = id, .identified = identified}, 0, 0, cellsOf(id)));
		const auto [px, py] = cellPoint(l, 0, 0);
		const std::optional<HeldItem> held = pickUp(tables, party, 3, l, pictures, px, py);
		REQUIRE(held);
		const DropTarget t = dropTarget(l, tables, egle, *held, l.doll.cx(), l.doll.cy(), -1);
		CHECK(t.on == DropOn::Doll);
		return drop(tables, pt, party, 3, *held, t, pictures, testRng, 0.0).text;
	};
	const int amount = tables.item("potion_healing")->potionAmount;
	REQUIRE(amount > 0);
	REQUIRE(egle.healthMax > amount + 2);
	egle.health = egle.healthMax - amount - 2;
	CHECK(drinkAt("potion_healing") == "Eglė drinks the Healing potion");
	CHECK(egle.health == egle.healthMax - 2);
	CHECK(egle.inventory.items().empty()); // used up
	CHECK(drinkAt("potion_healing") == "Eglė drinks the Healing potion"); // capped at the maximum
	CHECK(egle.health == egle.healthMax);
	// The antidote clears poison; unidentified, it still works.
	egle.conditions.set(static_cast<size_t>(Condition::Poisoned));
	CHECK(drinkAt("potion_antidote", false) == "Eglė drinks the Unknown potion");
	CHECK_FALSE(egle.conditions.test(static_cast<size_t>(Condition::Poisoned)));
	// Unconscious: a heal wakes her up; dead: refused, the potion goes back.
	loseHealth(egle, egle.health);
	REQUIRE(egle.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	CHECK(drinkAt("potion_healing") == "Eglė drinks the Healing potion");
	CHECK(egle.health > 0);
	CHECK_FALSE(egle.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	egle.conditions.set(static_cast<size_t>(Condition::Dead));
	CHECK(drinkAt("potion_healing") == "Eglė is dead");
	CHECK(egle.inventory.items().size() == 1);
}

TEST_CASE("drag and drop: a ring goes to the first free ring") {
	const Tables& tables = shipped().tables;
	Party party = emptyParty();
	Character& c = party.members[0];
	const ItemRow& ring = *tables.item("ring_gem");
	CHECK(dollPositionFor(tables, c, ring) == FIRST_RING);
	c.doll[FIRST_RING] = Item{"ring_gem"};
	CHECK(dollPositionFor(tables, c, ring) == FIRST_RING + 1);
	for (int r = 0; r < RING_SLOTS; r++)
		c.doll[static_cast<size_t>(FIRST_RING + r)] = Item{"ring_band"};
	CHECK(dollPositionFor(tables, c, ring) == FIRST_RING); // all taken: the first (refused as taken)
	CHECK(dollPositionFor(tables, c, *tables.item("bilberry")) == -1); // not worn
	CHECK(dollPositionFor(tables, c, *tables.item("plate_armour")) == BODY);
}

TEST_CASE("drag and drop: onto a portrait, into that character's grid; no room, it stays") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	Party party = emptyParty();
	REQUIRE(party.members[0].inventory.place(Item{"sword"}, 0, 0, cellsOf("sword")));
	party.members[2].inventory.place(Item{"dagger"}, 0, 0, cellsOf("dagger"));
	const auto [sx, sy] = cellPoint(l, 0, 0);
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, sx, sy);
	REQUIRE(held);
	DropTarget t = dropTarget(l, tables, party.members[0], *held, sx, sy, 2); // the portrait wins over the grid
	CHECK(t.on == DropOn::Portrait);
	CHECK(t.member == 2);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text == "Bronze sword to Bruno");
	CHECK(party.members[0].inventory.items().empty());
	REQUIRE(party.members[2].inventory.at(1, 0) != nullptr); // the first free cell, beside the dagger
	CHECK(party.members[2].inventory.at(1, 0)->item.id == "sword");
	// From the doll too; a full grid keeps it on the doll.
	party.members[0].doll[BODY] = Item{"plate_armour"};
	for (int x = 0; x < GRID_WIDTH; x++)
		party.members[1].inventory.place(Item{"staff"}, x, 0, {1, GRID_HEIGHT});
	const auto [bx, by] = onItem(l, tables, party.members[0], pictures, BODY);
	held = pickUp(tables, party, 0, l, pictures, bx, by);
	REQUIRE(held);
	t = dropTarget(l, tables, party.members[0], *held, 0.f, 0.f, 1);
	CHECK(
		drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text ==
		"No room in Rūta's pack for the Plate armour"
	);
	CHECK(party.members[0].doll[BODY].id == "plate_armour");
	// Onto its own portrait: its own first free cell, without a word.
	held = pickUp(tables, party, 0, l, pictures, bx, by);
	t = dropTarget(l, tables, party.members[0], *held, 0.f, 0.f, 0);
	CHECK(drop(tables, pt, party, 0, *held, t, pictures, testRng, 0.0).text.empty());
	CHECK(party.members[0].inventory.at(0, 0)->item.id == "plate_armour");
}

TEST_CASE("an equip's refusal says why; the item's info box its skill and rank (plan item-skill-ranks)") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = emptyParty();
	Character& darius = party.members[0];
	const ItemRow& knights = *tables.item("knights_plate");
	CHECK(knights.rank == Rank::Expert);
	CHECK(
		equipRefusal(tables, pt, darius, Item{knights.id}, BODY, canEquip(tables, darius, knights, BODY)) ==
		"Darius has no Heavy armour skill"
	);
	giveSkill(pt, darius, Skill::HeavyArmour, Rank::Normal);
	CHECK(darius.skill(Skill::HeavyArmour).level == 1);
	CHECK(
		equipRefusal(tables, pt, darius, Item{knights.id}, BODY, canEquip(tables, darius, knights, BODY)) ==
		"The Knight's plate needs Heavy armour at Expert: Darius is at Normal"
	);
	giveSkill(pt, darius, Skill::HeavyArmour, Rank::Expert);
	CHECK(darius.skill(Skill::HeavyArmour).level == pt.rankLevel[static_cast<size_t>(Rank::Expert)]);
	CHECK(equip(tables, darius, Item{"knights_plate"}, BODY) == EquipCheck::Ok);
	const ItemRow& plate = *tables.item("plate_armour");
	CHECK(
		equipRefusal(tables, pt, darius, Item{plate.id}, BODY, canEquip(tables, darius, plate, BODY)) ==
		"Darius's body is taken"
	);
	CHECK(equipRefusal(tables, pt, darius, Item{plate.id}, BODY, EquipCheck::Ok).empty());
	CHECK(equipRefusal(tables, pt, darius, Item{"bilberry"}, -1, EquipCheck::NotWorn) == "Bilberries cannot be worn");

	CHECK(slotText(Slot::MainHand) == "main hand");
}

TEST_CASE("a foldable item: folded in the grid, whole on the doll (plan foldable-items)") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	const ItemRow& cloak = *tables.item("wool_cloak");
	CHECK(itemGridPictureFile(cloak, MEDIA_DIR).ends_with("/wool_cloak_folded.png"));
	CHECK(itemPictureFile(cloak, MEDIA_DIR).ends_with("/wool_cloak.png"));
	const ItemRow& sword = *tables.item("sword"); // not foldable: one picture
	CHECK(itemGridPictureFile(sword, MEDIA_DIR) == itemPictureFile(sword, MEDIA_DIR));

	ItemPictures pictures{MEDIA_DIR};
	const ItemCells cells = pictures.cells(cloak);
	CHECK(cells.w == 2);
	CHECK(cells.h == 1);
	CHECK(cellsOf("wool_cloak").w == 2);
	CHECK(cellsOf("wool_cloak").h == 1);
	// A 2 x 1 hole in a full grid takes it.
	InventoryGrid grid;
	for (int y = 0; y < GRID_HEIGHT; y++)
		for (int x = 0; x < GRID_WIDTH; x++)
			if (y != 4 || x < 6 || x > 7)
				REQUIRE(grid.place(Item{"bilberry"}, x, y, {}));
	CHECK(grid.freeCell(cells) == std::optional{std::pair{6, 4}});

	// Worn, its whole picture; taken off by its hem, folded in the pointer's hand, its last cell held.
	Party party = emptyParty();
	Character& c = party.members[0];
	c.doll[static_cast<size_t>(Slot::Cloak)] = Item{"wool_cloak"};
	const DollLayer worn = dollLayers(l, tables, c, pictures).front();
	CHECK(worn.w == 4 * ITEM_CELL_PIXELS);
	CHECK(worn.h == 6 * ITEM_CELL_PIXELS);
	const float x = worn.rect.x + worn.rect.w * 0.85f, y = worn.rect.y + worn.rect.h * 0.1f;
	CHECK(dollItemAt(l, tables, c, pictures, x, y) == static_cast<int>(Slot::Cloak));
	const std::optional<HeldItem> held = pickUp(tables, party, 0, l, pictures, x, y);
	REQUIRE(held);
	CHECK(held->cells.w == 2);
	CHECK(held->cells.h == 1);
	CHECK(held->grabX == 1);
	CHECK(held->grabY == 0);
	// Dropped on the doll again it goes on.
	CHECK(
		drop(tables, shipped().party, party, 0, *held, dropTarget(l, tables, c, *held, x, y, -1), pictures, testRng, 0)
			.text.empty()
	);
	CHECK(c.doll[static_cast<size_t>(Slot::Cloak)].id == "wool_cloak");
}

TEST_CASE("item-info-box: the type, the numbers, the description, the value and the state of each kind") {
	using Lines = std::vector<std::string>;
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const auto box = [&](const Item& item) { return itemInfoBox(tables, pt, item); };
	const auto type = [&](const char* id) { return itemType(*tables.item(id)); };

	const ItemInfoBox plate = box(Item{"knights_plate"});
	CHECK(plate.name == "Knight's plate");
	CHECK(plate.type == "Heavy armour");
	CHECK(plate.lines == Lines{"Armour: +24", "Worn on: body", "Needs: Heavy armour at Expert"});
	CHECK(plate.description == tables.item("knights_plate")->description);
	CHECK(plate.value == "900");
	CHECK(plate.state.empty());
	CHECK(plate.reading.empty());
	CHECK(box(Item{"plate_armour"}).lines.back() == "Needs: Heavy armour"); // any rank
	CHECK(box(Item{"sword"}).lines == Lines{"Damage: 3d3 +4", "Attack: +4", "Worn on: main hand", "Needs: Sword"});
	CHECK(box(Item{"spear"}).lines == Lines{"Damage: 1d10", "Worn on: main hand, two-handed", "Needs: Spear"});
	CHECK(box(Item{"wool_cloak"}).lines == Lines{"Armour: +1", "Worn on: back"});
	CHECK(box(Item{"composite_bow"}).lines[1] == "Attack: +2");

	const ItemInfoBox berry = box(Item{"bilberry"});
	CHECK(berry.type == "Reagent");
	CHECK(berry.lines == std::vector<std::string>{"Power: 1"}); // plan alchemy-elements
	CHECK(berry.value == "2");
	const ItemInfoBox key = box(Item{"granary_key"});
	CHECK(key.type == "Key");
	CHECK(key.description.starts_with("Quest item: "));
	CHECK(key.value == "0");

	Item broken{"sword"};
	broken.broken = true;
	CHECK(box(broken).state == "Broken");
	CHECK(box(broken).hints == Lines{"It does nothing until mended. Right-click to repair (Repair 4)"});
	broken.enchantment = "of_fire";
	broken.identified = false;
	CHECK(box(broken).state == "Broken, not identified");
	CHECK(box(broken).hints.size() == 2);

	CHECK(type("iron_helm") == "Helm");
	CHECK(type("wool_cloak") == "Cloak");
	CHECK(type("round_shield") == "Shield");
	CHECK(type("club") == "Mace");
	CHECK(type("amulet") == "Amulet");
	CHECK(type("potion_healing") == "Potion");
	CHECK(type("book_bless") == "Spell book");
	CHECK(type("rune_bless") == "Rune stone");
	CHECK(type("prayer_book") == "Book"); // its row's
	CHECK(type("order_letter") == "Letter"); // its row's
	ItemRow quest{.id = "q", .name = "Q", .kind = ItemKind::Quest};
	CHECK(itemType(quest) == "Quest item");
}

TEST_CASE(
	"item-info-box: every shipped item has a description, a reagent says how to use it, a quest item what it is"
) {
	for (const ItemRow& item : shipped().tables.items) {
		INFO(item.id);
		CHECK_FALSE(item.description.empty());
		CHECK(item.description.size() <= 260); // one to three sentences
		if (item.kind == ItemKind::Reagent)
			CHECK(item.description.ends_with("(Drop it on an empty bottle to brew it.)"));
		CHECK(item.description.starts_with("Quest item: ") == (item.kind == ItemKind::Quest));
	}
}

TEST_CASE("item-info-box: its parts lie inside it, above the party bar; the picture's and the text's columns apart") {
	const ui::Rect above{0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM};
	for (const float width : {ui::ITEM_INFO_W, ui::ITEM_INFO_WIDE})
		for (const float textH : {4.f, 20.f, 36.f})
			for (const float signsH : {0.f, 9.f})
				for (const auto& [w, h] : {std::pair{1, 1}, {1, 9}, {4, 6}, {2, 1}, {5, 3}}) {
					const ui::ItemInfoLayout l = ui::itemInfoLayout(width, textH, signsH, w, h);
					INFO(width, " ", textH, " ", signsH, " ", w, " x ", h);
					CHECK(l.fits);
					CHECK(l.page.within(above));
					for (const ui::Rect& r : {l.picture, l.title, l.signs, l.text, l.value})
						CHECK(r.within(l.field));
					CHECK(l.picture.x + l.picture.w < l.text.x);
					CHECK(l.picture.w / l.picture.h == doctest::Approx(static_cast<float>(w) / static_cast<float>(h)));
					CHECK(l.picture.w <= static_cast<float>(w) * ui::ITEM_INFO_CELL + 0.01f);
					CHECK(l.title.y >= l.signs.y + l.signs.h - 0.01f);
					CHECK(l.signs.y >= l.text.y + l.text.h - 0.01f);
					CHECK(l.text.y > l.value.y + l.value.h);
					CHECK(l.text.w == doctest::Approx(ui::itemInfoTextW(width)));
				}
	// Too long a text: the wide box is next, then its lines closer, above the value still.
	const ui::ItemInfoLayout full = ui::itemInfoLayout(ui::ITEM_INFO_WIDE, 70.f, 0.f, 1, 1);
	CHECK_FALSE(full.fits);
	CHECK(full.page.within(above));
	CHECK(full.text.h < 70.f);
	CHECK(full.text.y > full.value.y + full.value.h);
	CHECK(ui::ITEM_INFO_CELL == characterScreen().cell); // as large as in the grid
	// Play-test round 1: a letter's box (about 42 units of lines) leaves a good part of the inventory in view.
	const ui::ItemInfoLayout letter = ui::itemInfoLayout(ui::ITEM_INFO_WIDE, 42.f, 0.f, 1, 2);
	CHECK(letter.fits);
	CHECK(letter.page.w * letter.page.h < 0.6f * above.w * above.h);
	CHECK(ui::itemInfoTextW(ui::ITEM_INFO_WIDE) > ui::itemInfoTextW(ui::ITEM_INFO_W));
}

TEST_CASE("the starting items: in the grids at the first free cells; an unknown one or no room is an error") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = defaultParty(pt);
	std::vector<std::string> errors;
	giveStartingItems(tables, pt, TABLES_DIR, MEDIA_DIR, party, errors);
	CHECK(errors.empty());
	const InventoryGrid& darius = party.members[0].inventory;
	CHECK_FALSE(std::ranges::any_of(darius.items(), [](const PlacedItem& p) {
		return p.item.id == "plate_armour"; // no extras: the skills' items only (the user 2026-12-16)
	}));
	REQUIRE(darius.at(0, 0) != nullptr);
	CHECK(
		darius.at(0, 0)->item.id == "wooden_sword"
	); // his skills' items first, in the grid, not worn (the user 2026-12-16)
	CHECK(party.members[0].doll[static_cast<size_t>(Slot::MainHand)].id.empty());

	PartyTables bad = pt;
	bad.defaultParty[1].items = {"no_such_thing"};
	bad.defaultParty[2].items.assign(GRID_WIDTH + 1, "spear"); // 1 x 9: a row of them fills the grid
	Party other = defaultParty(bad);
	errors.clear();
	giveStartingItems(tables, bad, "t", MEDIA_DIR, other, errors);
	// His skill's mace and first spell take their cells first, so spears find no room (plan skill-starting-items).
	REQUIRE(errors.size() >= 2);
	CHECK(errors[0].starts_with("t/party_default.tsv:"));
	CHECK(errors[0].find("items: no item 'no_such_thing'") != std::string::npos);
	CHECK(errors[1].find("items: no room for 'spear' in Bruno's grid") != std::string::npos);

	MapErrors parsed("p.tsv");
	const std::vector<CreationChoice> rows = parseDefaultParty(
		"name\tclass\tportrait\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\titems\n"
		"A\tfighter\t5\t1\t1\t1\t1\t1\t1\tsword axe\tsword plate_armour\n",
		parsed
	);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].items == std::vector<std::string>{"sword", "plate_armour"});
	CHECK(rows[0].portrait == 5);
}

TEST_CASE(
	"an unidentified item on the screen: its name, its info box, identified by a right-click (plan "
	"unidentified-items)"
) {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = defaultParty(pt);
	std::vector<std::string> errors;
	giveStartingItems(tables, pt, TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	constexpr int EGLE = 3, DARIUS = 0;
	InventoryGrid& egle = party.members[EGLE].inventory; // a found ring and potion, unidentified
	for (const Item& found : {foundItem(tables, "ring_gem", "of_might", 3), foundItem(tables, "potion_might")}) {
		const auto at = egle.freeCell(cellsOf(found.id.c_str()));
		REQUIRE(at);
		REQUIRE(egle.place(found, at->first, at->second, cellsOf(found.id.c_str())));
	}
	const InventoryGrid& grid = egle;
	const auto placed = [&](const char* id) {
		const auto it = std::ranges::find(grid.items(), std::string(id), [](const PlacedItem& p) { return p.item.id; });
		REQUIRE(it != grid.items().end());
		return *it;
	};
	const PlacedItem ring = placed("ring_gem");
	CHECK(ring.item == Item{"ring_gem", "of_might", 3, false});
	const ItemInfoBox unknown = itemInfoBox(tables, pt, ring.item);
	CHECK(unknown.name == "Unknown ring");
	CHECK(unknown.type == "Ring");
	CHECK(unknown.lines == std::vector<std::string>{"Worn on: finger"}); // no Special line
	CHECK(
		unknown.hints == std::vector<std::string>{"Its magic does not work until identified. Right-click to identify"}
	); // not the power it takes (plan identify-no-hint)
	CHECK(unknown.description.empty()); // nor what it is, nor its value
	CHECK(unknown.value == "?");
	CHECK(unknown.state == "Not identified");

	const CharacterScreenLayout l = characterScreen();
	ItemPictures pictures{MEDIA_DIR};
	const auto [rx, ry] = cellPoint(l, ring.x, ring.y);
	// Eglė's grid shown, but Darius tries it after it went to his pack: he has no skill.
	Party moved = party;
	moved.members[DARIUS].inventory = moved.members[EGLE].inventory;
	CHECK(identifyAt(tables, pt, moved, DARIUS, l, pictures, rx, ry) == "Darius has no Identify item skill");
	const PlacedItem potion = placed("potion_might");
	const auto [px, py] = cellPoint(l, potion.x, potion.y);
	// Too hard for her: that it failed, not what it takes (plan identify-no-hint).
	CHECK(identifyAt(tables, pt, party, EGLE, l, pictures, px, py) == "Eglė cannot identify the Unknown potion");
	CHECK(identifyAt(tables, pt, party, EGLE, l, pictures, rx, ry) == "Eglė identifies the Gem ring of Might");
	CHECK(identifyAt(tables, pt, party, EGLE, l, pictures, rx, ry).empty()); // known now
	const Item& known = placed("ring_gem").item;
	CHECK(known.identified);
	const ItemInfoBox box = itemInfoBox(tables, pt, known);
	CHECK(box.name == "Gem ring of Might");
	CHECK(box.lines == std::vector<std::string>{"Special: Might +3", "Worn on: finger"});
	CHECK(box.value == "180");
	CHECK(box.state.empty());
	CHECK(box.hints.empty());
	const Rect off = l.page;
	CHECK(identifyAt(tables, pt, party, EGLE, l, pictures, off.x + 0.5f, off.y + 0.5f).empty()); // no item there

	// The refusal names it as the screen does: unknown until identified.
	Character& darius = party.members[DARIUS];
	const Item sword{"sword", "of_fire", 0, false};
	unequip(tables, darius, MAIN_HAND); // he starts with his sword on (plan skill-starting-items)
	CHECK(equip(tables, darius, sword, MAIN_HAND) == EquipCheck::Ok);
	CHECK(
		equipRefusal(
			tables,
			pt,
			darius,
			sword,
			MAIN_HAND,
			canEquip(tables, darius, *tables.item("sword"), MAIN_HAND)
		) == "Darius's main hand is taken"
	);
	CHECK(
		equipRefusal(tables, pt, darius, Item{"ring_gem", "of_might", 3, false}, BODY, EquipCheck::WrongSlot) ==
		"The Unknown ring goes on the ring"
	);
}

TEST_CASE("the Skills page (plan character-skills-page): MM6's two panels, the known skills under their groups") {
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen(CharacterPage::Skills);
	CHECK(pageButton(CharacterPage::Skills) == ScreenButton::Skills);
	CHECK(pageButton(CharacterPage::Stats) == ScreenButton::Stats);
	CHECK(pageButton(CharacterPage::Inventory) == ScreenButton::Inventory);
	Character darius = emptyParty().members[0]; // a fighter: sword, light armour, shield, bodybuilding and picks
	const SkillsPageLayout page = skillsPage(l, pt, darius);
	CHECK(page.header.within(l.grid));
	CHECK(page.panels[0].within(l.grid));
	CHECK(page.panels[1].within(l.grid));
	CHECK_FALSE(page.panels[0].overlaps(page.panels[1]));
	CHECK(page.panels[0].x < page.panels[1].x);
	// Weapons then Magic left, Armour then Misc right; a group with no known skill shows its heading alone.
	CHECK(page.headings[0].group == SkillGroup::Weapon);
	CHECK(page.headings[1].group == SkillGroup::Magic);
	CHECK(page.headings[2].group == SkillGroup::Armour);
	CHECK(page.headings[3].group == SkillGroup::Misc);
	CHECK(page.headings[0].rect.y > page.headings[1].rect.y);
	CHECK(page.headings[1].rect.within(page.panels[0]));
	CHECK(page.headings[2].rect.within(page.panels[1]));
	// A row per known skill (level above 0), in its group's panel, under its heading, in skills.tsv's order.
	const auto known = std::ranges::count_if(darius.skills, [](const SkillLevel& s) { return s.level > 0; });
	CHECK(std::ssize(page.rows) == known);
	float lastY = 1e9f;
	size_t lastPanel = 0;
	for (const SkillPageRow& row : page.rows) {
		CAPTURE(SKILL_NAMES[static_cast<size_t>(row.skill)]);
		CHECK(darius.skill(row.skill).level > 0);
		const SkillGroup group = pt.skill(row.skill).group;
		const size_t panel = group == SkillGroup::Weapon || group == SkillGroup::Magic ? 0 : 1;
		CHECK(row.rect.within(page.panels[panel]));
		if (panel != lastPanel)
			lastY = 1e9f;
		CHECK(row.rect.y < lastY);
		lastY = row.rect.y;
		lastPanel = panel;
		CHECK(skillRowAt(page, row.rect.cx(), row.rect.cy()) == row.skill);
	}
	CHECK(skillRowAt(page, page.header.cx(), page.header.cy()) == std::nullopt);
	CHECK(std::ranges::find(page.rows, Skill::Fire, &SkillPageRow::skill) == page.rows.end()); // not known: hidden
	CHECK(gridCellAt(l, l.grid.cx(), l.grid.cy()) == std::nullopt); // no grid under it
	// Every skill known: the lines shrink, all still in their panels.
	for (SkillLevel& s : darius.skills)
		s.level = 1;
	const SkillsPageLayout full = skillsPage(l, pt, darius);
	CHECK(std::ssize(full.rows) == SKILLS - 1);
	for (const SkillPageRow& row : full.rows)
		CHECK(row.rect.within(
			full.panels
				[pt.skill(row.skill).group == SkillGroup::Weapon || pt.skill(row.skill).group == SkillGroup::Magic ? 0
																												   : 1]
		));
}

TEST_CASE("the Skills page: a click raises a skill the points allow, else says why; the info box") {
	const PartyTables& pt = shipped().party;
	Character darius = emptyParty().members[0];
	REQUIRE(darius.skill(Skill::Sword).level == 1);
	darius.skillPoints = 4;
	CHECK(clickSkill(darius, Skill::Sword).empty()); // 1 -> 2: 2 points
	CHECK(darius.skill(Skill::Sword).level == 2);
	CHECK(darius.skillPoints == 2);
	CHECK(clickSkill(darius, Skill::Sword) == "Needs 3 skill points");
	CHECK(darius.skill(Skill::Sword).level == 2);
	CHECK(darius.skillPoints == 2);
	const std::string info = skillInfo(pt, darius, Skill::Sword);
	CHECK(info.starts_with(skillText(pt.skill(Skill::Sword)) + "\nLevel 2, Normal\n"));
	CHECK(info.find("Next rank: Expert at level 4") != std::string::npos);
	CHECK(info.find("Fighter's highest rank: Expert") != std::string::npos);
	CHECK(info.find("Next level: 3 skill points") != std::string::npos);
	darius.skills[static_cast<size_t>(Skill::HeavyArmour)] = {.level = 10, .rank = Rank::Grandmaster};
	const std::string top = skillInfo(pt, darius, Skill::HeavyArmour);
	CHECK(top.starts_with("Heavy armour\n"));
	CHECK(top.find("Next rank") == std::string::npos);
}

TEST_CASE("the starting item of each skill (plan skill-starting-items): in the grid, never worn") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const auto has = [](const Character& c, const char* id) {
		return std::ranges::any_of(c.inventory.items(), [&](const PlacedItem& p) { return p.item.id == id; }) ||
			   std::ranges::any_of(c.doll, [&](const Item& i) { return i.id == id; });
	};
	const auto worn = [](const Character& c, Slot slot) { return c.doll[static_cast<size_t>(slot)].id; };
	const auto make = [&](const std::vector<Skill>& picks) {
		CreationChoice choice = pt.defaultParty[0]; // Darius: a fighter (sword, light armour fixed)
		choice.picks = picks;
		return createCharacter(pt, choice);
	};

	Character c = make({Skill::Staff, Skill::Shield});
	CHECK(giveSkillItems(tables, pt, MEDIA_DIR, c).empty());
	for (const char* id : {"wooden_sword", "leather_armour", "staff", "round_shield"}) // fixed and picked skills' items
		CHECK_MESSAGE(has(c, id), id);
	CHECK_FALSE(has(c, "mace"));
	for (const Item& i : c.doll) // the player puts them on (the user 2026-12-16)
		CHECK(i.id.empty());
	CHECK(c.inventory.items().size() == 4);
	CHECK(worn(c, Slot::MainHand).empty());

	// No row, nothing: the misc skills and bodybuilding.
	c = make({Skill::Repair, Skill::Bodybuilding});
	CHECK(giveSkillItems(tables, pt, MEDIA_DIR, c).empty());
	CHECK(c.inventory.items().size() == 2); // the fixed skills' sword and leather armour only

	// Alchemy: a healing potion, MM's red one (round 2: no mixing rules yet, so no empty bottle and reagent).
	c = make({Skill::Alchemy, Skill::Repair});
	CHECK(giveSkillItems(tables, pt, MEDIA_DIR, c).empty());
	CHECK(has(c, "potion_healing"));

	// An unknown item id in the table is an error; no room is one too.
	PartyTables bad = pt;
	bad.skills[static_cast<size_t>(Skill::Axe)].startItem = "no_such_thing";
	c = make({Skill::Axe, Skill::Spear});
	const std::vector<std::string> problems = giveSkillItems(tables, bad, MEDIA_DIR, c);
	REQUIRE(problems.size() == 1);
	CHECK(problems[0].starts_with("skills.tsv:"));
	CHECK(problems[0].find("start_item: no item 'no_such_thing'") != std::string::npos);
	CHECK(has(c, "spear"));
	for (int i = 0; i < GRID_WIDTH * GRID_HEIGHT; i++) {
		const auto at = c.inventory.freeCell(cellsOf("spear"));
		if (at)
			c.inventory.place(Item{"spear"}, at->first, at->second, cellsOf("spear"));
	}
	c.skills[static_cast<size_t>(Skill::Mace)].level = 1;
	CHECK(giveSkillItems(tables, pt, MEDIA_DIR, c).size() >= 1);
}
