// The monsters that move (plan monster-combat, design.md Combat, Monster behaviour): the nerve, the walk grid (decor
// boxes, water, steep slopes; a path round a wall), noticing by sight, the chase to the bite, peaceful ones left
// alone and turned by a hit on their kind, a wary one fleeing, giving up and going home, the death and the corpse.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/monsters.h"
#include "../../src/world/tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/decor_row.h"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr float TICK = 1.f / 60.f;

// A flat 128 x 128 m region at height 0, no water.
Region flat() {
	Region r;
	r.width = r.depth = 64;
	r.heights.assign(64 * 64, 0.f);
	r.surfaces.assign(64 * 64, SurfaceKind::Grass);
	return r;
}

MonsterRow ratRow(const char* id, Temper temper, Nerve nerve = Nerve::Reckless) {
	MonsterRow row;
	row.id = id;
	row.name = id;
	row.family = "rat";
	row.hp = 20;
	row.attack = 5;
	row.damage = {1, 4, 0};
	row.speed = 3.f;
	row.temper = temper;
	row.nerve = nerve;
	row.sight = 15.f;
	row.reach = 2.f;
	row.size = 1.f;
	return row;
}

// The region with one monster of each row at its spot, the tables holding the rows.
struct World {
	Region region = flat();
	Tables tables;
	std::vector<Obstacle> decor;
	Monsters monsters;
	OutdoorGround ground{region};

	World(std::vector<MonsterRow> rows, std::vector<PlacedMonster> placed) {
		tables.monsters = std::move(rows);
		region.text.monsters = std::move(placed);
		monsters = Monsters(MonsterGround(region), tables, decor, 1);
		for (Monster& m : monsters.all)
			m.recovery = 1.f;
	}
	// Runs `seconds`: the events seen.
	std::vector<MonsterEvent> run(const PartySpot& party, float seconds) {
		Rng rng(9);
		std::vector<MonsterEvent> all;
		const ObstacleGround on(ground, decor);
		for (float t = 0.f; t < seconds; t += TICK)
			for (const MonsterEvent& e : monsters.update(MonsterGround(region), on, party, TICK, rng))
				all.push_back(e);
		return all;
	}
};

PartySpot partyAt(float x, float z) { return {x, 0.f, z, BodyTuning::EYE_HEIGHT}; }

int bites(const std::vector<MonsterEvent>& events) {
	int n = 0;
	for (const MonsterEvent& e : events)
		n += e.kind == MonsterEvent::Kind::Bite ? 1 : 0;
	return n;
}

int shots(const std::vector<MonsterEvent>& events) {
	return static_cast<int>(std::ranges::count_if(events, [](const MonsterEvent& e) {
		return e.kind == MonsterEvent::Kind::Shot;
	}));
}

MonsterRow archerRow() {
	MonsterRow row = ratRow("archer", Temper::Hostile);
	row.sight = 40.f;
	row.shot = {1, 6, 0};
	row.shotRange = 20.f;
	return row;
}

} // namespace

TEST_CASE("monsters: nerve: reckless never flees, wary below a quarter, coward below a half") {
	CHECK_FALSE(flees(Nerve::Reckless, 1, 100));
	CHECK(flees(Nerve::Wary, 24, 100));
	CHECK_FALSE(flees(Nerve::Wary, 25, 100));
	CHECK(flees(Nerve::Coward, 49, 100));
	CHECK_FALSE(flees(Nerve::Coward, 50, 100));
}

TEST_CASE("monsters: the yaw toward a point: 0 north, 90 west") {
	CHECK(yawToward(10.f, 10.f, 10.f, 0.f) == doctest::Approx(0.f));
	CHECK(yawToward(10.f, 10.f, 0.f, 10.f) == doctest::Approx(90.f));
	CHECK(std::abs(yawToward(10.f, 10.f, 10.f, 20.f)) == doctest::Approx(180.f));
}

TEST_CASE("monsters: the walk grid: decor boxes, water and the edge block; a path goes round a wall") {
	Region region = flat();
	std::vector<Obstacle> decor;
	// A wall from z 20 to 100 at x 60.
	decor.push_back({CollisionBox{1.f, 40.f, 0.f, 0.f, 3.f}, 61.f, 0.f, 60.f, 0.f});
	WalkGrid grid(region, decor);
	CHECK(grid.walkable(30.f, 30.f));
	CHECK_FALSE(grid.walkable(61.f, 60.f));
	CHECK_FALSE(grid.walkable(1.f, 30.f)); // the edge's cells
	CHECK_FALSE(grid.straight(40.f, 60.f, 80.f, 60.f));
	const std::vector<PlanPoint> path = grid.path(40.f, 60.f, 80.f, 60.f);
	REQUIRE_FALSE(path.empty());
	CHECK(path.front().x == doctest::Approx(80.f)); // the goal, last first
	bool round = false;
	for (const PlanPoint& p : path) {
		CHECK(grid.walkable(p.x, p.z));
		round = round || p.z < 20.f || p.z > 100.f;
	}
	CHECK(round);

	region.text.water = 5.f; // the whole region 5 m under: too deep to wade
	CHECK_FALSE(WalkGrid(region, {}).walkable(30.f, 30.f));
}

TEST_CASE("monsters: a steep slope blocks the grid") {
	Region region = flat();
	for (int j = 0; j < region.depth; j++)
		for (int i = 32; i < region.width; i++)
			region.heights[static_cast<size_t>(j * region.width + i)] = 10.f; // a 10 m cliff at x 64
	const WalkGrid grid(region, {});
	CHECK_FALSE(grid.straight(50.f, 60.f, 80.f, 60.f));
	CHECK(grid.straight(50.f, 60.f, 50.f, 90.f));
}

TEST_CASE("monsters: a hostile one notices the party in sight, comes and bites on its recovery") {
	World w({ratRow("rat_giant", Temper::Hostile)}, {{"rat_giant", 60.f, 60.f}});
	const PartySpot party = partyAt(60.f, 72.f); // 12 m south
	const std::vector<MonsterEvent> events = w.run(party, 8.f);
	CHECK(events.front().kind == MonsterEvent::Kind::Noticed);
	const Monster& m = w.monsters.all[0];
	CHECK(m.state == MonsterState::Attack);
	CHECK(w.monsters.distanceTo(party, 0) <= m.row->reach);
	CHECK(bites(events) >= 3);
	CHECK(bites(events) <= 8); // a bite a second at most
}

