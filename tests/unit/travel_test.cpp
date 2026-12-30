// Journeys between regions (plan coach, design.md Links): the food on foot, a party short of it weak, never refused;
// a stable's coach for gold, with no food; its tile, its cell in buildings.tsv, its arrival at the other stable's door.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/travel.h"
#include "../../src/world/calendar.h"
#include "../../src/world/map_check.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

void set(Character& c, Condition condition) { c.conditions.set(static_cast<size_t>(condition)); }
bool weak(const Character& c) { return c.conditions.test(static_cast<size_t>(Condition::Weak)); }

Trip onFoot(int days) {
	Trip trip;
	trip.map = "there";
	trip.side = Side::South;
	trip.days = days;
	return trip;
}

const CoachRoute RIDE = {"there", "stable_there", 1, 30};

const std::string BUILDINGS_HEAD = "id\tname\tpicture\tcoach\n";

std::vector<std::string> buildingErrors(const std::string& rows) {
	MapErrors errors("b");
	(void)parseBuildings(BUILDINGS_HEAD + rows, errors);
	return errors.all();
}

} // namespace

TEST_CASE("coach: a day on foot eats 1 food; the days pass on the clock") {
	Party p;
	p.food = 7;
	CHECK(travelQuestion(p, "Kernavė", 5) == "Travel to Kernavė? It takes 5 days and 5 food.");
	CHECK(travelQuestion(p, "Test north", 1) == "Travel to Test north? It takes 1 day and 1 food.");
	GameTime time;
	const int day = time.day();
	CHECK(makeJourney(p, time, onFoot(5)) == "5 days on the road");
	CHECK(time.day() == day + 5);
	CHECK(p.food == 2);
	CHECK(std::ranges::none_of(p.members, weak));
}

TEST_CASE("food-as-days: 7 food on a road of 7 days arrives with none, nobody weak; 6 is short, the dead or not") {
	for (const bool dead : {false, true}) {
		CAPTURE(dead);
		Party p;
		if (dead)
			set(p.members[3], Condition::Dead);
		GameTime time;
		p.food = 7;
		CHECK(makeJourney(p, time, onFoot(7)) == "7 days on the road");
		CHECK(p.food == 0);
		CHECK(std::ranges::none_of(p.members, weak));

		p.food = 6;
		CHECK(
			travelQuestion(p, "Kernavė", 7) ==
			"Travel to Kernavė? It takes 7 days and 7 food. You have 6: the party will arrive weak."
		);
		CHECK(makeJourney(p, time, onFoot(7)) == "7 days on the road, the food ran out: the party is weak");
		CHECK(p.food == 0);
		CHECK(weak(p.members[0]));
		CHECK(weak(p.members[2]));
		CHECK(weak(p.members[3]) != dead);
		CHECK(p.members[0].conditionSince[static_cast<size_t>(Condition::Weak)] == doctest::Approx(time.minutes));
	}
}

TEST_CASE("coach: a door or a wake is no journey: nothing eaten, no time") {
	Party p;
	p.food = 0;
	GameTime time;
	const double before = time.minutes;
	CHECK(makeJourney(p, time, Trip{.map = "cave"}).empty());
	CHECK(time.minutes == doctest::Approx(before));
	CHECK(std::ranges::none_of(p.members, weak));
}

TEST_CASE("coach: a ride takes its days and its gold, no food, even from a party with none") {
	Party p;
	p.gold = 50;
	p.food = 0;
	GameTime time;
	const int day = time.day();
	const Trip ride = coachTrip(RIDE);
	CHECK(ride.byCoach());
	CHECK(ride.map == "there");
	CHECK(makeJourney(p, time, ride) == "1 day by coach");
	CHECK(time.day() == day + 1);
	CHECK(p.gold == 20);
	CHECK(p.food == 0);
	CHECK(std::ranges::none_of(p.members, weak));
}

