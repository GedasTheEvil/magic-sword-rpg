// The character's screen (plan inventory-screen): its layout on the canvas, where the pointer is on it, the drag and
// drop of items (within the grid, onto the doll, onto a portrait), the refusal messages and the item tooltip (plan
// item-skill-ranks), the starting items. On the shipped tables and pictures.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/ui_layout.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/inventory.h"
#include "../../src/rules/party_tables.h"
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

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

TEST_CASE("the character's screen: the page above the party bar, the doll's wells apart, the grid 14 x 9") {
	const CharacterScreenLayout l = characterScreen();
	const Rect canvas = {0, 0, ui::CANVAS_W, ui::CANVAS_H};
	CHECK(l.page.within(canvas));
	CHECK(l.title.within(l.page));
	CHECK(l.doll.within(l.page));
	CHECK(l.grid.within(l.page));
	CHECK_FALSE(l.doll.overlaps(l.grid));
	CHECK_FALSE(l.title.overlaps(l.grid));
	CHECK_FALSE(l.title.overlaps(l.doll));
	CHECK(l.grid.w == doctest::Approx(l.cell * GRID_WIDTH));
	CHECK(l.grid.h == doctest::Approx(l.cell * GRID_HEIGHT));
	for (int a = 0; a < DOLL_POSITIONS; a++) {
		CAPTURE(a);
		const Rect& w = l.wells[static_cast<size_t>(a)];
		CHECK(w.within(l.doll));
		CHECK(wellAt(l, w.cx(), w.cy()) == a);
		for (int b = a + 1; b < DOLL_POSITIONS; b++)
			CHECK_FALSE(w.overlaps(l.wells[static_cast<size_t>(b)]));
	}
	// The party bar and its message line stay clear of the page in any window: 4:3, 16:9, 21:9, taller.
	for (const auto& [w, h] : {std::pair{1024, 768}, {1280, 720}, {2560, 1080}, {800, 1000}}) {
		CAPTURE(w);
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, w, h);
		const ui::PartyBarLayout bar = ui::partyBar(100.f * static_cast<float>(w) / static_cast<float>(h));
		const float messageTop = (bar.message.y + bar.message.h) / 100.f; // of the window's height
		const float pageBottom = (l.page.y - area.y) / area.h;
		CHECK(pageBottom > messageTop);
	}
}

TEST_CASE("the character's screen: grid cells under the pointer, the items' rects") {
	const CharacterScreenLayout l = characterScreen();
	const Rect& g = l.grid;
	CHECK(gridCellAt(l, g.x + 0.1f, g.y + g.h - 0.1f) == std::pair{0, 0}); // the top left
	CHECK(gridCellAt(l, g.x + g.w - 0.1f, g.y + 0.1f) == std::pair{GRID_WIDTH - 1, GRID_HEIGHT - 1});
	CHECK(gridCellAt(l, g.x - 0.5f, g.cy()) == std::nullopt);
	CHECK(wellAt(l, g.cx(), g.cy()) == -1);
	const Rect sword = gridRect(l, 2, 1, {1, 4});
	CHECK(sword.w == doctest::Approx(l.cell));
	CHECK(sword.h == doctest::Approx(4 * l.cell));
	CHECK(gridCellAt(l, sword.cx(), sword.y + sword.h - 0.1f) == std::pair{2, 1}); // its top cell
	CHECK(gridCellAt(l, sword.cx(), sword.y + 0.1f) == std::pair{2, 4}); // its bottom cell
	// On the doll an item keeps its shape inside its well, no bigger than in the grid; its offset moves it.
	for (int p = 0; p < DOLL_POSITIONS; p++) {
		CAPTURE(p);
		const Rect r = dollRect(l, p, {2, 3}, 0, 0);
		CHECK(r.within(l.wells[static_cast<size_t>(p)]));
		CHECK(r.h == doctest::Approx(r.w * 1.5f));
		CHECK(r.w <= 2 * l.cell + 0.001f);
	}
	const Rect at = dollRect(l, BODY, {2, 3}, 0, 0), moved = dollRect(l, BODY, {2, 3}, 64, 64);
	CHECK(moved.x > at.x);
	CHECK(moved.y < at.y); // pixels down
}