TEST_CASE("monsters: a hostile one out of sight stays") {
	World w({ratRow("rat_giant", Temper::Hostile)}, {{"rat_giant", 60.f, 60.f}});
	CHECK(w.run(partyAt(60.f, 90.f), 3.f).empty()); // 30 m: past its sight
	CHECK(w.monsters.all[0].state != MonsterState::Chase);
}

TEST_CASE("monsters: peaceful ones leave the party alone; a hit turns its kind that sees it") {
	MonsterRow other = ratRow("bat", Temper::Hostile);
	other.family = "bat";
	other.sight = 1.f; // sees nothing
	World w(
		{ratRow("rat", Temper::Peaceful), other},
		{{"rat", 60.f, 60.f, 2, 3.f}, {"rat", 100.f, 100.f}, {"bat", 64.f, 60.f}}
	);
	const PartySpot party = partyAt(60.f, 66.f);
	CHECK(bites(w.run(party, 5.f)) == 0);
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(w.monsters.all[0].hostile);
	CHECK(w.monsters.all[1].hostile); // its kind, near
	CHECK_FALSE(w.monsters.all[2].hostile); // its kind, 50 m off: does not see it
	CHECK(bites(w.run(party, 5.f)) > 0);
}

TEST_CASE("monsters: a wary one flees below a quarter of its health, then wanders where it lost the party") {
	World w({ratRow("rat_giant", Temper::Hostile, Nerve::Wary)}, {{"rat_giant", 60.f, 60.f}});
	const PartySpot party = partyAt(60.f, 64.f);
	w.run(party, 1.f);
	CHECK_FALSE(w.monsters.hit(MonsterGround(w.region), 0, 16)); // 4 of 20 left
	CHECK(w.monsters.all[0].state == MonsterState::Flee);
	w.run(party, 2.f);
	CHECK(w.monsters.distanceTo(party, 0) > 4.f);
	w.run(party, 10.f);
	CHECK(w.monsters.all[0].state != MonsterState::Flee);
	CHECK(w.monsters.distanceTo(party, 0) > 14.f);
}

TEST_CASE("monsters: a chaser that loses the party gives up and goes home") {
	World w({ratRow("rat_giant", Temper::Hostile)}, {{"rat_giant", 60.f, 60.f}});
	w.run(partyAt(60.f, 72.f), 1.f);
	REQUIRE(w.monsters.all[0].state == MonsterState::Chase);
	const PartySpot gone = partyAt(120.f, 120.f); // far off, out of its sight
	w.run(gone, MonsterTuning::GIVE_UP + 1.f);
	CHECK(w.monsters.all[0].state == MonsterState::Home);
	w.run(gone, 20.f);
	const Monster& m = w.monsters.all[0];
	CHECK(std::hypot(m.x - m.homeX, m.z - m.homeZ) < MonsterTuning::HOME_SLACK + 0.5f);
}

TEST_CASE("monsters: a territorial one bites only a party within its reach") {
	World w({ratRow("scorpion", Temper::Territorial)}, {{"scorpion", 60.f, 60.f}});
	CHECK(bites(w.run(partyAt(60.f, 70.f), 4.f)) == 0); // 10 m: left alone
	CHECK(bites(w.run(partyAt(60.f, 63.f), 4.f)) > 0);
}

TEST_CASE("monsters: a hit to 0 kills it: no bite, its corpse after the death clip") {
	World w({ratRow("rat_giant", Temper::Hostile)}, {{"rat_giant", 60.f, 60.f}});
	CHECK(w.monsters.hit(MonsterGround(w.region), 0, 100));
	const Monster& m = w.monsters.all[0];
	CHECK_FALSE(m.alive());
	CHECK_FALSE(m.corpse());
	CHECK(bites(w.run(partyAt(60.f, 62.f), MonsterTuning::DIE_SECONDS + 0.1f)) == 0);
	CHECK(m.corpse());
	CHECK_FALSE(w.monsters.hit(MonsterGround(w.region), 0, 5)); // a corpse takes no more
}

TEST_CASE("monsters: the closest living one in view") {
	World w({ratRow("rat", Temper::Peaceful)}, {{"rat", 60.f, 50.f}, {"rat", 60.f, 40.f}, {"rat", 60.f, 70.f}});
	const PartySpot party = partyAt(60.f, 60.f);
	CHECK(w.monsters.nearestInView(MonsterGround(w.region), party, 0.f, 35.f, 30.f) == 0); // north: the nearer of two
	CHECK(w.monsters.nearestInView(MonsterGround(w.region), party, 180.f, 35.f, 30.f) == 2); // south
	CHECK(w.monsters.nearestInView(MonsterGround(w.region), party, 90.f, 35.f, 30.f) == -1); // west: none
	w.monsters.kill(0);
	CHECK(w.monsters.nearestInView(MonsterGround(w.region), party, 0.f, 35.f, 30.f) == 1);
}

