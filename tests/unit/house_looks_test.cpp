// The looks of the houses (plan house-looks): every look stands in its model's place, and over the shipped maps each
// people's houses are 40 % new and painted, 20 % new and plain, 20 % old and plain, 20 % old and faded; next
// neighbours are no twins; a granary, barn or stable is of its house's age (tools/map/house_looks.py).

#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

enum Look : std::size_t { NewPainted, NewPlain, OldPlain, OldFaded };

struct House {
	std::string people, id;
	Look look = NewPlain;
	float x = 0.f, z = 0.f;
};

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
		REQUIRE(loaded);
		return *loaded;
	}();
	return t;
}

// By the row's model and what its id adds to it.
std::optional<House> houseOf(const PlacedDecor& d) {
	const DecorRow* row = tables().decorRow(d.id);
	REQUIRE(row != nullptr);
	const std::string& m = row->model;
	const std::string people = m.starts_with("log_house") || m == "tavern" || m == "smithy" ? "baltic"
							   : m.starts_with("izba")										? "slavic"
							   : m.starts_with("timber_frame") || m == "merchant_house"		? "germanic"
																							: "";
	if (people.empty())
		return std::nullopt;
	const std::string more = d.id.substr(m.size());
	Look look = NewPlain;
	if (more.starts_with("_old"))
		look = more == "_old" ? OldPlain : OldFaded;
	else if (people == "baltic")
		look = more.empty() ? OldPlain : more == "_new" ? NewPlain : NewPainted;
	else if (people == "slavic")
		look = more == "_new" ? NewPlain : NewPainted;
	else
		look = more.empty() ? NewPlain : NewPainted;
	return House{people, d.id, look, d.x, d.z};
}

float apart(const House& a, float x, float z) { return std::hypot(a.x - x, a.z - z); }

struct Town {
	std::string name;
	std::vector<House> houses;
	std::vector<PlacedDecor> outbuildings;
};

const std::vector<Town>& towns() {
	static const std::vector<Town> all = [] {
		std::vector<Town> out;
		std::vector<std::string> errors;
		for (const char* name : {"pagirys", "kernave", "medvegalis", "belozersk", "ritterburg"}) {
			const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), tables(), errors);
			REQUIRE(region);
			Town t{name, {}, {}};
			for (const PlacedDecor& d : region->text.decor) {
				const std::string& m = tables().decorRow(d.id)->model;
				if (const std::optional<House> h = houseOf(d))
					t.houses.push_back(*h);
				else if (m == "granary" || m == "barn" || m == "stable" || m == "ambar" || m == "stable_slavic")
					t.outbuildings.push_back(d);
			}
			out.push_back(std::move(t));
		}
		return out;
	}();
	return all;
}

} // namespace

TEST_CASE("house-looks: a look has its model's box, windows and name, and a picture of its own") {
	int looks = 0;
	for (const DecorRow& row : tables().decor) {
		if (row.texture == row.model || !(row.id.contains("_new") || row.id.contains("_old")))
			continue;
		CAPTURE(row.id);
		looks++;
		const DecorRow* model = tables().decorRow(row.model);
		REQUIRE(model != nullptr);
		CHECK(row.id == row.texture);
		CHECK(row.name == model->name);
		CHECK(row.windows == model->windows);
		CHECK(row.fire == model->fire);
		REQUIRE(row.box.boxes.size() == model->box.boxes.size());
		for (std::size_t i = 0; i < row.box.boxes.size(); i++) {
			const CollisionBox &a = row.box.boxes[i], &b = model->box.boxes[i];
			CHECK(
				std::array{a.offX, a.offZ, a.halfX, a.halfZ, a.height} ==
				std::array{b.offX, b.offZ, b.halfX, b.halfZ, b.height}
			);
		}
		CHECK(std::filesystem::exists(Paths::find(MEDIA_DIR "textures/decor", row.texture + ".png")));
	}
	CHECK(looks == 34);
}

TEST_CASE("house-looks: the shares of the four looks hold for every people, and every town has new and old") {
	std::map<std::string, std::array<int, 4>> count;
	for (const Town& t : towns()) {
		CAPTURE(t.name);
		std::array<int, 4> here{};
		for (const House& h : t.houses) {
			count[h.people][h.look]++;
			here[h.look]++;
		}
		for (const int n : here)
			CHECK(n > 0);
	}
	CHECK(count.size() == 3);
	for (const auto& [people, n] : count) {
		CAPTURE(people);
		const auto all = static_cast<float>(n[0] + n[1] + n[2] + n[3]);
		const std::array<float, 4> shares = {0.4f, 0.2f, 0.2f, 0.2f};
		for (std::size_t look = 0; look < 4; look++)
			CHECK(std::abs(static_cast<float>(n[look]) / all - shares[look]) < 0.05f);
	}
}

TEST_CASE("house-looks: next neighbours are no twins; a granary, barn or stable has its house's age") {
	for (const Town& t : towns()) {
		CAPTURE(t.name);
		for (const House& a : t.houses) {
			const auto next = std::ranges::min_element(t.houses, {}, [&a](const House& b) {
				return &a == &b ? 1e9f : apart(a, b.x, b.z);
			});
			CAPTURE(a.x);
			CAPTURE(a.z);
			if (apart(a, next->x, next->z) < 26.f)
				CHECK(a.id != next->id);
		}
		for (const PlacedDecor& d : t.outbuildings) {
			CAPTURE(d.x);
			CAPTURE(d.z);
			const bool slavic = d.id.starts_with("ambar") || d.id.starts_with("stable_slavic");
			const bool old = slavic ? d.id.ends_with("_old") : !d.id.ends_with("_new");
			const auto house = std::ranges::min_element(t.houses, {}, [&](const House& h) {
				return (h.people == "slavic") == slavic && h.people != "germanic" ? apart(h, d.x, d.z) : 1e9f;
			});
			CHECK(old == (house->look == OldPlain || house->look == OldFaded));
		}
	}
}
