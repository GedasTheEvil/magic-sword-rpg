// The outbuildings and second house shapes (plan peoples-outbuildings): each takes the place of an older building by a
// swap of its id in a map, so its front, where the map's `door` line lies, stands where the older one has it.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/tables.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/collision_box.h"
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

const CollisionBox& house(const Tables& tables, const char* id) {
	const DecorRow* row = tables.decorRow(id);
	REQUIRE_MESSAGE(row != nullptr, id);
	REQUIRE_MESSAGE(!row->box.boxes.empty(), id);
	return row->box.boxes.front();
}

float front(const CollisionBox& b) { return b.offZ + b.halfZ; }

} // namespace

TEST_CASE("a people's own building stands with its front and door where the one it replaces has them") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::vector<std::pair<const char*, const char*>> swaps = {
		{"stable", "stable_germanic"},
		{"stable", "stable_slavic"},
		{"barn", "barn_germanic"},
		{"granary", "ambar"},
		{"timber_frame_house", "timber_frame_cottage"},
		{"timber_frame_house", "timber_frame_cottage_ochre"},
		{"timber_frame_house", "merchant_house"},
		{"izba", "izba_green"},
		{"izba", "izba_red"},
		{"izba", "izba_long"},
	};
	for (const auto& [old, now] : swaps) {
		CAPTURE(now);
		const CollisionBox &a = house(*tables, old), &b = house(*tables, now);
		CHECK(front(b) == doctest::Approx(front(a)).epsilon(0.001));
		CHECK(b.offX == doctest::Approx(0.0)); // the door in the front's middle
	}
	// A granary has no `door` line: the brick store is the hut without the gallery, inside the old one's box.
	const CollisionBox &a = house(*tables, "granary"), &b = house(*tables, "storehouse_germanic");
	CHECK(front(b) < front(a));
	CHECK(b.offZ - b.halfZ > a.offZ - a.halfZ - 0.05f);
	CHECK(b.halfX < a.halfX);
}