namespace {

// The map's decor as obstacles: the row's boxes, or (a box from the model's frame, not loaded here) a stand-in,
// turned as the decor is, and one in every third kept off the grid's axes.
std::vector<Obstacle> decorObstacles(const Region& region, const Tables& tables) {
	std::vector<Obstacle> all;
	int n = 0;
	for (const PlacedDecor& d : region.text.decor) {
		const DecorRow* row = tables.decorRow(d.id);
		REQUIRE(row != nullptr);
		const float yaw = d.yawDeg + (n++ % 3 == 0 ? 37.f : 0.f);
		const float y = region.heightAt(d.x, d.z);
		std::vector<CollisionBox> boxes = row->box.boxes;
		if (boxes.empty())
			boxes.push_back({2.f, 1.2f, 0.3f, -0.2f, 3.f});
		for (const CollisionBox& box : boxes)
			all.push_back({box, d.x, y, d.z, yaw, true, true});
	}
	return all;
}

void checkGridMatchesBruteForce(const std::string& dir) {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const std::optional<Region> region = loadRegion(dir, *tables, errors);
	REQUIRE(region);
	const std::vector<Obstacle> decor = decorObstacles(*region, *tables);
	REQUIRE_FALSE(decor.empty());
	const WalkGrid grid(*region, decor);
	const OutdoorGround ground(*region);
	const int width = static_cast<int>(region->sizeX()), depth = static_cast<int>(region->sizeZ()); // 1 m cells
	REQUIRE(grid.cells().size() == static_cast<size_t>(width) * static_cast<size_t>(depth));
	int wrong = 0, open = 0, byWall = 0;
	for (int j = 0; j < depth; j++)
		for (int i = 0; i < width; i++) {
			const size_t at = static_cast<size_t>(j) * static_cast<size_t>(width) + static_cast<size_t>(i);
			const float x = static_cast<float>(i) + 0.5f, z = static_cast<float>(j) + 0.5f;
			const float h = region->heightAt(x, z);
			wrong += std::abs(grid.cellHeights()[at] - h) > 0.001f ? 1 : 0;
			const WalkGrid::Cell cell = grid.cells()[at];
			const PlanPoint slope = ground.gradient(x, z);
			const float steep = std::hypot(slope.x, slope.z) - BodyTuning::maxGradient();
			const float deep = region->text.water ? *region->text.water - h - BodyTuning::WADE_DEPTH : -1.f;
			constexpr int SHUT = static_cast<int>(WALK_INSET + CELL_METRES); // round the rim (plan region-borders)
			const bool inside = i >= SHUT && j >= SHUT && i < width - SHUT && j < depth - SHUT;
			const auto near = [&](const Obstacle& o) {
				return o.blocks && o.pushCircle(x, z, WalkGridTuning::BODY + 0.002f).has_value();
			};
			const auto in = [&](const Obstacle& o) { return o.blocks && o.contains(x, z); };
			if (!inside || steep > 0.001f || deep > 0.001f)
				wrong += cell != WalkGrid::Cell::Shut ? 1 : 0;
			else if (std::ranges::any_of(decor, in))
				wrong += cell == WalkGrid::Cell::Open ? 1 : 0;
			else if (steep < -0.001f && deep < -0.001f && std::ranges::none_of(decor, near))
				wrong += cell != WalkGrid::Cell::Open ? 1 : 0;
			open += cell == WalkGrid::Cell::Open ? 1 : 0;
			byWall += cell == WalkGrid::Cell::ByWall ? 1 : 0;
		}
	CHECK(wrong == 0);
	CHECK(open > 0);
	CHECK(byWall > 0);
}

} // namespace

TEST_CASE("fast-loading: the walk grid built by obstacle is what a cell-by-cell loop finds on test-region") {
	checkGridMatchesBruteForce(Paths::findDir(CONTENT_DIR "maps", "test-region"));
}

TEST_CASE("fast-loading: the walk grid built by obstacle is what a cell-by-cell loop finds on pagirys") {
	checkGridMatchesBruteForce(Paths::findDir(CONTENT_DIR "maps", "pagirys"));
}

TEST_CASE("village-walkers: a villager joins the fight hostile, on the party at once, its key kept") {
	World w({ratRow("rat", Temper::Peaceful)}, {{"rat", 60.f, 60.f}});
	MonsterRow villager = ratRow("villager:linas", Temper::Peaceful);
	villager.family = "villager";
	Monster m;
	m.row = &villager;
	m.key = "walker:linas:1";
	m.x = m.homeX = 70.f;
	m.z = m.homeZ = 70.f;
	m.health = villager.hp;
	const int i = w.monsters.join(m);
	REQUIRE(i == 1);
	const Monster& joined = w.monsters.all[1];
	CHECK(joined.hostile); // whatever its row's temper
	CHECK(joined.state == MonsterState::Chase);
	CHECK(joined.key == "walker:linas:1");
	const PartySpot party = partyAt(70.f, 76.f);
	CHECK(bites(w.run(party, 6.f)) >= 1); // it comes and bites
	CHECK_FALSE(w.monsters.all[0].hostile); // the rat is not its kind
}

namespace {

MonsterRow animalRow(const char* id, bool flies, float shy) {
	MonsterRow row = ratRow(id, Temper::Timid);
	row.family = id;
	row.flies = flies;
	row.shy = shy;
	row.sight = 12.f;
	row.wander = 4.f;
	return row;
}

} // namespace

TEST_CASE(
	"village-animals: a farm animal wanders its home area, a hard hit sends it off, it never bites and goes home"
) {
	World w({animalRow("cow", false, 0.f)}, {{"cow", 60.f, 60.f}});
	w.region.text.monsters[0].wander = 3.f;
	w.monsters = Monsters(MonsterGround(w.region), w.tables, w.decor, 1);
	const PartySpot party = partyAt(60.f, 63.5f);
	const Monster& m = w.monsters.all[0];
	CHECK(m.wander == doctest::Approx(3.f)); // its map line's, not its row's 4
	float farthest = 0.f;
	for (int s = 0; s < 60; s++) {
		CHECK(bites(w.run(party, 1.f)) == 0); // the party beside it: left alone, no flight (shy 0)
		CHECK(m.state != MonsterState::Flee);
		farthest = std::max(farthest, std::hypot(m.x - m.homeX, m.z - m.homeZ));
	}
	CHECK(farthest > 0.5f);
	CHECK(farthest < 3.f + 0.5f);
	w.monsters.hit(MonsterGround(w.region), 0, 11); // 9 of its 20 left
	CHECK(m.state == MonsterState::Flee);
	CHECK_FALSE(m.hostile);
	CHECK(bites(w.run(party, 2.f)) == 0);
	CHECK(w.monsters.distanceTo(party, 0) > 4.f);
	const PartySpot gone = partyAt(120.f, 120.f);
	w.run(gone, 30.f);
	CHECK(m.state != MonsterState::Flee);
	CHECK(std::hypot(m.x - m.homeX, m.z - m.homeZ) < 3.f + MonsterTuning::HOME_SLACK);
}

TEST_CASE("town-horses: one with a yaw stands in its place, not pushed off it, and comes back to it after a flight") {
	World w({animalRow("horse", false, 0.f)}, {{"horse", 60.f, 60.f}});
	w.region.text.monsters[0].wander = 0.f;
	w.region.text.monsters[0].yaw = 90.f;
	w.monsters = Monsters(MonsterGround(w.region), w.tables, w.decor, 1);
	const Monster& m = w.monsters.all[0];
	CHECK(m.yawDeg == doctest::Approx(90.f));
	w.run(partyAt(60.f, 60.4f), 3.f); // the party against its flank
	CHECK(m.x == doctest::Approx(60.f));
	CHECK(m.z == doctest::Approx(60.f));
	CHECK(m.yawDeg == doctest::Approx(90.f));
	w.monsters.hit(MonsterGround(w.region), 0, 11); // 9 of its 20 left
	w.run(partyAt(60.f, 63.f), 2.f);
	CHECK(std::hypot(m.x - 60.f, m.z - 60.f) > 3.f); // it bolts
	w.run(partyAt(120.f, 120.f), 40.f);
	CHECK(m.state == MonsterState::Idle);
	CHECK(std::hypot(m.x - 60.f, m.z - 60.f) < 0.05f);
	CHECK(std::abs(std::remainder(m.yawDeg - 90.f, 360.f)) < 1.f);
}