TEST_CASE("drag and drop: within the grid, by the cell it was taken by; refused, it goes back") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	Party party = emptyParty();
	Character& darius = party.members[0];
	REQUIRE(darius.inventory.place(Item{"sword"}, 0, 0, cellsOf("sword"))); // 1 x 4
	REQUIRE(darius.inventory.place(Item{"plate_armour"}, 3, 0, cellsOf("plate_armour"))); // 2 x 3
	const auto [px, py] = cellPoint(l, 0, 2); // the sword's third cell
	CHECK_FALSE(pickUp(tables, party, 0, l, l.grid.x + l.grid.w - 0.1f, l.grid.y + 0.1f, MEDIA_DIR)); // no item
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, px, py, MEDIA_DIR);
	REQUIRE(held);
	CHECK(held->item.id == "sword");
	CHECK(held->grabY == 2);
	CHECK(darius.inventory.items().size() == 1); // out of the grid while held
	// Dropped with the pointer on cell (6, 4): its top left at (6, 2).
	const auto [dx, dy] = cellPoint(l, 6, 4);
	DropTarget t = dropTarget(l, tables, darius, *held, dx, dy, -1);
	CHECK(t.on == DropOn::Grid);
	CHECK(std::pair{t.x, t.y} == std::pair{6, 2});
	CHECK(drop(tables, shipped().party, party, 0, *held, t).empty());
	REQUIRE(darius.inventory.at(6, 5) != nullptr);
	CHECK(darius.inventory.at(6, 5)->item.id == "sword");
	// Over the armour: refused, back at (6, 2).
	held = pickUp(tables, party, 0, l, dx, dy, MEDIA_DIR);
	REQUIRE(held);
	const auto [ax, ay] = cellPoint(l, 4, 1);
	t = dropTarget(l, tables, darius, *held, ax, ay, -1);
	CHECK(drop(tables, shipped().party, party, 0, *held, t) == "No room there for the Sword");
	CHECK(darius.inventory.at(6, 2)->item.id == "sword");
	// Nowhere (off the page): back without a word.
	held = pickUp(tables, party, 0, l, dx, dy, MEDIA_DIR);
	t = dropTarget(l, tables, darius, *held, 1.f, 99.f, -1);
	CHECK(t.on == DropOn::Nowhere);
	CHECK(drop(tables, shipped().party, party, 0, *held, t).empty());
	CHECK(darius.inventory.at(6, 2)->item.id == "sword");
}

