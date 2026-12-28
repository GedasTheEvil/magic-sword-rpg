// Vilkakalnis, the party's own land (plan vilkakalnis-region), on the shipped map: the way up to the fort is walked,
// never jumped; the plots the fort's plans build on; who holds the place; the strangers' clues; the road from Pagirys.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/body.h"
#include "../../src/world/collision.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/go_way.h"
#include "../../src/world/item_row.h"
#include "../../src/world/links.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/walk_grid.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr PlanPoint FORD{166.f, 250.f};
constexpr PlanPoint GATE{402.5f, 192.f};
constexpr PlanPoint TENT{226.f, 308.f}; // kept free for plan fort-steward
constexpr PlanPoint MINE{330.f, 113.5f}; // before the plank door
constexpr PlanPoint CAMP{392.f, 80.f};

struct Land {
	Tables tables;
	Region region;
	std::vector<Obstacle> walls;
};

const Land& vilkakalnis() {
	static const Land land = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "vilkakalnis"), *tables, errors);
		REQUIRE(region);
		std::vector<Obstacle> walls = plotBlocks(*region);
		for (const PlacedDecor& d : region->text.decor)
			if (const DecorRow* row = tables->decorRow(d.id); row->box.solid)
				for (const CollisionBox& b : row->box.boxes)
					walls.push_back({b, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
		return Land{*std::move(tables), *std::move(region), std::move(walls)};
	}();
	return land;
}

bool leads(PlanPoint from, PlanPoint to, float within) {
	GoWay way(WalkGrid(vilkakalnis().region, vilkakalnis().walls));
	return way.find(from, to, within);
}

int howMany(const std::string& keyPrefix) {
	int n = 0;
	for (const PlacedMonster& m : vilkakalnis().region.text.monsters)
		n += m.key.starts_with(keyPrefix) ? m.count : 0;
	return n;
}

} // namespace

TEST_CASE(
	"vilkakalnis-region: with a house on every plot a way leads from the road to the fort, the mine, the camp and the "
	"tent's place"
) {
	const RegionText& text = vilkakalnis().region.text;
	REQUIRE(text.start);
	const PlanPoint start{text.start->x, text.start->z};
	for (const PlanPoint& to : {FORD, GATE, TENT, MINE, CAMP}) {
		CAPTURE(to.x);
		CAPTURE(to.z);
		CHECK(leads(start, to, 1.5f));
	}
	for (const PlacedPlot& p : text.plots) { // 2 m before its front
		CAPTURE(p.id);
		const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f, out = PLOT_METRES / 2.f + 2.f;
		CHECK(leads(start, {p.x + out * std::sin(yaw), p.z + out * std::cos(yaw)}, 1.5f));
	}
	for (const PlacedChest& c : text.chests) {
		CAPTURE(c.id);
		CHECK(leads(start, {c.x, c.z}, 2.f));
	}
}

TEST_CASE(
	"vilkakalnis-region: the fort is climbed by its ramp alone, never steeper than 20 degrees on its middle line"
) {
	const Region& region = vilkakalnis().region;
	GoWay way(WalkGrid(region, vilkakalnis().walls));
	CHECK(region.heightAt(354.f, 184.f) - region.heightAt(231.f, 277.f) > 28.f);
	// The ramp's middle line, as the map's head draws it.
	const PlanPoint line[] = {
		{270.f, 253.f},
		{296.f, 243.f},
		{328.f, 235.f},
		{362.f, 228.f},
		{393.f, 218.f},
		{409.f, 204.f},
		{402.f, 191.f}
	};
	for (std::size_t i = 0; i + 1 < std::size(line); i++) {
		const float length = std::hypot(line[i + 1].x - line[i].x, line[i + 1].z - line[i].z);
		for (float s = 0.f; s + 2.f <= length; s += 1.f) {
			const auto at = [&](float along) {
				const float t = along / length;
				return region.heightAt(
					line[i].x + t * (line[i + 1].x - line[i].x),
					line[i].z + t * (line[i + 1].z - line[i].z)
				);
			};
			CAPTURE(line[i].x + s / length * (line[i + 1].x - line[i].x));
			CHECK(std::atan2(std::abs(at(s + 2.f) - at(s)), 2.f) * 180.f / std::numbers::pi_v<float> < 20.f);
		}
	}
	// The gate walled up, nobody comes to the yard.
	std::vector<Obstacle> shut = vilkakalnis().walls;
	shut.push_back(
		{CollisionBox{14.f, 3.f, 0.f, 0.f, 6.f}, GATE.x, region.heightAt(GATE.x, GATE.z), GATE.z, 53.f, true, true}
	);
	GoWay closed(WalkGrid(region, shut));
	CHECK_FALSE(closed.find({270.f, 253.f}, {384.f, 184.f}, 1.5f));
}