TEST_CASE("village-animals: a bird pecks on the ground, takes wing when the party comes near and lands farther off") {
	World w({animalRow("crow", true, 6.f)}, {{"crow", 60.f, 60.f}});
	const Monster& m = w.monsters.all[0];
	w.run(partyAt(60.f, 80.f), 3.f); // 20 m off: it stays down
	CHECK_FALSE(m.aloft);
	CHECK(m.y == doctest::Approx(0.f));
	const PartySpot party = partyAt(60.f, 65.f); // 5 m: within its shy distance
	w.run(party, 1.f);
	CHECK(m.state == MonsterState::Flee);
	CHECK(m.aloft);
	CHECK(m.y > 1.f);
	w.run(party, 20.f);
	CHECK(m.state != MonsterState::Flee);
	CHECK_FALSE(m.aloft);
	CHECK(m.y == doctest::Approx(0.f));
	CHECK(std::hypot(m.x - party.x, m.z - party.z) > 12.f);
	CHECK(std::hypot(m.homeX - m.x, m.homeZ - m.z) < 4.5f); // its new home where it landed
}

TEST_CASE("village-animals: a hit on a timid one scares its kind that sees it, none turns hostile") {
	World w({animalRow("goat", false, 0.f)}, {{"goat", 60.f, 60.f, 3, 3.f}});
	w.monsters.hit(MonsterGround(w.region), 0, 11); // 9 of its 20 left
	for (const Monster& m : w.monsters.all) {
		CHECK(m.state == MonsterState::Flee);
		CHECK_FALSE(m.hostile);
	}
}

// Plan animals-fight-back. A cow of 20 health, two more of its kind near.
namespace {
struct Herd : World {
	Herd() : World({animalRow("cow", false, 0.f)}, {{"cow", 60.f, 60.f, 3, 3.f}}) {
		for (Monster& m : monsters.all)
			m.wander = 0.f;
	}
};
} // namespace

TEST_CASE("animals-fight-back: hit and left with half its health it goes for the party and bites, its kind flees") {
	Herd w;
	const Monster& m = w.monsters.all[0];
	const PartySpot party = partyAt(m.x, m.z + 6.f);
	w.monsters.hit(MonsterGround(w.region), 0, 10); // exactly half
	CHECK(m.state == MonsterState::Chase);
	CHECK_FALSE(m.hostile);
	CHECK(threatens(m));
	CHECK(w.monsters.all[1].state == MonsterState::Flee);
	CHECK(w.monsters.all[2].state == MonsterState::Flee);
	CHECK(bites(w.run(party, 6.f)) > 0);
}

TEST_CASE("animals-fight-back: left below half it flees; so does one that sinks below it in the fight") {
	Herd w;
	const Monster& m = w.monsters.all[0];
	const PartySpot party = partyAt(m.x, m.z + 4.f);
	SUBCASE("at once") { w.monsters.hit(MonsterGround(w.region), 0, 11); }
	SUBCASE("by a second hit") {
		w.monsters.hit(MonsterGround(w.region), 0, 5);
		w.run(party, 3.f);
		REQUIRE(threatens(m));
		w.monsters.hit(MonsterGround(w.region), 0, 6);
	}
	SUBCASE("by a drain") {
		w.monsters.hit(MonsterGround(w.region), 0, 10);
		w.monsters.all[0].startWasting(1);
		w.run(party, MonsterTuning::WASTE_TICK + 0.2f);
	}
	CHECK(m.state == MonsterState::Flee);
	CHECK(bites(w.run(party, 3.f)) == 0);
	CHECK(w.monsters.distanceTo(party, 0) > 5.f);
}

TEST_CASE("animals-fight-back: one that fled does not turn to fight, healed or not, until it is calm at its place") {
	Herd w;
	Monster& m = w.monsters.all[0];
	w.monsters.hit(MonsterGround(w.region), 0, 11);
	w.run(partyAt(m.x, m.z + 3.f), 1.f);
	m.health = 20;
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(m.state == MonsterState::Flee);
	const PartySpot gone = partyAt(120.f, 120.f);
	for (int k = 0; k < 100 && m.state != MonsterState::Home; k++)
		w.run(gone, 0.1f);
	REQUIRE(m.state == MonsterState::Home);
	w.monsters.hit(MonsterGround(w.region), 0, 1); // on its way home
	CHECK(m.state == MonsterState::Flee);
	w.run(gone, 40.f);
	REQUIRE(m.state == MonsterState::Idle);
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(m.state == MonsterState::Chase);
}

TEST_CASE("animals-fight-back: it gives up once the party is lost, goes home and is a calm animal again") {
	Herd w;
	const Monster& m = w.monsters.all[0];
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	w.run(partyAt(m.x, m.z + 8.f), 2.f);
	REQUIRE(threatens(m));
	w.run(partyAt(120.f, 120.f), 40.f);
	CHECK(m.state == MonsterState::Idle);
	CHECK_FALSE(threatens(m));
	CHECK(bites(w.run(partyAt(m.x, m.z + 2.f), 10.f)) == 0);
}

TEST_CASE("animals-fight-back: two struck both fight, neither is scared off by the other's hit") {
	Herd w;
	w.monsters.all[1].state = MonsterState::Idle;
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	w.monsters.all[1].state = MonsterState::Chase;
	w.monsters.hit(MonsterGround(w.region), 1, 1);
	CHECK(threatens(w.monsters.all[0]));
	CHECK(threatens(w.monsters.all[1]));
	CHECK(w.monsters.all[2].state == MonsterState::Flee);
}

TEST_CASE("animals-fight-back: a bird fights on the wing, swooping, and lands once it is over") {
	World w({animalRow("crow", true, 0.f)}, {{"crow", 60.f, 60.f}});
	const Monster& m = w.monsters.all[0];
	const PartySpot party = partyAt(60.f, 64.f);
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(bites(w.run(party, 8.f)) > 0);
	CHECK(m.aloft);
	w.run(partyAt(120.f, 120.f), 60.f);
	CHECK_FALSE(m.aloft);
	CHECK(m.state != MonsterState::Chase);
}