TEST_CASE("drag and drop: onto the doll by the equip rule, off it again; the refusals say why") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	Party party = emptyParty();
	Character& darius = party.members[0]; // a warrior: sword, leather, shield; no plate
	REQUIRE(darius.inventory.place(Item{"sword"}, 0, 0, cellsOf("sword")));
	REQUIRE(darius.inventory.place(Item{"plate_armour"}, 2, 0, cellsOf("plate_armour")));
	REQUIRE(darius.inventory.place(Item{"spear"}, 5, 0, cellsOf("spear")));
	const Rect& body = l.wells[static_cast<size_t>(BODY)];
	// Anywhere on the doll: the item's own slot.
	const auto [sx, sy] = cellPoint(l, 0, 0);
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, sx, sy, MEDIA_DIR);
	REQUIRE(held);
	DropTarget t = dropTarget(l, tables, darius, *held, body.cx(), body.cy(), -1);
	CHECK(t.on == DropOn::Doll);
	CHECK(t.position == MAIN_HAND);
	CHECK(drop(tables, pt, party, 0, *held, t).empty());
	CHECK(darius.doll[MAIN_HAND].id == "sword");
	// No plate skill: refused, back in the grid.
	const auto [ax, ay] = cellPoint(l, 2, 0);
	held = pickUp(tables, party, 0, l, ax, ay, MEDIA_DIR);
	t = dropTarget(l, tables, darius, *held, body.cx(), body.cy(), -1);
	CHECK(drop(tables, pt, party, 0, *held, t) == "Darius has no Plate skill");
	CHECK(darius.doll[BODY].empty());
	CHECK(darius.inventory.at(2, 0)->item.id == "plate_armour");
	// The spear takes both hands: the main hand is taken by the sword.
	giveSkill(pt, darius, Skill::Spear, Rank::Normal);
	const auto [qx, qy] = cellPoint(l, 5, 0);
	held = pickUp(tables, party, 0, l, qx, qy, MEDIA_DIR);
	t = dropTarget(l, tables, darius, *held, body.cx(), body.cy(), -1);
	CHECK(drop(tables, pt, party, 0, *held, t) == "Darius's main hand is taken");
	// Off the doll: the sword, by its middle; then the spear goes on, and its off hand well gives it back.
	const Rect& main = l.wells[static_cast<size_t>(MAIN_HAND)];
	held = pickUp(tables, party, 0, l, main.cx(), main.cy(), MEDIA_DIR);
	REQUIRE(held);
	CHECK(held->item.id == "sword");
	CHECK(held->position == MAIN_HAND);
	CHECK(std::pair{held->grabX, held->grabY} == std::pair{0, 2});
	CHECK(darius.doll[MAIN_HAND].empty());
	const auto [ex, ey] = cellPoint(l, 10, 2);
	t = dropTarget(l, tables, darius, *held, ex, ey, -1);
	CHECK(drop(tables, pt, party, 0, *held, t).empty());
	held = pickUp(tables, party, 0, l, qx, qy, MEDIA_DIR);
	t = dropTarget(l, tables, darius, *held, body.cx(), body.cy(), -1);
	CHECK(drop(tables, pt, party, 0, *held, t).empty());
	CHECK(darius.doll[MAIN_HAND].id == "spear");
	const Rect& off = l.wells[static_cast<size_t>(OFF_HAND)];
	held = pickUp(tables, party, 0, l, off.cx(), off.cy(), MEDIA_DIR);
	REQUIRE(held);
	CHECK(held->item.id == "spear");
	putBack(party, *held);
	CHECK(darius.doll[MAIN_HAND].id == "spear");
	// Over an empty well: nothing to take.
	CHECK_FALSE(pickUp(tables, party, 0, l, body.cx(), body.cy(), MEDIA_DIR));
}

TEST_CASE("drag and drop: a ring goes to the ring well under the pointer, else the first free one") {
	const Tables& tables = shipped().tables;
	const CharacterScreenLayout l = characterScreen();
	Party party = emptyParty();
	Character& c = party.members[0];
	const ItemRow& ring = *tables.item("ring_gem");
	CHECK(dollPositionFor(tables, c, ring, FIRST_RING + 3) == FIRST_RING + 3);
	CHECK(dollPositionFor(tables, c, ring, BODY) == FIRST_RING);
	c.doll[FIRST_RING] = Item{"ring_gem"};
	CHECK(dollPositionFor(tables, c, ring, -1) == FIRST_RING + 1);
	for (int r = 0; r < RING_SLOTS; r++)
		c.doll[static_cast<size_t>(FIRST_RING + r)] = Item{"ring_band"};
	CHECK(dollPositionFor(tables, c, ring, -1) == FIRST_RING); // all taken: the first (refused as taken)
	CHECK(dollPositionFor(tables, c, *tables.item("bilberry"), BODY) == -1); // not worn
	CHECK(dollPositionFor(tables, c, *tables.item("plate_armour"), MAIN_HAND) == BODY);
	const Rect& r3 = l.wells[static_cast<size_t>(FIRST_RING + 3)];
	const HeldItem held{.item = Item{"ring_band"}, .cells = {1, 1}};
	CHECK(dropTarget(l, tables, c, held, r3.cx(), r3.cy(), -1).position == FIRST_RING + 3);
}

