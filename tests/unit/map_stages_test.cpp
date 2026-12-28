// Map content that follows the story (plan map-stages): the plots' states by the day, the quests' lines, the keys kept,
// the table and the map checks. Saves: save_game_test.cpp.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/links.h"
#include "../../src/world/map_check.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/monsters.h"
#include "../../src/world/people_row.h"
#include "../../src/world/plot_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables loaded = [] {
		std::vector<std::string> errors;
		const std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		REQUIRE(t);
		return *t;
	}();
	return loaded;
}

const std::string HEAD = "region r\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\n";

RegionText textOf(const std::string& lines) {
	MapErrors errors("r");
	RegionText text = parseRegionText(HEAD + lines, errors);
	REQUIRE(errors.empty());
	return text;
}

std::string errorsOf(const std::string& lines) {
	MapErrors errors("r");
	parseRegionText(HEAD + lines, errors);
	std::string all;
	for (const std::string& e : errors.all())
		all += e + "\n";
	return all;
}

// A flat region of 40 x 40 cells (80 m), its ground at `height` but for the cell row 20 at `ridge`.
Region flat(const std::string& lines, int height = 5, int ridge = 5) {
	Region region;
	region.text = textOf(lines);
	std::vector<std::uint16_t> heights(1600, static_cast<std::uint16_t>(height));
	std::fill_n(heights.begin() + 800, 40, static_cast<std::uint16_t>(ridge));
	MapErrors errors("r");
	buildRegion(region, heights, 40, 40, std::vector<std::uint8_t>(1600, 0), 40, 40, errors);
	REQUIRE(errors.empty());
	return region;
}

std::string plotErrors(const Region& region) {
	MapErrors errors("r");
	checkPlots(region, tables(), errors);
	std::string all;
	for (const std::string& e : errors.all())
		all += e + "\n";
	return all;
}

bool has(const std::string& all, const std::string& part) { return all.find(part) != std::string::npos; }

const std::string PLOTS = "plot a 20 20 yaw 0\nplot b 50 20 yaw 90\nplot inn 20 50 yaw 0 fixed tavern\n";

std::vector<std::string> decorOf(const RegionText& text) {
	std::vector<std::string> ids;
	for (const PlacedDecor& d : text.decor)
		ids.push_back(d.id);
	return ids;
}

StageTime on(int day, std::string quest = "") {
	return {day, [quest = std::move(quest)](const std::string& q) { return q == quest; }};
}

} // namespace

TEST_CASE("map-stages: region.map's plot lines and the quests of a line") {
	const RegionText text = textOf(
		PLOTS + "decor cart 5 5 yaw 20 until q1\nmonster rat 6 6 from q1 until q2 count 2\n"
	);
	REQUIRE(text.plots.size() == 3);
	CHECK(text.plots[1].id == "b");
	CHECK(text.plots[1].yawDeg == 90.f);
	CHECK(text.plots[2].fixed == "tavern");
	CHECK(text.decor[0].yawDeg == 20.f);
	CHECK(text.monsters[0].count == 2);
	REQUIRE(text.gates.size() == 2);
	CHECK(text.gates.at(text.decor[0].line).until == "q1");
	CHECK(text.gates.at(text.monsters[0].line).from == "q1");
	CHECK(text.gates.at(text.monsters[0].line).until == "q2");
	CHECK(has(errorsOf("plot a 1 1 yaw 0\nplot a 9 9 yaw 0\n"), "plot a again (first on line 5)"));
	CHECK(has(errorsOf("decor cart 5 5 until\n"), "until needs one quest"));
	CHECK(has(errorsOf("decor cart 5 5 from q1 from q2\n"), "from needs one quest"));
	CHECK_FALSE(errorsOf("item bell 5 5 from q1\n").empty()); // only what stands or walks
}

TEST_CASE("map-stages: a plot is a ruin, a scaffold until its day, then a building; it burns and is built again") {
	const RegionText text = textOf(PLOTS);
	PlotWorks works;
	CHECK(plotState({}, 100) == PlotState::Ruin);
	const int days = tables().plotBuilding("smith")->days;
	CHECK(orderBuilding(text, tables(), works, "a", "smith", "vaidotas", 3) == PlotCheck::Ok);
	CHECK(plotState(works["a"], 3) == PlotState::Scaffold);
	CHECK(plotState(works["a"], 3 + days - 1) == PlotState::Scaffold);
	CHECK(plotState(works["a"], 3 + days) == PlotState::Built);
	CHECK(craftsmanOf(works, "smith") == "vaidotas");
	CHECK(craftsmanOf(works, "tavern").empty());
	CHECK_FALSE(burnPlot(tables(), works, "a", 4)); // not a scaffold
	CHECK_FALSE(burnPlot(tables(), works, "b", 4)); // not a ruin
	CHECK(burnPlot(tables(), works, "a", 50));
	CHECK(plotState(works["a"], 50) == PlotState::Burnt);
	CHECK(plotState(works["a"], 500) == PlotState::Burnt);
	CHECK(orderBuilding(text, tables(), works, "a", "smith", "", 60) == PlotCheck::Ok);
	CHECK(plotState(works["a"], 60) == PlotState::Scaffold);
}