TEST_CASE("animals-fight-back: the party's coming within its shy distance never starts a fight") {
	World w({animalRow("hen", false, 3.f)}, {{"hen", 60.f, 60.f}});
	w.run(partyAt(60.f, 62.f), 0.5f);
	CHECK(w.monsters.all[0].state == MonsterState::Flee);
	CHECK(bites(w.run(partyAt(60.f, 62.f), 5.f)) == 0);
}

TEST_CASE("animal-pen: a cow at the pen's fence wanders and never leaves the pen, the gate gap on the far side") {
	// A 20 x 14 m pen, x 50 to 70, z 50 to 64: split-rail fences 1.05 m high, a 2 m gap in the east side.
	World w({animalRow("cow", false, 0.f)}, {});
	const auto fence = [&](float x, float z, float width, float depth) {
		w.decor.push_back({CollisionBox{width, depth, 0.f, 0.f, 1.05f}, x, 0.f, z, 0.f});
	};
	fence(60.f, 50.f, 20.f, 0.13f);
	fence(60.f, 64.f, 20.f, 0.13f);
	fence(50.f, 57.f, 0.13f, 14.f);
	fence(70.f, 53.f, 0.13f, 6.f); // z 50 to 56
	fence(70.f, 61.f, 0.13f, 6.f); // z 58 to 64
	PlacedMonster cow{"cow", 60.f, 52.5f}; // its home 2.5 m off the north fence
	cow.wander = 3.5f;
	w.region.text.monsters = {cow};
	w.monsters = Monsters(MonsterGround(w.region), w.tables, w.decor, 1);
	const Monster& m = w.monsters.all[0];
	const PartySpot far = partyAt(110.f, 110.f);
	float farthest = 0.f;
	for (int s = 0; s < 300; s++) {
		w.run(far, 1.f);
		CHECK(m.x > 50.f);
		CHECK(m.x < 70.f);
		CHECK(m.z > 50.f);
		CHECK(m.z < 64.f);
		farthest = std::max(farthest, std::hypot(m.x - m.homeX, m.z - m.homeZ));
	}
	CHECK(farthest > 1.f); // it did wander
}

// Plan bog-dead: the drowned lie until the party comes near; the ghost floats.
namespace {
MonsterRow drownedRow() {
	MonsterRow row = ratRow("drowned", Temper::Hostile);
	row.family = "drowned";
	row.clips = ClipSet::Rising;
	row.rise = 8.f;
	row.undead = true;
	row.speed = 1.f;
	return row;
}
} // namespace

TEST_CASE("bog-dead: a drowned one lies until the party comes near, stands up first, then comes and bites") {
	World w({drownedRow()}, {{.id = "drowned", .x = 60.f, .z = 60.f}});
	const Monster& m = w.monsters.all[0];
	CHECK(m.state == MonsterState::Lie);
	CHECK(m.risen == 0.f);
	w.run(partyAt(60.f, 72.f), 5.f); // in its sight, but not near: it lies on
	CHECK(m.state == MonsterState::Lie);
	CHECK(w.monsters.nearestInView(MonsterGround(w.region), partyAt(60.f, 72.f), 0.f, 35.f, 30.f) == -1); // hidden
	const PartySpot near = partyAt(60.f, 66.f);
	CHECK(w.run(near, 0.1f).size() == 1); // noticed
	CHECK(m.state == MonsterState::Rise);
	CHECK(bites(w.run(near, MonsterTuning::RISE_SECONDS - 0.3f)) == 0);
	CHECK(m.z == 60.f); // on its spot till it stands
	CHECK(m.risen > 0.8f);
	w.run(near, 0.4f);
	CHECK(m.state == MonsterState::Chase);
	CHECK(m.risen == 1.f);
	CHECK(std::abs(std::remainder(m.yawDeg - 180.f, 360.f)) < 5.f); // turned to the party
	CHECK(bites(w.run(near, 6.f)) > 0);
}

TEST_CASE("bog-dead: a hit from afar wakes a drowned one; it goes back to its bed once it lost the party") {
	World w({drownedRow()}, {{.id = "drowned", .x = 60.f, .z = 60.f}});
	Monster& m = w.monsters.all[0];
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(m.state == MonsterState::Rise);
	w.run(partyAt(60.f, 74.f), MonsterTuning::RISE_SECONDS + 3.f);
	CHECK(m.state == MonsterState::Chase);
	CHECK(m.z > 62.f);
	w.run(partyAt(110.f, 110.f), 40.f);
	CHECK(m.state == MonsterState::Lie);
	CHECK(m.risen == 0.f);
	CHECK(std::hypot(m.x - 60.f, m.z - 60.f) < 2.f);
}

TEST_CASE("bog-dead: a hovering ghost floats over the ground and over the water, bites from there, drops dead") {
	MonsterRow ghost = ratRow("ghost", Temper::Hostile);
	ghost.flies = true;
	ghost.hover = 0.4f;
	World w({ghost}, {{.id = "ghost", .x = 60.f, .z = 60.f}});
	const Monster& m = w.monsters.all[0];
	CHECK(m.y == doctest::Approx(0.4f));
	CHECK(bites(w.run(partyAt(60.f, 68.f), 5.f)) > 0);
	CHECK(m.y == doctest::Approx(0.4f)); // no swoop
	w.monsters.kill(0);
	w.run(partyAt(60.f, 68.f), 1.f);
	CHECK(m.y == 0.f);

	Region pool = flat();
	pool.text.water = 0.3f;
	pool.text.monsters = {{.id = "ghost", .x = 60.f, .z = 60.f}};
	const Monsters over(MonsterGround(pool), w.tables, {}, 1);
	CHECK(over.all[0].y == doctest::Approx(0.7f));

	World wet({drownedRow()}, {{.id = "drowned", .x = 60.f, .z = 60.f}}); // a corpse floats
	wet.region.text.water = 0.3f;
	CHECK(wet.monsters.all[0].y == 0.f);
	wet.monsters.kill(0);
	wet.run(partyAt(60.f, 68.f), 2.f);
	CHECK(wet.monsters.all[0].y == doctest::Approx(0.3f - MonsterTuning::CORPSE_DRAFT));
}