TEST_CASE("coach: the tile says the days and the fare; a purse too short greys it, the fare red") {
	Party p;
	p.gold = 30;
	const TalkOption open = coachOption(RIDE, "Kernavė", p);
	CHECK(open.title == "Coach to Kernavė: 1 day, 30 gold");
	CHECK(open.enabled);
	CHECK(open.icon == TalkOption::Icon::Coin);
	CHECK(open.redFrom == std::string::npos);
	p.gold = 29;
	const TalkOption shut = coachOption(RIDE, "Kernavė", p);
	CHECK_FALSE(shut.enabled);
	CHECK(shut.icon == TalkOption::Icon::Coin);
	CHECK(shut.title.substr(shut.redFrom) == "30 gold");
}

TEST_CASE("coach: a buildings.tsv coach cell: one route, several, and its errors") {
	MapErrors errors("b");
	const std::vector<BuildingRow> rows = parseBuildings(
		BUILDINGS_HEAD + "a\tA\tt\tnorth b 1 30 1357; south c 2 45 246\nb\tB\tt\nc\tC\tt\t\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 3);
	REQUIRE(rows[0].coaches.size() == 2);
	CHECK(rows[0].coaches[0].region == "north");
	CHECK(rows[0].coaches[1].stable == "c");
	CHECK(rows[0].coaches[1].days == 2);
	CHECK(rows[0].coaches[1].gold == 45);
	CHECK(rows[1].coaches.empty());
	CHECK(rows[0].coaches[0].runsOn(0)); // plan coach-schedules: 1, First Day
	CHECK_FALSE(rows[0].coaches[0].runsOn(1));
	CHECK(rows[0].coaches[1].runsOn(1));

	for (const char* cell :
		 {"north a 1",
		  "north a 0 30 1",
		  "north a 1 -5 1",
		  "north a 1 30 1 more",
		  "north a 1 30 1 needs",
		  "north a 1 30 1 needs q r",
		  "north a one 30 1",
		  "north a 1 30", // plan coach-schedules: no days, a day 0 or 8, a day twice
		  "north a 1 30 needs q",
		  "north a 1 30 0",
		  "north a 1 30 18",
		  "north a 1 30 131",
		  "north a 1 30 daily"}) {
		CAPTURE(cell);
		const std::vector<std::string> found = buildingErrors(std::string("a\tA\tt\t") + cell + "\n");
		REQUIRE(found.size() == 1);
		CHECK(found[0].find("REGION STABLE DAYS GOLD WEEKDAYS") != std::string::npos);
	}
	const std::vector<std::string> shared = buildingErrors("a\tA\tt\tnorth a 1 30 13; south a 1 30 34\n");
	REQUIRE(shared.size() == 1);
	CHECK(shared[0].find("shares a weekday") != std::string::npos);
	const std::vector<BuildingRow> locked = parseBuildings(
		BUILDINGS_HEAD + "a\tA\tt\tnorth a 1 30 1 needs q\n",
		errors
	);
	REQUIRE(locked.size() == 1);
	CHECK(locked[0].coaches[0].needs == "q"); // plan travel-locks
	const std::vector<std::string> unknown = buildingErrors("a\tA\tt\tnorth nowhere 1 30 1\n");
	REQUIRE(unknown.size() == 1);
	CHECK(unknown[0] == "b:2: coach: unknown building 'nowhere'");
}

TEST_CASE("coach-schedules: a stable's one ride of each weekday, Medvėgalis' none on the first") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const auto rides = [&](const char* id) {
		const BuildingRow* stable = tables->building(id);
		REQUIRE(stable != nullptr);
		std::vector<std::string> to;
		for (int day = 0; day < WEEKDAYS; day++) {
			const CoachRoute* c = coachOn(stable->coaches, day);
			to.emplace_back(c != nullptr ? c->region : "-");
		}
		return to;
	};
	using Week = std::vector<std::string>;
	CHECK(
		rides("kernave_stable") ==
		Week{"pagirys", "medvegalis", "ritterburg", "medvegalis", "pagirys", "ritterburg", "belozersk"}
	);
	CHECK(
		rides("laumkiemis_stable") ==
		Week{"kernave", "vilkakalnis", "kernave", "vilkakalnis", "kernave", "vilkakalnis", "kernave"}
	); // plan fort-buildings
	const std::vector<CoachRoute>& yard = tables->building("laumkiemis_stable")->coaches; // plan coach-schedules-none
	const QuestDone none = [](const std::string&) { return false; };
	const QuestDone stable = [](const std::string& quest) { return quest == "fort_stable"; };
	CHECK(openCoachOn(yard, 1, none) == nullptr); // the fort has no stable yet: no coach on a Second Day
	REQUIRE(openCoachOn(yard, 1, stable) != nullptr);
	CHECK(openCoachOn(yard, 1, stable)->region == "vilkakalnis");
	REQUIRE(openCoachOn(yard, 2, none) != nullptr);
	CHECK(openCoachOn(yard, 2, none)->region == "kernave");
	CHECK(rides("fort_stable") == Week{"-", "pagirys", "-", "pagirys", "-", "pagirys", "-"});
	CHECK(rides("ritterburg_stable") == Week{"-", "kernave", "-", "kernave", "-", "kernave", "-"}); // plan order-town
	CHECK(rides("medvegalis_stable") == Week{"-", "kernave", "-", "kernave", "-", "kernave", "kernave"});
	CHECK(rides("belozersk_stable") == Week{"-", "kernave", "-", "kernave", "-", "kernave", "-"}); // Sunday off
}