TEST_CASE("map-stages: which building a plot takes") {
	const RegionText text = textOf(PLOTS);
	PlotWorks works;
	const auto can = [&](const char* plot, const char* building) {
		return canOrder(text, tables(), works, plot, building, 1);
	};
	CHECK(can("a", "smith") == PlotCheck::Ok);
	CHECK(can("x", "smith") == PlotCheck::NoPlot);
	CHECK(can("a", "castle") == PlotCheck::NoBuilding);
	CHECK(can("inn", "smith") == PlotCheck::Fixed);
	CHECK(can("a", "tavern") == PlotCheck::Fixed); // it has its own
	CHECK(can("inn", "tavern") == PlotCheck::Ok);
	works["a"] = {"smith", "", 5, false};
	CHECK(can("a", "smith") == PlotCheck::Taken);
	CHECK(can("b", "smith") == PlotCheck::Elsewhere);
	works["a"].burnt = true;
	CHECK(can("b", "smith") == PlotCheck::Elsewhere);
	CHECK(can("a", "smith") == PlotCheck::Ok);
}

TEST_CASE("map-stages: the region as it stands: a model a plot, the built one's door before its front") {
	RegionText text = textOf(PLOTS);
	const PlotWorks works = {{"a", {"smith", "", 1, false}}, {"b", {"tavern", "", 9, false}}};
	RegionText now = text;
	stageRegion(now, tables(), works, on(2));
	CHECK(decorOf(now) == std::vector<std::string>{"smithy", PLOT_SCAFFOLD, PLOT_RUIN});
	REQUIRE(now.doors.size() == 1);
	CHECK(now.doors[0].screen == "smith");
	CHECK(now.doors[0].x == doctest::Approx(20.f));
	CHECK(now.doors[0].z == doctest::Approx(22.75f)); // the front is south at yaw 0
	CHECK(std::remainder(now.doors[0].yawDeg - 180.f, 360.f) == doctest::Approx(0.f)); // out of it: south
	now = text;
	stageRegion(now, tables(), works, on(9));
	REQUIRE(now.doors.size() == 2); // yaw 90 turns the south front to the east
	CHECK(now.doors[1].x == doctest::Approx(53.5f));
	CHECK(now.doors[1].z == doctest::Approx(20.f));
	now = text;
	stageRegion(now, tables(), {{"a", {"smith", "", 1, true}}, {"b", {"gone", "", 1, false}}}, on(9));
	CHECK(decorOf(now) == std::vector<std::string>{PLOT_BURNT, PLOT_RUIN, PLOT_RUIN}); // a row gone since: a ruin
	CHECK(now.doors.empty());
}

TEST_CASE("map-stages: a quest's lines come and go, and the others keep their keys") {
	const RegionText text = textOf(
		"monster rat 5 5 until q\nmonster rat 9 9\nmonster rat 12 12 from q\nmonster rat 15 15 id big\ndecor cart 1 1 "
		"from q\n"
		"door 7 7 screen smith until q\n"
	);
	RegionText before = text, after = text;
	stageRegion(before, tables(), {}, on(1));
	stageRegion(after, tables(), {}, on(1, "q"));
	REQUIRE(before.monsters.size() == 3);
	CHECK(before.monsters[0].key == "rat:1");
	CHECK(before.monsters[1].key == "rat:2");
	CHECK(before.monsters[2].key == "big");
	CHECK(before.decor.empty());
	CHECK(before.doors.size() == 1);
	REQUIRE(after.monsters.size() == 3);
	CHECK(after.monsters[0].key == "rat:2"); // the same rat: a save's kills still name it
	CHECK(after.monsters[1].key == "rat:3");
	CHECK(after.decor.size() == 1);
	CHECK(after.doors.empty());
}