TEST_CASE("village-guards: an archer shoots from range, comes nearer between its shots and strikes in reach") {
	World w({archerRow()}, {{.id = "archer", .x = 64.f, .z = 49.f}});
	const PartySpot party = partyAt(64.f, 64.f); // 15 m
	const std::vector<MonsterEvent> first = w.run(
		party,
		MonsterTuning::SHOT_SECONDS - MonsterTuning::SHOT_AFTER - 0.1f
	);
	const Monster& m = w.monsters.all[0];
	CHECK(m.state == MonsterState::Shoot);
	CHECK(m.z == doctest::Approx(49.f)); // it stands while it draws
	CHECK(shots(first) == 0);
	CHECK(shots(w.run(party, 0.2f)) == 1); // the arrow leaves
	CHECK(shots(w.run(party, 0.4f)) == 0); // once a draw
	const std::vector<MonsterEvent> rest = w.run(party, 12.f);
	CHECK(shots(rest) >= 1); // again after its recovery
	CHECK(m.state == MonsterState::Attack);
	CHECK(bites(rest) >= 1); // the axe
	CHECK(shots(w.run(party, 3.f)) == 0); // no shot in reach
}

TEST_CASE("village-guards: a hit does not spoil a shot under way") {
	World w({archerRow()}, {{.id = "archer", .x = 64.f, .z = 49.f}});
	const PartySpot party = partyAt(64.f, 64.f);
	w.run(party, 0.3f);
	REQUIRE(w.monsters.all[0].state == MonsterState::Shoot);
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(w.monsters.all[0].state == MonsterState::Shoot);
	CHECK(shots(w.run(party, MonsterTuning::SHOT_SECONDS)) == 1);
}

TEST_CASE("village-guards: no shot past the range, out of sight or without a bow") {
	World far({archerRow()}, {{.id = "archer", .x = 64.f, .z = 34.f}}); // 30 m
	CHECK(shots(far.run(partyAt(64.f, 64.f), 1.f)) == 0);
	CHECK(far.monsters.all[0].state == MonsterState::Chase);
	World rat({ratRow("rat", Temper::Hostile)}, {{.id = "rat", .x = 64.f, .z = 54.f}});
	CHECK(shots(rat.run(partyAt(64.f, 64.f), 5.f)) == 0);
	World turned({archerRow()}, {{.id = "archer", .x = 64.f, .z = 49.f}});
	turned.run(partyAt(64.f, 64.f), 0.2f);
	turned.monsters.all[0].setCondition(MonsterCondition::Turned, 30.f);
	CHECK(shots(turned.run(partyAt(64.f, 64.f), 3.f)) == 0);
}

namespace {

// Plan monster-conditions: a hostile rat 10 m north of the party, already after it.
struct Chaser : World {
	Chaser() : World({ratRow("rat", Temper::Hostile)}, {{.id = "rat", .x = 64.f, .z = 54.f}}) {
		run(partyAt(64.f, 64.f), 0.1f);
		REQUIRE(monsters.all[0].state == MonsterState::Chase);
	}
};
float fromHome(const Monster& m) { return std::hypot(m.x - m.homeX, m.z - m.homeZ); }
float timeLeft(const Monster& m, MonsterCondition c) { return m.timers[static_cast<size_t>(c)]; }

} // namespace

TEST_CASE("monster-conditions: what each condition does, by the queries") {
	const auto under = [](MonsterCondition c) {
		Monster m;
		CHECK(m.suffer(c, 10.f, 4.f));
		CHECK(hasCondition(m, c));
		return m;
	};
	const Monster slowed = under(MonsterCondition::Slowed), stunned = under(MonsterCondition::Stunned);
	const Monster held = under(MonsterCondition::Held), afraid = under(MonsterCondition::Frightened);
	const Monster calm = under(MonsterCondition::Calmed);
	CHECK(canAct(slowed));
	CHECK(speedFactor(slowed) == doctest::Approx(0.25f));
	CHECK(recoveryFactor(slowed) == doctest::Approx(2.f));
	for (const Monster* m : {&stunned, &held}) {
		CHECK(helpless(*m));
		CHECK_FALSE(canAct(*m));
		CHECK(speedFactor(*m) == 0.f);
	}
	CHECK(flees(afraid));
	CHECK_FALSE(canAct(afraid));
	CHECK(calmed(calm));
	CHECK_FALSE(canAct(calm));
	CHECK_FALSE(flees(calm));
	CHECK(speedFactor(calm) == 1.f);
}

TEST_CASE("monster-conditions: a slow divides the way walked and doubles the wait between two bites") {
	Chaser free, slow;
	slow.monsters.all[0].suffer(MonsterCondition::Slowed, 60.f, 2.f);
	const float from = slow.monsters.all[0].z;
	free.run(partyAt(64.f, 64.f), 1.f);
	slow.run(partyAt(64.f, 64.f), 1.f);
	CHECK(slow.monsters.all[0].z - from == doctest::Approx((free.monsters.all[0].z - from) / 2.f).epsilon(0.05));
	const int quick = bites(free.run(partyAt(64.f, 64.f), 20.f));
	slow.run(partyAt(64.f, 64.f), 6.f); // it is there
	const int lame = bites(slow.run(partyAt(64.f, 64.f), 20.f));
	CHECK(quick >= 17);
	CHECK(lame >= 9);
	CHECK(lame <= 11);
}

TEST_CASE("monster-conditions: a stunned one stands and bites no one, then goes on; its shot is spoilt") {
	Chaser w;
	Monster& m = w.monsters.all[0];
	const float z = m.z;
	m.suffer(MonsterCondition::Stunned, 3.f);
	CHECK(bites(w.run(partyAt(64.f, 64.f), 2.9f)) == 0);
	CHECK(m.z == z);
	CHECK(bites(w.run(partyAt(64.f, 64.f), 5.f)) > 0);

	World archer({archerRow()}, {{.id = "archer", .x = 64.f, .z = 49.f}});
	archer.run(partyAt(64.f, 64.f), 0.3f);
	REQUIRE(archer.monsters.all[0].state == MonsterState::Shoot);
	archer.monsters.all[0].suffer(MonsterCondition::Held, 2.f);
	CHECK(shots(archer.run(partyAt(64.f, 64.f), 1.9f)) == 0);
}