TEST_CASE(
	"coach: the shipped stables ride to each other's doors, their own days and fares (coach-medvegalis); the checker "
	"wants the way back"
) {
	std::vector<std::string> errors;
	std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const auto load = [&](const std::string& name) {
		CheckedMap map;
		map.dir = Paths::findDir(CONTENT_DIR "maps", name);
		map.region = loadRegion(map.dir, *tables, errors);
		REQUIRE(map.region);
		return map;
	};
	const CheckedMap pagirys = load("pagirys"), kernave = load("kernave"), medvegalis = load("medvegalis"),
					 ritterburg = load("ritterburg"), belozersk = load("belozersk"), vilkakalnis = load("vilkakalnis");
	const FindMap find = [&](const std::string& name) {
		return name == "pagirys"	   ? &pagirys
			   : name == "kernave"	   ? &kernave
			   : name == "medvegalis"  ? &medvegalis
			   : name == "ritterburg"  ? &ritterburg
			   : name == "belozersk"   ? &belozersk
			   : name == "vilkakalnis" ? &vilkakalnis
									   : nullptr;
	};

	const auto ride = [&](const char* from, size_t route, size_t routes, const CheckedMap& to, int days, int fare) {
		const BuildingRow* stable = tables->building(from);
		REQUIRE(stable != nullptr);
		REQUIRE(stable->coaches.size() == routes);
		const Trip trip = coachTrip(stable->coaches[route]);
		CHECK(trip.days == days);
		CHECK(trip.fare == fare);
		CHECK(trip.map == mapName(to.dir));
		std::string error;
		const std::optional<ArrivalSpot> spot = arrivalIn(*to.region, trip, error);
		CHECK(error.empty());
		REQUIRE(spot);
		// In front of the stable's door, looking away from it: the way back is behind the party.
		Body body;
		body.x = spot->x;
		body.z = spot->z;
		body.feet = spot->feet;
		const int door = doorInReach(doorSpots(*to.region), body, spot->yawDeg + 180.f);
		REQUIRE(door >= 0);
		CHECK(to.region->text.doors[static_cast<size_t>(door)].screen == trip.stable);
	};
	ride("laumkiemis_stable", 0, 2, kernave, 1, 30);
	ride("kernave_stable", 0, 4, pagirys, 1, 20);
	ride("kernave_stable", 1, 4, medvegalis, 2, 40);
	ride("kernave_stable", 2, 4, ritterburg, 2, 40);
	ride("ritterburg_stable", 0, 1, kernave, 2, 40);
	ride("kernave_stable", 3, 4, belozersk, 2, 40);
	ride("belozersk_stable", 0, 1, kernave, 2, 40);
	ride("medvegalis_stable", 0, 1, kernave, 2, 40);

	// The fort's stable (plan fort-buildings): to its door while it stands, to the region's start when it does not.
	CheckedMap built = load("vilkakalnis");
	const PlotWorks works{
		{"village_east", {.building = "fort_stable", .craftsman = {}, .readyDay = 1, .burnt = false}}
	};
	stageRegion(built.region->text, *tables, works, {.day = 2, .done = {}});
	ride("laumkiemis_stable", 1, 2, built, 3, 60);
	ride("fort_stable", 0, 1, pagirys, 3, 60);
	std::string noStable;
	const std::optional<ArrivalSpot> start = arrivalIn(
		*vilkakalnis.region,
		coachTrip(tables->building("laumkiemis_stable")->coaches[1]),
		noStable
	);
	CHECK(noStable.empty());
	REQUIRE(start);
	CHECK(start->x == vilkakalnis.region->text.start->x);

	checkCoaches(vilkakalnis, *tables, find, errors);
	checkCoaches(pagirys, *tables, find, errors);
	checkCoaches(kernave, *tables, find, errors);
	checkCoaches(medvegalis, *tables, find, errors);
	checkCoaches(ritterburg, *tables, find, errors);
	checkCoaches(belozersk, *tables, find, errors);
	CHECK(errors.empty());

	// A Slavic or Germanic town's coaches rest on the seventh day (plan slavic-town).
	const auto sunday = std::ranges::find(tables->buildings, std::string("belozersk_stable"), &BuildingRow::id);
	const std::uint8_t days = sunday->coaches[0].weekdays;
	sunday->coaches[0].weekdays = 1U << 6U;
	checkCoaches(belozersk, *tables, find, errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("on the seventh day, a day off in slavic towns") != std::string::npos);
	errors.clear();
	sunday->coaches[0].weekdays = days;

	const auto stable = std::ranges::find(tables->buildings, std::string("kernave_stable"), &BuildingRow::id);
	stable->coaches.clear();
	checkCoaches(pagirys, *tables, find, errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("has no coach back here") != std::string::npos);
	errors.clear();
	checkCoaches(pagirys, *tables, [](const std::string&) { return nullptr; }, errors);
	REQUIRE(errors.size() == 2); // to Kernavė, to Vilkakalnis
	CHECK(errors[0].find("which is no region") != std::string::npos);
	Trip nowhere = coachTrip(RIDE);
	std::string error;
	CHECK_FALSE(arrivalIn(*kernave.region, nowhere, error));
	CHECK(error.find("has no door to stable_there") != std::string::npos);
}