TEST_CASE("drag and drop: onto a portrait, into that character's grid; no room, it stays") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	const CharacterScreenLayout l = characterScreen();
	Party party = emptyParty();
	REQUIRE(party.members[0].inventory.place(Item{"sword"}, 0, 0, cellsOf("sword")));
	party.members[2].inventory.place(Item{"mace"}, 0, 0, cellsOf("mace"));
	const auto [sx, sy] = cellPoint(l, 0, 0);
	std::optional<HeldItem> held = pickUp(tables, party, 0, l, sx, sy, MEDIA_DIR);
	REQUIRE(held);
	DropTarget t = dropTarget(l, tables, party.members[0], *held, sx, sy, 2); // the portrait wins over the grid
	CHECK(t.on == DropOn::Portrait);
	CHECK(t.member == 2);
	CHECK(drop(tables, pt, party, 0, *held, t) == "Sword to Gintaras");
	CHECK(party.members[0].inventory.items().empty());
	REQUIRE(party.members[2].inventory.at(1, 0) != nullptr); // the first free cell, beside the mace
	CHECK(party.members[2].inventory.at(1, 0)->item.id == "sword");
	// From the doll too; a full grid keeps it on the doll.
	party.members[0].doll[BODY] = Item{"plate_armour"};
	for (int x = 0; x < GRID_WIDTH; x++)
		party.members[1].inventory.place(Item{"staff"}, x, 0, {1, GRID_HEIGHT});
	const Rect& body = l.wells[static_cast<size_t>(BODY)];
	held = pickUp(tables, party, 0, l, body.cx(), body.cy(), MEDIA_DIR);
	REQUIRE(held);
	t = dropTarget(l, tables, party.members[0], *held, 0.f, 0.f, 1);
	CHECK(drop(tables, pt, party, 0, *held, t) == "No room in Ruta's pack for the Plate armour");
	CHECK(party.members[0].doll[BODY].id == "plate_armour");
	// Onto its own portrait: its own first free cell, without a word.
	held = pickUp(tables, party, 0, l, body.cx(), body.cy(), MEDIA_DIR);
	t = dropTarget(l, tables, party.members[0], *held, 0.f, 0.f, 0);
	CHECK(drop(tables, pt, party, 0, *held, t).empty());
	CHECK(party.members[0].inventory.at(0, 0)->item.id == "plate_armour");
}

TEST_CASE("an equip's refusal says why; the item's tooltip its skill and rank (plan item-skill-ranks)") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = emptyParty();
	Character& darius = party.members[0];
	const ItemRow& knights = *tables.item("knights_plate");
	CHECK(knights.rank == Rank::Expert);
	CHECK(
		equipRefusal(tables, pt, darius, Item{knights.id}, BODY, canEquip(tables, darius, knights, BODY)) ==
		"Darius has no Plate skill"
	);
	giveSkill(pt, darius, Skill::Plate, Rank::Normal);
	CHECK(darius.skill(Skill::Plate).level == 1);
	CHECK(
		equipRefusal(tables, pt, darius, Item{knights.id}, BODY, canEquip(tables, darius, knights, BODY)) ==
		"The Knight's plate needs Plate at Expert: Darius is at Normal"
	);
	giveSkill(pt, darius, Skill::Plate, Rank::Expert);
	CHECK(darius.skill(Skill::Plate).level == pt.rankLevel[static_cast<size_t>(Rank::Expert)]);
	CHECK(equip(tables, darius, Item{"knights_plate"}, BODY) == EquipCheck::Ok);
	const ItemRow& plate = *tables.item("plate_armour");
	CHECK(
		equipRefusal(tables, pt, darius, Item{plate.id}, BODY, canEquip(tables, darius, plate, BODY)) ==
		"Darius's body is taken"
	);
	CHECK(equipRefusal(tables, pt, darius, Item{plate.id}, BODY, EquipCheck::Ok).empty());
	CHECK(equipRefusal(tables, pt, darius, Item{"bilberry"}, -1, EquipCheck::NotWorn) == "Bilberries cannot be worn");

	CHECK(
		itemText(tables, pt, Item{"knights_plate"}) ==
		"Knight's plate\nArmour 24\nWorn on the body\nNeeds the Plate skill at Expert\n"
		"Value 900 gold"
	);
	CHECK(itemText(tables, pt, Item{"plate_armour"}).find("Needs the Plate skill\n") != std::string::npos); // any rank
	CHECK(itemText(tables, pt, Item{"sword"}).starts_with("Sword\nDamage 3d3\nWorn on the main hand\n"));
	CHECK(itemText(tables, pt, Item{"spear"}).find("two-handed") != std::string::npos);
	CHECK(itemText(tables, pt, Item{"bilberry"}).find("Needs") == std::string::npos);
	CHECK(slotText(Slot::MainHand) == "main hand");
}