TEST_CASE(
	"vilkakalnis-region: seven plots for any building, four below and three above, the dwelling's in the fort, the "
	"church's by the village"
) {
	const Region& region = vilkakalnis().region;
	int village = 0, fort = 0;
	for (const PlacedPlot& p : region.text.plots) {
		CAPTURE(p.id);
		const bool high = region.heightAt(p.x, p.z) > 35.f;
		CHECK((p.id == "dwelling" || p.id.starts_with("fort_")) == high);
		village += p.id.starts_with("village_") ? 1 : 0;
		fort += p.id.starts_with("fort_") ? 1 : 0;
	}
	CHECK(village == 4);
	CHECK(fort == 3);
	CHECK(std::ranges::count(region.text.plots, "dwelling", &PlacedPlot::id) == 1);
	CHECK(std::ranges::count(region.text.plots, "church", &PlacedPlot::id) == 1);
	CHECK(region.text.plots.size() == 9);
}

TEST_CASE(
	"vilkakalnis-region: every enemy of the village, the fort and the mine has its key; the headman sits in the fort"
) {
	const Land& land = vilkakalnis();
	for (const PlacedMonster& m : land.region.text.monsters) {
		CAPTURE(m.id);
		CAPTURE(m.x);
		if (const MonsterRow* row = land.tables.monster(m.id);
			row->temper == Temper::Hostile && row->family != "wolf") {
			const bool high = land.region.heightAt(m.x, m.z) > 14.f;
			CHECK(m.key.starts_with(high ? "fort_" : m.z < 150.f ? "mine_" : "village_"));
		}
	}
	CHECK(howMany("village_") >= 24);
	CHECK(howMany("fort_") >= 8);
	const auto& all = land.region.text.monsters;
	const auto headman = std::ranges::find(all, "nykstukas_headman", &PlacedMonster::id);
	REQUIRE(headman != all.end());
	CHECK(headman->key == "fort_headman");
	const MonsterRow *chief = land.tables.monster("nykstukas_headman"),
					 *fighter = land.tables.monster("nykstukas_fighter");
	CHECK(chief->hp > fighter->hp);
	CHECK(chief->xp > fighter->xp);
	CHECK(chief->model == fighter->model);
	CHECK(chief->nerve == Nerve::Reckless);
}

TEST_CASE(
	"vilkakalnis-region: the strangers left a buckle by their fire and a scroll in the hoard, no word of who they are"
) {
	const Land& land = vilkakalnis();
	const RegionText& text = land.region.text;
	const auto buckle = std::ranges::find(text.items, "foreign_buckle", &LyingItem::item);
	REQUIRE(buckle != text.items.end());
	const auto fire = std::ranges::find(text.decor, "camp_fire_old", &PlacedDecor::id);
	REQUIRE(fire != text.decor.end());
	CHECK(std::hypot(buckle->x - fire->x, buckle->z - fire->z) < 4.f);
	CHECK(std::ranges::any_of(text.chests, [](const PlacedChest& c) {
		return std::ranges::contains(c.holds, "foreign_scroll");
	}));
	std::ifstream in(Paths::find(CONTENT_DIR "texts", "foreign_scroll.txt"));
	std::string words, line;
	while (std::getline(in, line))
		words += line.starts_with("#") ? "" : line + "\n";
	words += land.tables.item("foreign_buckle")->description + land.tables.item("foreign_scroll")->description;
	CHECK(words.find("unknown tongue") != std::string::npos);
	for (const char* secret : {"devil", "Devil", "Saturn", "south", "worship"}) {
		CAPTURE(secret);
		CHECK(words.find(secret) == std::string::npos);
	}
}