TEST_CASE("map-stages: the mark changes with what would stand, and only then") {
	const RegionText text = textOf(PLOTS + "decor cart 5 5 until q\n");
	const PlotWorks works = {{"a", {"smith", "", 4, false}}};
	const std::string first = stageMark(text, works, on(1));
	CHECK(stageMark(text, works, on(3)) == first);
	CHECK(stageMark(text, works, on(4)) != first);
	CHECK(stageMark(text, works, on(1, "q")) != first);
	CHECK(stageMark(text, {}, on(1)) != first);
	RegionText staged = text;
	stageRegion(staged, tables(), works, on(1));
	CHECK(stageMark(staged, works, on(1)) == first);
}

TEST_CASE("map-stages: plot_buildings.tsv: its rows' models stay on the plot, the way to the door free") {
	const auto errorsWith = [](std::string row) {
		MapErrors errors("t");
		const std::vector<PlotBuildingRow> rows = parsePlotBuildings(
			"building\tbuilt\tburnt\tdays\tdoor\tscaffold\n" + row + "\n",
			errors
		);
		checkPlotBuildings(rows, tables(), errors);
		std::string all;
		for (const std::string& e : errors.all())
			all += e + "\n";
		return all;
	};
	CHECK(errorsWith("smith\tsmithy\t\t7\t2.75").empty());
	CHECK(has(errorsWith("nowhere\tsmithy\t\t7\t2.75"), "'nowhere' is not in buildings.tsv"));
	CHECK(has(errorsWith("smith\tno_house\t\t7\t2.75"), "'no_house' is not in decor.tsv"));
	CHECK(has(errorsWith("smith\tduke_hall\t\t7\t4"), "off the plot"));
	CHECK(has(errorsWith("tavern\ttavern\t\t7\t1"), "shuts the way"));
	CHECK(has(errorsWith("smith\tsmithy\t\t7\t9"), "door: over 0"));
	CHECK(has(errorsWith("smith\tsmithy\t\t7\t2.75\nsmith\tsmithy\t\t7\t2.75"), "'smith' again"));
	CHECK_FALSE(errorsWith("smith\tsmithy\t\t0\t2.75").empty());
	CHECK(errorsWith("smith\tsmithy\tnever\t7\t2.75\tfort_church_scaffold").empty()); // plan fort-church
	CHECK(has(errorsWith("smith\tsmithy\tnever\t7\t2.75\tno_poles"), "'no_poles' is not in decor.tsv"));
}

TEST_CASE("map-stages: the map's plots: level, dry, on the region, nothing else on them") {
	CHECK(plotErrors(flat(PLOTS)).empty());
	CHECK(has(plotErrors(flat("plot a 20 40 yaw 0\n", 5, 7)), "its ground rises 2.00 m"));
	CHECK(has(plotErrors(flat("water 6\nplot a 20 20 yaw 0\n")), "partly under water"));
	CHECK(has(plotErrors(flat("plot a 3 20 yaw 0\n")), "partly off the region"));
	CHECK(has(plotErrors(flat("plot a 20 20 yaw 0\nplot b 30 20 yaw 0\n")), "plot b lies on plot a"));
	CHECK(has(plotErrors(flat("plot a 20 20 yaw 0\ndecor cart 24 24\n")), "decor on plot a"));
	CHECK(has(plotErrors(flat("plot a 20 20 yaw 0 fixed castle\n")), "'castle' is not in plot_buildings.tsv"));
}

TEST_CASE("map-stages: the checker's full map finds a plot walled in by its neighbours") {
	// The front of plot a looks at plot b's back, half a metre off: with ruins there is a way, with houses none.
	const auto reports = [](const std::string& lines) {
		CheckedMap map;
		map.dir = "maps/r";
		map.tables = &tables();
		map.region = flat("start 70 70\n" + lines);
		map.obstacles = plotBlocks(*map.region);
		fillPlots(map.region->text, tables());
		std::string all;
		for (const std::string& e : checkMap(map, [](const std::string&) { return nullptr; }).errors)
			all += e + "\n";
		return all;
	};
	CHECK_FALSE(has(reports("plot a 20 20 yaw 0\nplot b 20 45 yaw 0\n"), "out of reach"));
	CHECK(
		has(reports(
				"plot a 20 20 yaw 0\nplot b 20 33.5 yaw 0\nplot c 6.6 33 yaw 0\nplot d 33.4 33 yaw 0\nplot e 6.6 19.6 "
				"yaw 0\n"
				"plot f 33.4 19.6 yaw 0\n"
			),
			"out of reach")
	);
}
