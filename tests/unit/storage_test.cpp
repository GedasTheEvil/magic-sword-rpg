// The storage chest of the fort's dwelling (plan fort-buildings): its grids on the canvas, a click across and back, a
// drag to a cell or a portrait, back where it was when there is no room or beside both; nothing of an item is lost.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/storage.h"
#include "../../src/world/tables.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> read = loadTables(TABLES_DIR, errors);
		REQUIRE(read);
		return std::move(*read);
	}();
	return t;
}

constexpr ItemCells SMALL{.w = 2, .h = 2};

// The middle of a cell of the grid, row 0 at the top.
std::pair<float, float> middle(const ui::Rect& grid, float cell, int x, int y) {
	return {grid.x + (static_cast<float>(x) + 0.5f) * cell, grid.y + grid.h - (static_cast<float>(y) + 0.5f) * cell};
}

// A party whose second one carries a hardened dagger at 1 1.
Party withDagger() {
	Party p;
	Item dagger{.id = "dagger"};
	dagger.hardened = true;
	REQUIRE(p.members[1].inventory.place(dagger, 1, 1, SMALL));
	return p;
}

StorageAct drag(StorageDrag& d, Party& p, std::pair<float, float> from, std::pair<float, float> to, int face = -1) {
	const StorageLayout l = storageScreen();
	REQUIRE(d.press(l, p, 1, from.first, from.second));
	d.move(to.first, to.second);
	return d.release(l, tables(), p, to.first, to.second, face);
}

} // namespace

TEST_CASE("storage: both grids lie on the canvas, apart, a pack's size") {
	const StorageLayout l = storageScreen();
	CHECK(l.chest.w == doctest::Approx(l.cell * GRID_WIDTH));
	CHECK(l.pack.h == doctest::Approx(l.cell * GRID_HEIGHT));
	CHECK(l.chest.x + l.chest.w < l.pack.x);
	CHECK(l.picture.x >= 0.f);
	CHECK(l.exit.y >= 0.f);
}

TEST_CASE("storage: a click sends a thing across and back, as it was") {
	const StorageLayout l = storageScreen();
	Party p = withDagger();
	StorageDrag d;
	const auto at = middle(l.pack, l.cell, 1, 1);
	CHECK(drag(d, p, at, at).event.kind == ActionEvent::Kind::PutDown);
	CHECK(p.members[1].inventory.items().empty());
	REQUIRE(p.fort.storage.items().size() == 1);
	const PlacedItem in = p.fort.storage.items().front();
	CHECK(in.item.hardened);
	const auto there = middle(l.chest, l.cell, in.x, in.y);
	drag(d, p, there, there);
	CHECK(p.fort.storage.items().empty());
	REQUIRE(p.members[1].inventory.items().size() == 1);
	CHECK(p.members[1].inventory.items().front().item.hardened);
}

TEST_CASE("storage: a drag puts it at a cell, or in another one's pack over their portrait") {
	const StorageLayout l = storageScreen();
	Party p = withDagger();
	StorageDrag d;
	drag(d, p, middle(l.pack, l.cell, 1, 1), middle(l.chest, l.cell, 6, 4));
	REQUIRE(p.fort.storage.items().size() == 1);
	CHECK(p.fort.storage.items().front().x == 6);
	CHECK(p.fort.storage.items().front().y == 4);
	drag(d, p, middle(l.chest, l.cell, 6, 4), {80.f, 5.f}, 3);
	CHECK(p.fort.storage.items().empty());
	CHECK(p.members[3].inventory.items().size() == 1);
}

TEST_CASE("storage: beside both, over another thing, or with the screen closed it goes back where it was") {
	const StorageLayout l = storageScreen();
	Party p = withDagger();
	REQUIRE(p.fort.storage.place(Item{.id = "dagger"}, 6, 4, SMALL));
	StorageDrag d;
	const auto from = middle(l.pack, l.cell, 1, 1);
	const auto home = [&] {
		const std::vector<PlacedItem>& items = p.members[1].inventory.items();
		return items.size() == 1 && items.front().x == 1 && items.front().y == 1 && !d.held();
	};
	drag(d, p, from, {0.1f, 0.1f});
	CHECK(home());
	const StorageAct refused = drag(d, p, from, middle(l.chest, l.cell, 6, 4));
	CHECK(refused.event.kind == ActionEvent::Kind::Refused);
	CHECK(refused.text.starts_with("No room in the chest for the "));
	CHECK(home());
	REQUIRE(d.press(l, p, 1, from.first, from.second));
	CHECK(p.members[1].inventory.items().empty());
	d.putBack(p);
	CHECK(home());
}

TEST_CASE("storage: a full chest refuses a click") {
	const StorageLayout l = storageScreen();
	Party p = withDagger();
	REQUIRE(p.fort.storage.place(Item{.id = "dagger"}, 0, 0, {.w = GRID_WIDTH, .h = GRID_HEIGHT}));
	StorageDrag d;
	const auto at = middle(l.pack, l.cell, 1, 1);
	CHECK(drag(d, p, at, at).event.kind == ActionEvent::Kind::Refused);
	CHECK(p.members[1].inventory.items().size() == 1);
}