TEST_CASE(
	"magic-master: Way Home's towns: the coach stops of the regions the party has been to, each once, for nothing"
) {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	MapStates maps;
	const std::string cave = Paths::findDir(CONTENT_DIR "maps", "bog-cave");
	CHECK(homeTowns(*tables, maps, cave).empty());
	for (const char* region : {"pagirys", "kernave"}) {
		const std::optional<Region> r = loadRegion(siblingMap(cave, region), *tables, errors);
		REQUIRE(r);
		enterExplored(maps[region], *r);
	}
	maps["medvegalis"]; // heard of, never entered
	const std::vector<HomeTown> towns = homeTowns(*tables, maps, cave); // out of a cave too
	REQUIRE(towns.size() == 2);
	for (const HomeTown& t : towns) {
		CAPTURE(t.place);
		CHECK((t.place == "Pagirys" || t.place == "Kernavė"));
		CHECK(t.trip.days == 0);
		CHECK(t.trip.fare == 0);
		const std::optional<Region> r = loadRegion(siblingMap(cave, t.trip.map), *tables, errors);
		std::string error;
		CHECK_MESSAGE(arrivalIn(*r, t.trip, error).has_value(), error);
		Party p;
		p.gold = 7;
		GameTime time;
		const double before = time.minutes;
		makeJourney(p, time, t.trip);
		CHECK(time.minutes == before);
		CHECK(p.gold == 7);
	}
}