TEST_CASE("the starting items: in the grids at the first free cells; an unknown one or no room is an error") {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = defaultParty(pt);
	std::vector<std::string> errors;
	giveStartingItems(tables, pt, TABLES_DIR, MEDIA_DIR, party, errors);
	CHECK(errors.empty());
	const InventoryGrid& darius = party.members[0].inventory;
	for (const char* id : {"sword", "plate_armour", "knights_plate"}) // what the play-tests need
		CHECK_MESSAGE(std::ranges::any_of(darius.items(), [&](const PlacedItem& p) { return p.item.id == id; }), id);
	REQUIRE(darius.at(0, 0) != nullptr);
	CHECK(darius.at(0, 0)->item.id == "sword");

	PartyTables bad = pt;
	bad.defaultParty[1].items = {"no_such_thing"};
	bad.defaultParty[2].items.assign(GRID_WIDTH + 1, "spear"); // 1 x 5: a row of them fills the 9 rows
	Party other = defaultParty(bad);
	errors.clear();
	giveStartingItems(tables, bad, "t", MEDIA_DIR, other, errors);
	REQUIRE(errors.size() == 2);
	CHECK(errors[0].starts_with("t/party_default.tsv:"));
	CHECK(errors[0].find("items: no item 'no_such_thing'") != std::string::npos);
	CHECK(errors[1].find("items: no room for 'spear' in Gintaras's grid") != std::string::npos);

	MapErrors parsed("p.tsv");
	const std::vector<CreationChoice> rows = parseDefaultParty(
		"name\tsex\tclass\tportrait\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\titems\n"
		"A\tmale\twarrior\t5\t1\t1\t1\t1\t1\t1\tsword axe\tsword plate_armour\n",
		parsed
	);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].items == std::vector<std::string>{"sword", "plate_armour"});
	CHECK(rows[0].portrait == 5);
}

TEST_CASE(
	"an unidentified item on the screen: its name, its tooltip, identified by a right-click (plan "
	"unidentified-items)"
) {
	const Tables& tables = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party party = defaultParty(pt);
	std::vector<std::string> errors;
	giveStartingItems(tables, pt, TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	constexpr int EGLE = 3, DARIUS = 0;
	const InventoryGrid& grid = party.members[EGLE].inventory;
	const auto placed = [&](const char* id) {
		const auto it = std::ranges::find(grid.items(), std::string(id), [](const PlacedItem& p) { return p.item.id; });
		REQUIRE(it != grid.items().end());
		return *it;
	};
	const PlacedItem ring = placed("ring_gem");
	CHECK(ring.item == Item{"ring_gem", "of_might", 3, false}); // the play-test's ring
	CHECK(itemText(tables, pt, ring.item).starts_with("Unknown ring\nWorn on the ring\nNot identified:"));
	CHECK(itemText(tables, pt, ring.item).find("Value") == std::string::npos);

	const CharacterScreenLayout l = characterScreen();
	const auto [rx, ry] = cellPoint(l, ring.x, ring.y);
	// Egle's grid shown, but Darius tries it after it went to his pack: he has no skill.
	Party moved = party;
	moved.members[DARIUS].inventory = moved.members[EGLE].inventory;
	CHECK(identifyAt(tables, pt, moved, DARIUS, l, rx, ry) == "Darius has no Identify item skill");
	const PlacedItem potion = placed("potion_might");
	const auto [px, py] = cellPoint(l, potion.x, potion.y);
	CHECK(identifyAt(tables, pt, party, EGLE, l, px, py) == "The Unknown potion needs Identify item 2: Egle has 1");
	CHECK(identifyAt(tables, pt, party, EGLE, l, rx, ry) == "Egle identifies the Gem ring of Might");
	CHECK(identifyAt(tables, pt, party, EGLE, l, rx, ry).empty()); // known now
	const Item& known = placed("ring_gem").item;
	CHECK(known.identified);
	CHECK(itemText(tables, pt, known) == "Gem ring of Might\nMight +3\nWorn on the ring\nValue 180 gold");
	const Rect off = l.page;
	CHECK(identifyAt(tables, pt, party, EGLE, l, off.x + 0.5f, off.y + 0.5f).empty()); // no item there

	// The refusal names it as the screen does: unknown until identified.
	Character& darius = party.members[DARIUS];
	const Item sword{"sword", "of_fire", 0, false};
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