TEST_CASE(
	"vilkakalnis-region: the road from Pagirys, five days, is there once the duke's errand is done, the wood on it "
	"until then"
) {
	std::vector<std::string> errors;
	const std::optional<Region> pagirys = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "pagirys"),
		vilkakalnis().tables,
		errors
	);
	REQUIRE(pagirys);
	const auto to = [](const Region& region, const char* name) {
		const auto& edges = region.text.edges;
		const auto e = std::ranges::find(edges, name, &RegionEdge::region);
		REQUIRE(e != edges.end());
		return *e;
	};
	CHECK(to(*pagirys, "vilkakalnis").needs == "steward_roof"); // plan fort-steward
	CHECK(to(*pagirys, "vilkakalnis").days == 5);
	CHECK(to(vilkakalnis().region, "pagirys").needs.empty());
	CHECK(to(vilkakalnis().region, "pagirys").days == 5);
	const auto onTheRoad = [&](bool done) { // trees within 1.5 m of its last, straight stretch
		RegionText text = pagirys->text;
		stageRegion(text, vilkakalnis().tables, {}, {.day = 1, .done = [done](const std::string&) { return done; }});
		return std::ranges::count_if(text.decor, [](const PlacedDecor& d) {
			return d.id.starts_with("tree_") && d.x > 474.f && std::abs(d.z - 250.f) < 1.5f;
		});
	};
	CHECK(onTheRoad(false) >= 3);
	CHECK(onTheRoad(true) == 0);
}

// Plan vilkakalnis-floating-ruins: a model stands at the height of the ground at its middle, so on a slope its low end
// hangs in the air. No ruin's ground falls away further than the model reaches down (tools/blender/models/ruins.py:
// DEEP, and the sill stones' depth).
TEST_CASE("no burnt ruin of Vilkakalnis hangs in the air") {
	struct Foot {
		const char* id;
		float left, right, depth, reach; // the model's ends along its front, from its middle
	};
	constexpr Foot FEET[] = {
		{"hall_ruin", -8.f, 8.f, 8.f, 0.22f},
		{"house_ruin", -3.5f, 3.5f, 5.f, 0.22f},
		{"house_ruin_low", -3.2f, 3.2f, 4.8f, 0.22f},
		{"palisade_burnt", -3.f, 3.f, 0.f, 0.5f},
		{"palisade_burnt_low", -3.f, 3.f, 0.f, 0.5f},
		{"gate_burnt", -4.5f, 3.1f, 6.f, 0.22f}, // with its fallen leaf and lintel
	};
	const Region& region = vilkakalnis().region;
	int ruins = 0;
	for (const PlacedDecor& d : region.text.decor) {
		const auto* foot = std::ranges::find_if(FEET, [&](const Foot& f) { return d.id == f.id; });
		if (foot == std::end(FEET))
			continue;
		ruins++;
		const float yaw = d.yawDeg * std::numbers::pi_v<float> / 180.f;
		const float middle = region.heightAt(d.x, d.z);
		for (int i = -4; i <= 4; i++)
			for (int j = -4; j <= 4; j++) {
				const float a = std::lerp(foot->left, foot->right, static_cast<float>(i + 4) / 8.f);
				const float b = static_cast<float>(j) / 8.f * foot->depth;
				const float x = d.x + (a * std::cos(yaw)) + (b * std::sin(yaw));
				const float z = d.z - (a * std::sin(yaw)) + (b * std::cos(yaw));
				INFO(d.id << " at " << d.x << " " << d.z);
				CHECK(middle - region.heightAt(x, z) <= foot->reach);
			}
	}
	CHECK(ruins > 40);
}

TEST_CASE(
	"village-horde: 17 nykstukai hold the village, in groups out of each other's sight; the added ones go for good"
) {
	const Land& land = vilkakalnis();
	const RegionText& text = land.region.text;
	std::vector<const PlacedMonster*> horde;
	int count = 0, gated = 0;
	for (const PlacedMonster& m : text.monsters)
		if (m.id.starts_with("nykstukas") && m.key.starts_with("village_")) {
			horde.push_back(&m);
			count += m.count;
			const auto gate = text.gates.find(m.line);
			gated += gate != text.gates.end() && gate->second.until == "fort_village" ? m.count : 0;
		}
	CHECK(count == 17);
	CHECK(gated == 14); // a party that had cleared the three of before does not find new ones
	for (const PlacedMonster* a : horde)
		for (const PlacedMonster* b : horde) {
			CAPTURE(a->key);
			CAPTURE(b->key);
			const float apart = std::hypot(a->x - b->x, a->z - b->z);
			CHECK((apart < 6.f || apart > 20.f)); // one group, or farther than a digger sees
		}
}

TEST_CASE("village-horde: the mine's door says the map's title") {
	CHECK(mapTitle(std::string("content/maps/dungeons/vilkakalnis-mine")) == "The old mine");
}