TEST_CASE("monster-conditions: a frightened one flees, keeps its place and comes back; a hit ends the fright") {
	Chaser w;
	Monster& m = w.monsters.all[0];
	m.suffer(MonsterCondition::Frightened, 6.f);
	CHECK(bites(w.run(partyAt(64.f, 64.f), 5.9f)) == 0);
	CHECK(std::hypot(m.x - 64.f, m.z - 64.f) > 13.f);
	CHECK(m.homeZ == doctest::Approx(54.f)); // its place is still its place
	w.run(partyAt(110.f, 110.f), 30.f); // the party is gone: home
	CHECK(fromHome(m) < MonsterTuning::HOME_SLACK + 6.f);

	Chaser again;
	Monster& o = again.monsters.all[0];
	o.suffer(MonsterCondition::Frightened, 2.f);
	CHECK(bites(again.run(partyAt(64.f, 64.f), 12.f)) > 0); // over and the party in sight: it comes again

	o.suffer(MonsterCondition::Frightened, 20.f);
	again.monsters.hit(MonsterGround(again.region), 0, 0); // a miss does not end it
	CHECK(hasCondition(o, MonsterCondition::Frightened));
	again.monsters.hit(MonsterGround(again.region), 0, 1);
	CHECK_FALSE(hasCondition(o, MonsterCondition::Frightened));
	CHECK(bites(again.run(partyAt(o.x, o.z + 1.f), 3.f)) > 0);
}

TEST_CASE("monster-conditions: a calmed one goes home before the party's eyes until a hit on it, not on its kin") {
	World w(
		{ratRow("rat", Temper::Hostile)},
		{{.id = "rat", .x = 64.f, .z = 50.f}, {.id = "rat", .x = 60.f, .z = 50.f}}
	);
	const PartySpot party = partyAt(64.f, 60.f);
	w.run(party, 2.f);
	Monster& m = w.monsters.all[0];
	REQUIRE(fromHome(m) > 3.f);
	m.suffer(MonsterCondition::Calmed, 60.f);
	w.monsters.all[1].suffer(MonsterCondition::Held, 60.f);
	CHECK(bites(w.run(party, 10.f)) == 0);
	CHECK(fromHome(m) < MonsterTuning::HOME_SLACK + 0.1f);
	w.monsters.hit(MonsterGround(w.region), 1, 1);
	CHECK(bites(w.run(party, 5.f)) == 0); // its kin struck: it does not care
	CHECK(calmed(m));
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK_FALSE(calmed(m));
	CHECK(bites(w.run(party, 8.f)) > 0);

	Chaser over; // and when it ends by itself, it sees the party again
	over.monsters.all[0].suffer(MonsterCondition::Calmed, 3.f);
	CHECK(bites(over.run(partyAt(64.f, 64.f), 2.9f)) == 0);
	CHECK(bites(over.run(partyAt(64.f, 64.f), 10.f)) > 0);
}

TEST_CASE("monster-conditions: renewed, never added to; each further one half as long, forgotten after a while") {
	Monster m;
	CHECK(m.suffer(MonsterCondition::Slowed, 10.f, 4.f));
	CHECK(m.suffer(MonsterCondition::Slowed, 5.f, 2.f));
	CHECK(timeLeft(m, MonsterCondition::Slowed) == 10.f);
	CHECK(m.slow == 4.f);
	CHECK_FALSE(m.suffer(MonsterCondition::Stunned, 0.9f));
	CHECK_FALSE(hasCondition(m, MonsterCondition::Stunned));

	Chaser w;
	Monster& rat = w.monsters.all[0];
	float stood = 0.f;
	for (int i = 0; i < 20; i++) { // stunned again whenever it can move: 3 + 1.5 seconds, no more
		if (!helpless(rat) && rat.suffer(MonsterCondition::Stunned, 3.f))
			stood += timeLeft(rat, MonsterCondition::Stunned);
		w.run(partyAt(64.f, 64.f), 0.5f);
	}
	CHECK(stood == doctest::Approx(4.5f));
	CHECK(rat.suffer(MonsterCondition::Frightened, 5.f)); // each condition by itself
	CHECK(timeLeft(rat, MonsterCondition::Frightened) == doctest::Approx(5.f));
	w.run(partyAt(64.f, 64.f), MonsterTuning::HARDENED_SECONDS);
	CHECK(rat.suffer(MonsterCondition::Stunned, 3.f));
	CHECK(timeLeft(rat, MonsterCondition::Stunned) == doctest::Approx(3.f));

	Monster both; // a calm takes a fright away, a fright a calm
	both.suffer(MonsterCondition::Frightened, 9.f);
	both.suffer(MonsterCondition::Calmed, 9.f);
	CHECK_FALSE(flees(both));
	both.suffer(MonsterCondition::Frightened, 9.f);
	CHECK_FALSE(calmed(both));
}

// --- Monsters against monsters (plan monsters-fight-monsters) ---

namespace {

MonsterRow foeRow(const char* family, const char* enemy, Temper temper = Temper::Peaceful) {
	MonsterRow row = ratRow(family, temper);
	row.family = family;
	if (enemy != nullptr)
		row.enemies = {enemy};
	return row;
}

const PartySpot FAR_OFF = partyAt(60.f, 100.f); // out of every one's sight, near enough for them to look about

// A wolf and a deer 8 m apart.
struct Hunt : World {
	explicit Hunt(MonsterRow deer = foeRow("deer", nullptr), Temper wolf = Temper::Peaceful)
		: World({foeRow("wolf", "deer", wolf), std::move(deer)}, {{"wolf", 60.f, 60.f}, {"deer", 60.f, 52.f}}) {}
	Monster& wolf() { return monsters.all[0]; }
	Monster& deer() { return monsters.all[1]; }
	void hit(int i, int damage, int by) { monsters.hit(MonsterGround(region), i, damage, by); }
};

int bitesAt(const std::vector<MonsterEvent>& events, int monster, int foe) {
	return static_cast<int>(std::ranges::count_if(events, [&](const MonsterEvent& e) {
		return e.kind == MonsterEvent::Kind::Bite && e.monster == monster && e.foe == foe;
	}));
}

} // namespace

TEST_CASE("monsters-fight-monsters: one goes for the enemy it sees and bites it; the party is left out of it") {
	Hunt w;
	const std::vector<MonsterEvent> seen = w.run(FAR_OFF, 6.f);
	CHECK(bitesAt(seen, 0, 1) > 0);
	CHECK(bitesAt(seen, 0, THE_PARTY) == 0);
	CHECK(w.wolf().foe == 1);
	CHECK_FALSE(onParty(w.wolf()));
	CHECK_FALSE(threatens(w.wolf()));
	CHECK(w.monsters.distanceTo({w.deer().x, 0.f, w.deer().z}, 0) > 0.2f); // it stops short of it
}

