// The villagers walking a region (plan village-walkers): the placement's parse (`walker` lines, a radius or a path),
// the wander rule (it stays within its radius, on walkable ground, round a house, never into water), a path walked
// there and back, waiting for the party in its way, turning to the party when talked to, the reach for talking.
#include "../../external/doctest/doctest.h"
#include "../../src/world/collision.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/region.h"
#include "../../src/world/walkers.h"
#include "../../src/world/people_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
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

NpcRow walkerRow(const char* id) {
	NpcRow row;
	row.id = id;
	row.name = id;
	row.model = id;
	row.texture = id;
	row.size = 1.7f;
	row.speed = 1.2f;
	return row;
}

struct World {
	Region region = flat();
	Tables tables;
	std::vector<Obstacle> decor;
	Walkers walkers;
	OutdoorGround ground{region};

	explicit World(std::vector<PlacedWalker> placed, std::vector<Obstacle> boxes = {}) : decor(std::move(boxes)) {
		tables.npcs = {walkerRow("linas"), walkerRow("butrimas")};
		region.text.walkers = std::move(placed);
		walkers = Walkers(region, tables, decor, 3);
	}
	// Runs `seconds`; `each` sees every tick's walkers.
	template <typename Each> void run(const PartySpot& party, float seconds, Each each) {
		const ObstacleGround on(ground, decor);
		for (float t = 0.f; t < seconds; t += TICK) {
			walkers.update(region, on, party, TICK);
			each();
		}
	}
	void run(const PartySpot& party, float seconds) {
		run(party, seconds, [] {});
	}
};

PartySpot partyAt(float x, float z) { return {x, 0.f, z, BodyTuning::EYE_HEIGHT}; }

RegionText parse(const std::string& text, MapErrors& errors) {
	return parseRegionText("region r\nheights h.png scale 1 base 0\nsurfaces s.png\n" + text, errors);
}

} // namespace