TEST_CASE("monsters-fight-monsters: without enemies, or with the party far away, nobody fights") {
	Hunt w;
	SUBCASE("no enemies") { w.tables.monsters[0].enemies.clear(); }
	SUBCASE("the party far away") {}
	const PartySpot party = w.tables.monsters[0].enemies.empty() ? FAR_OFF : partyAt(125.f, 125.f);
	CHECK(w.run(party, 5.f).empty());
	CHECK(w.wolf().foe == THE_PARTY);
}

TEST_CASE(
	"monsters-fight-monsters: the one bitten turns on the biter, its calm kin too; an animal runs, its kin first"
) {
	SUBCASE("a peaceful one") {
		Hunt w;
		w.hit(1, 1, 0);
		CHECK(w.deer().state == MonsterState::Chase);
		CHECK(w.deer().foe == 0);
		CHECK_FALSE(w.deer().hostile);
		CHECK_FALSE(w.deer().struck); // not by the party: no prey of its (plan reputation)
	}
	SUBCASE("a timid one: fights at half its health or more, below that it runs from the biter") {
		Hunt w(foeRow("deer", nullptr, Temper::Timid));
		w.hit(1, 1, 0);
		CHECK(w.deer().state == MonsterState::Chase);
		w.hit(1, 12, 0);
		CHECK(w.deer().state == MonsterState::Flee);
		CHECK(w.deer().foe == 0);
		const float before = w.deer().z;
		w.wolf().state = MonsterState::Idle;
		w.run(FAR_OFF, 0.5f);
		CHECK(w.deer().z < before); // the wolf is south of it
	}
	SUBCASE("its kin") {
		World w(
			{foeRow("wolf", nullptr), foeRow("deer", nullptr), foeRow("hare", nullptr, Temper::Timid)},
			{{"wolf", 60.f, 60.f}, {"deer", 60.f, 56.f, 2, 2.f}, {"hare", 56.f, 60.f, 2, 2.f}}
		);
		w.monsters.hit(MonsterGround(w.region), 1, 1, 0);
		CHECK(w.monsters.all[2].state == MonsterState::Chase);
		CHECK(w.monsters.all[2].foe == 0);
		CHECK(w.monsters.all[3].state == MonsterState::Idle); // no kin of the deer's
		w.monsters.hit(MonsterGround(w.region), 3, 1, 0);
		CHECK(w.monsters.all[4].state == MonsterState::Flee);
	}
}

TEST_CASE("monsters-fight-monsters: the party goes before an enemy as near, a much nearer enemy before the party") {
	const auto takes = [](float partyZ) {
		Hunt w(foeRow("deer", nullptr), Temper::Hostile);
		w.run(partyAt(60.f, partyZ), 0.1f);
		REQUIRE(w.wolf().state == MonsterState::Chase);
		return w.wolf().foe;
	};
	CHECK(takes(68.f) == THE_PARTY); // 8 m, as the deer
	CHECK(takes(74.f) == 1); // 14 m
}

TEST_CASE("monsters-fight-monsters: a hit by the party turns it from its fight, its kin finish theirs") {
	World w(
		{foeRow("wolf", "deer"), foeRow("deer", nullptr)},
		{{"wolf", 60.f, 60.f, 2, 2.f}, {"deer", 60.f, 54.f, 2, 2.f}}
	);
	w.run(FAR_OFF, 1.f);
	REQUIRE(w.monsters.all[0].foe >= 2);
	REQUIRE(w.monsters.all[1].foe >= 2);
	w.monsters.hit(MonsterGround(w.region), 0, 1);
	CHECK(onParty(w.monsters.all[0]));
	CHECK(w.monsters.all[1].foe >= 2);
	CHECK(w.monsters.all[1].hostile); // it comes once its own fight is over
}

TEST_CASE("monsters-fight-monsters: its foe dead or out of sight for long, it goes home") {
	Hunt w;
	w.run(FAR_OFF, 1.f);
	REQUIRE(w.wolf().foe == 1);
	SUBCASE("dead") { w.monsters.kill(1); }
	SUBCASE("lost") {
		w.deer().x = 120.f;
		w.deer().z = 5.f;
	}
	w.run(FAR_OFF, MonsterTuning::GIVE_UP + 30.f);
	CHECK(w.wolf().foe == THE_PARTY);
	CHECK((w.wolf().state == MonsterState::Idle || w.wolf().state == MonsterState::Wander));
}

TEST_CASE("monsters-fight-monsters: an archer shoots at its foe") {
	MonsterRow archer = archerRow();
	archer.temper = Temper::Peaceful;
	archer.family = "archer";
	archer.enemies = {"rat"};
	World w({archer, ratRow("rat", Temper::Peaceful)}, {{"archer", 60.f, 60.f}, {"rat", 60.f, 48.f}});
	const std::vector<MonsterEvent> seen = w.run(FAR_OFF, 2.f);
	CHECK(shots(seen) == 1);
	CHECK(std::ranges::any_of(seen, [](const MonsterEvent& e) {
		return e.kind == MonsterEvent::Kind::Shot && e.foe == 1;
	}));
}

TEST_CASE("monsters-fight-monsters: one that fights for the party leaves it alone, goes for its enemies, for a time") {
	World w({ratRow("rat", Temper::Hostile)}, {{"rat", 60.f, 60.f}, {"rat", 60.f, 54.f}});
	const PartySpot party = partyAt(60.f, 64.f);
	Monster& ours = w.monsters.all[0];
	ours.fightsFor = 3.f;
	CHECK_FALSE(threatens(ours));
	const std::vector<MonsterEvent> seen = w.run(party, 2.9f);
	CHECK(bitesAt(seen, 0, THE_PARTY) == 0);
	CHECK(ours.foe == 1);
	w.monsters.kill(1);
	CHECK(bitesAt(w.run(party, 5.f), 0, THE_PARTY) > 0); // over: the party's enemy again
}

TEST_CASE("monsters: of the shipped rats the common one is peaceful, the giant one hostile") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	CHECK(tables->monster("rat")->temper == Temper::Peaceful);
	CHECK(tables->monster("rat_giant")->temper == Temper::Hostile);
}