TEST_CASE("village-walkers: a walker line: a radius or a path of points") {
	MapErrors errors("r.map");
	const RegionText t = parse(
		"walker linas 10 20 radius 6\n"
		"walker butrimas 30 40 path 34,40;34,50.5\n"
		"walker linas 5 5\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(t.walkers.size() == 3);
	CHECK(t.walkers[0].radius == 6.f);
	CHECK(t.walkers[0].path.empty());
	REQUIRE(t.walkers[1].path.size() == 2);
	CHECK(t.walkers[1].path[1].first == 34.f);
	CHECK(t.walkers[1].path[1].second == 50.5f);
	CHECK(t.walkers[2].radius == 0.f);
	CHECK(t.walkers[0].line == 4);
}

TEST_CASE("village-walkers: a bad walker line is an error on its line") {
	auto error = [](const std::string& line) {
		MapErrors errors("r.map");
		parse(line, errors);
		return errors.all().empty() ? std::string{} : errors.all().front();
	};
	CHECK(error("walker linas 1 2 radius -1\n").find("r.map:4: radius") != std::string::npos);
	CHECK(error("walker linas 1 2 path 3;4\n").find("points X,Z") != std::string::npos);
	CHECK(error("walker linas 1 2 path 3,x\n").find("points X,Z") != std::string::npos);
	CHECK(error("walker linas 1 2 radius 3 path 3,4\n").find("not both") != std::string::npos);
	CHECK(error("walker linas 1 2 radius 3 yaw 90\n").find("yaw") != std::string::npos);
	CHECK(error("walker linas 1\n").find("too few words") != std::string::npos);
}

TEST_CASE("village-walkers: the ids against npcs.tsv: unknown, or a person without a model") {
	Tables tables;
	tables.npcs = {walkerRow("linas")};
	NpcRow inside;
	inside.id = "vaidotas";
	inside.building = "elder";
	tables.npcs.push_back(inside);
	MapErrors errors("r.map");
	const RegionText t = parse("walker linas 1 2\nwalker nobody 1 2\nwalker vaidotas 1 2\n", errors);
	checkRegionIds(t, tables, errors);
	REQUIRE(errors.all().size() == 2);
	CHECK(errors.all()[0] == "r.map:5: unknown walker 'nobody' (not in npcs.tsv)");
	CHECK(errors.all()[1].find("r.map:6: 'vaidotas' has no model") == 0);
}

TEST_CASE("village-walkers: a wanderer stays within its radius on walkable ground and walks round a house") {
	// A house (a 8 x 8 m box) in the middle of its area; the water's edge: none (flat dry region).
	World w({{"linas", 60.f, 60.f, 10.f, {}, 1}}, {{CollisionBox{4.f, 4.f, 0.f, 0.f, 4.f}, 66.f, 0.f, 60.f, 0.f}});
	const Obstacle& house = w.decor[0];
	float farthest = 0.f;
	bool walked = false;
	w.run(partyAt(10.f, 10.f), 120.f, [&] {
		const Walker& v = w.walkers.all[0];
		farthest = std::max(farthest, std::hypot(v.x - 60.f, v.z - 60.f));
		walked = walked || v.state == WalkerState::Walk;
		// Never inside the house (its box less the walker's own reach into it).
		CHECK_FALSE((std::abs(v.x - house.x) < 4.f - 0.05f && std::abs(v.z - house.z) < 4.f - 0.05f));
	});
	CHECK(walked);
	CHECK(farthest <= 10.f + 1.f); // its radius, and a step past a goal on its edge
	CHECK(farthest > 2.f);
}

TEST_CASE("village-walkers: a wanderer's goals are never in deep water") {
	World w({{"linas", 60.f, 60.f, 12.f, {}, 1}});
	// The east half under 3 m of water: too deep to wade.
	for (int j = 0; j < 64; j++)
		for (int i = 31; i < 64; i++)
			w.region.heights[static_cast<size_t>(j * 64 + i)] = -3.f;
	w.region.text.water = 0.f;
	w.walkers = Walkers(w.region, w.tables, w.decor, 5);
	w.run(partyAt(10.f, 10.f), 120.f, [&] {
		const Walker& v = w.walkers.all[0];
		CHECK(v.x < 62.f + 1.f); // the shore's cells and a body's width
		if (v.state == WalkerState::Walk)
			CHECK(v.goalX < 62.f);
	});
}

TEST_CASE("village-walkers: a path walker goes to its points in turn, there and back") {
	World w({{"butrimas", 40.f, 40.f, 0.f, {{40.f, 50.f}, {50.f, 50.f}}, 1}});
	bool reachedEnd = false, cameBack = false;
	w.run(partyAt(10.f, 10.f), 90.f, [&] {
		const Walker& v = w.walkers.all[0];
		if (std::hypot(v.x - 50.f, v.z - 50.f) < 0.5f)
			reachedEnd = true;
		if (reachedEnd && std::hypot(v.x - 40.f, v.z - 40.f) < 0.5f)
			cameBack = true;
	});
	CHECK(reachedEnd);
	CHECK(cameBack);
}

TEST_CASE("village-walkers: it waits while the party stands in its way, never walks through it") {
	World w({{"butrimas", 40.f, 40.f, 0.f, {{40.f, 60.f}}, 1}});
	const PartySpot party = partyAt(40.f, 45.f); // on the way, 5 m south
	bool waited = false;
	w.run(party, 20.f, [&] {
		const Walker& v = w.walkers.all[0];
		waited = waited || v.state == WalkerState::Wait;
		CHECK(std::hypot(v.x - party.x, v.z - party.z) > WalkerTuning::RADIUS + BodyTuning::RADIUS);
	});
	CHECK(waited);
	CHECK(w.walkers.all[0].z < 45.f); // still on its side
	float south = 0.f; // the party gone: it goes on past where it stood
	w.run(partyAt(10.f, 10.f), 60.f, [&] { south = std::max(south, w.walkers.all[0].z); });
	CHECK(south > 55.f);
}

TEST_CASE("village-walkers: talked to, it turns to the party; the reach for talking") {
	World w({{"linas", 40.f, 40.f, 0.f, {}, 1}});
	const PartySpot party = partyAt(40.f, 42.f); // 2 m south of it
	w.walkers.talkTo(0, party);
	CHECK(std::remainder(w.walkers.all[0].yawDeg - 180.f, 360.f) == doctest::Approx(0.f).epsilon(0.01)); // south
	CHECK(w.walkers.inReach(party, 0.f) == 0); // the party looks north, at it
	CHECK(w.walkers.inReach(party, 180.f) == -1); // looking away
	CHECK(w.walkers.inReach(partyAt(40.f, 44.f), 0.f) == -1); // 4 m: out of reach
}

TEST_CASE("leitis-guards: a guard with a yaw keeps his watch: turned to the party in a talk, back once it has gone") {
	MapErrors errors("r.map");
	const RegionText t = parse("walker linas 40 40 yaw 225\nwalker butrimas 50 50\n", errors);
	CHECK(errors.empty());
	REQUIRE(t.walkers.size() == 2);
	CHECK(t.walkers[0].yaw == 225.f);
	CHECK(!t.walkers[1].yaw);
	World w(t.walkers);
	const Walker& guard = w.walkers.all[0];
	const auto off = [&guard](float yaw) { return std::abs(std::remainder(guard.yawDeg - yaw, 360.f)); };
	CHECK(off(225.f) < 1.f);
	const PartySpot party = partyAt(40.f, 38.f); // north of him
	w.walkers.talkTo(0, party);
	w.run(party, 10.f);
	CHECK(off(0.f) < 1.f); // it still stands there
	w.run(partyAt(40.f, 20.f), 10.f);
	CHECK(off(225.f) < 1.f);
	CHECK(guard.x == doctest::Approx(40.f));
}

TEST_CASE("village-walkers: they block the party: a box each, never stood on") {
	World w({{"linas", 40.f, 40.f, 0.f, {}, 1}});
	std::vector<Obstacle> boxes;
	w.walkers.addObstacles(boxes);
	REQUIRE(boxes.size() == 1);
	CHECK(boxes[0].box.height == doctest::Approx(1.7f));
	CHECK_FALSE(boxes[0].floor);
}

TEST_CASE("village-walkers: Q's target: the nearest walker in view, within the reach given, its distance") {
	World w({{"linas", 40.f, 40.f, 0.f, {}, 1}, {"butrimas", 40.f, 30.f, 0.f, {}, 1}});
	const PartySpot party = partyAt(40.f, 50.f); // south of both
	float distance = 0.f;
	CHECK(w.walkers.inView(party, 0.f, 30.f, 35.f, &distance) == 0); // the nearer one
	CHECK(distance == doctest::Approx(10.f - WalkerTuning::RADIUS - BodyTuning::RADIUS));
	CHECK(w.walkers.inView(party, 180.f, 30.f, 35.f, &distance) == -1); // looking away
	CHECK(w.walkers.inView(party, 0.f, 5.f, 35.f, &distance) == -1); // out of reach
}

// --- An archer's practice (plan archer-practice) ---

namespace {

PlacedWalker archer() {
	PlacedWalker w{.id = "linas", .x = 60.f, .z = 60.f};
	w.practice = {50.f, 60.f};
	return w;
}

} // namespace

TEST_CASE("archer-practice: the walker line's target; not for one that wanders") {
	MapErrors errors("r.map");
	const RegionText t = parse("walker linas 60 60 practice 50.5,60\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(t.walkers.size() == 1);
	REQUIRE(t.walkers[0].practice.has_value());
	CHECK(t.walkers[0].practice->first == doctest::Approx(50.5f));
	for (const char* bad :
		 {"radius 3 practice 50,60", "yaw 90 practice 50,60", "practice 50", "practice 50,60;40,60"}) {
		CAPTURE(bad);
		MapErrors wrong("r.map");
		parse(std::string("walker linas 60 60 ") + bad + "\n", wrong);
		CHECK_FALSE(wrong.empty());
	}
}

TEST_CASE("archer-practice: needs a decor at the target and an archer") {
	Tables tables;
	tables.npcs = {walkerRow("linas")};
	tables.npcs[0].fights = "guard";
	MonsterRow guard;
	guard.id = "guard";
	guard.shotRange = 20.f;
	tables.monsters = {guard};
	DecorRow target;
	target.id = "butt";
	tables.decor = {target};
	MapErrors errors("r.map");
	const RegionText good = parse("decor butt 50 60\nwalker linas 60 60 practice 50,60\n", errors);
	checkRegionIds(good, tables, errors);
	CHECK(errors.empty());
	SUBCASE("no decor") {
		checkRegionIds(parse("walker linas 60 60 practice 50,60\n", errors), tables, errors);
		CHECK_FALSE(errors.empty());
	}
	SUBCASE("no archer") {
		tables.monsters[0].shotRange = 0.f;
		checkRegionIds(good, tables, errors);
		CHECK_FALSE(errors.empty());
	}
}

TEST_CASE("archer-practice: he shoots a round, rests, shoots again; the arrows stick in the target and go") {
	World w({archer()});
	std::vector<int> rounds;
	float rest = 0.f, longest = 0.f;
	bool acting = false;
	int shots = 0, struck = 0;
	w.run(partyAt(100.f, 100.f), 180.f, [&] {
		for (const PracticeSound& s : w.walkers.takeSounds()) {
			(s.struck ? struck : shots)++;
			if (!s.struck)
				rounds.back()++;
		}
		const bool acts = w.walkers.all[0].state == WalkerState::Act;
		if (acts && !acting)
			rounds.push_back(0);
		acting = acts;
		rest = acts ? 0.f : rest + TICK;
		longest = std::max(longest, rest);
		for (const PracticeArrow& a : w.walkers.arrows())
			if (a.left <= 0.f) {
				CHECK(
					std::hypot(a.at[2] - 60.f, a.at[1] - WalkerTuning::FACE_HEIGHT) <=
					WalkerTuning::FACE_SCATTER + 0.02f
				);
				CHECK(a.at[0] == doctest::Approx(50.f + WalkerTuning::ARROW_OUT).epsilon(0.02));
			}
	});
	REQUIRE(rounds.size() >= 3);
	for (size_t k = 0; k + 1 < rounds.size(); k++) { // the last may be under way
		CHECK(rounds[k] >= WalkerTuning::ROUND_MIN);
		CHECK(rounds[k] <= WalkerTuning::ROUND_MAX);
	}
	CHECK(longest >= WalkerTuning::EASY_MIN - 0.1f);
	CHECK(shots - struck <= 1);
	CHECK(w.walkers.arrows().size() <= 7);
	CHECK(w.walkers.all[0].x == doctest::Approx(60.f));
}

TEST_CASE("archer-practice: nobody shot at: he holds while the party or a walker is in the line, and goes on after") {
	PlacedWalker other{.id = "butrimas", .x = 55.f, .z = 60.5f};
	const bool walker = [] {
		bool in = false;
		SUBCASE("the party") { in = false; }
		SUBCASE("a walker") { in = true; }
		return in;
	}();
	World w(walker ? std::vector{archer(), other} : std::vector{archer()});
	const PartySpot in = walker ? partyAt(100.f, 100.f) : partyAt(55.f, 60.8f);
	w.run(in, 20.f);
	CHECK(w.walkers.all[0].state == WalkerState::Act);
	CHECK(w.walkers.takeSounds().empty());
	if (walker)
		w.walkers.all[1].z = 70.f;
	w.run(partyAt(55.f, 70.f), 5.f);
	CHECK_FALSE(w.walkers.takeSounds().empty());
}

TEST_CASE("archer-practice: stepping into the line stops a drawn shot; a talk lowers the bow and turns him") {
	World w({archer()});
	const Walker& m = w.walkers.all[0];
	const PartySpot beside = partyAt(61.f, 62.f);
	for (int k = 0; k < 2000 && m.shot <= 0.f; k++)
		w.run(beside, TICK / 2.f);
	REQUIRE(m.shot > MonsterTuning::SHOT_AFTER);
	SUBCASE("the line") {
		w.run(partyAt(55.f, 60.f), 0.1f);
		CHECK(m.shot == 0.f);
		w.run(partyAt(55.f, 60.f), 3.f);
	}
	SUBCASE("a talk") {
		w.walkers.talkTo(0, beside);
		CHECK(m.shot == 0.f);
		CHECK(m.state == WalkerState::Stand);
		CHECK(m.yawDeg == doctest::Approx(yawToward(60.f, 60.f, 61.f, 62.f)));
		w.run(beside, WalkerTuning::AFTER_TALK - 1.f);
	}
	CHECK(w.walkers.takeSounds().empty());
}
