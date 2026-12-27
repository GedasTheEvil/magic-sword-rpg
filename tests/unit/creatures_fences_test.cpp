// Creatures and fences (plan creatures-fences): the walk grid knows the walls thinner than its cells, a way leads
// through a gap or ends at the fence; no push presses an animal through one, a chased one stays in its pen, one
// outside comes home by the gate; a hunter goes round, or stands where there is no way; a walker's round closes.
#include "../../external/doctest/doctest.h"
#include "../../src/world/collision.h"
#include "../../src/world/monsters.h"
#include "../../src/world/walk_grid.h"
#include "../../src/world/walkers.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

constexpr float TICK = 1.f / 60.f;
constexpr float WEST = 50.3f, EAST = 70.3f, NORTH = 50.3f, SOUTH = 64.3f; // the pen's fence lines, off the cells' edges
constexpr float NO_GAP = 0.f;

// A flat 128 x 128 m region at height 0, no water.
Region flat() {
	Region r;
	r.width = r.depth = 64;
	r.heights.assign(64 * 64, 0.f);
	r.surfaces.assign(64 * 64, SurfaceKind::Grass);
	return r;
}

// The pen: 2 m pieces 0.2 m thin and 1.1 m high; `gap`: the x of the piece left out of its south side.
std::vector<Obstacle> pen(float gap) {
	std::vector<Obstacle> all;
	const CollisionBox piece{1.f, 0.1f, 0.f, 0.f, 1.1f};
	for (float x = WEST + 1.f; x < EAST; x += 2.f) {
		all.push_back({piece, x, 0.f, NORTH, 0.f});
		if (std::abs(x - gap) > 0.5f)
			all.push_back({piece, x, 0.f, SOUTH, 180.f});
	}
	for (float z = NORTH + 1.f; z < SOUTH; z += 2.f) {
		all.push_back({piece, WEST, 0.f, z, 90.f});
		all.push_back({piece, EAST, 0.f, z, 270.f});
	}
	return all;
}

constexpr float GAP = WEST + 5.f; // a piece's middle

bool inPen(float x, float z) { return x > WEST && x < EAST && z > NORTH && z < SOUTH; }

MonsterRow row(const char* id, Temper temper) {
	MonsterRow r;
	r.id = r.name = r.family = id;
	r.hp = 1000;
	r.attack = 5;
	r.damage = {1, 4, 0};
	r.speed = 3.5f;
	r.temper = temper;
	r.nerve = Nerve::Reckless;
	r.sight = 30.f;
	r.reach = 1.5f;
	r.size = 2.5f;
	return r;
}

struct World {
	Region region = flat();
	Tables tables;
	std::vector<Obstacle> decor;
	Monsters monsters;
	OutdoorGround ground{region};
	Rng rng{9};

	World(const MonsterRow& r, float x, float z, std::vector<Obstacle> boxes) : decor(std::move(boxes)) {
		tables.monsters = {r};
		region.text.monsters = {{r.id, x, z}};
		monsters = Monsters(MonsterGround(region), tables, decor, 1);
		monsters.all[0].radius = 0.8f;
	}
	Monster& one() { return monsters.all[0]; }
	int update(const PartySpot& party) {
		const ObstacleGround on(ground, decor);
		int bites = 0;
		for (const MonsterEvent& e : monsters.update(MonsterGround(region), on, party, TICK, rng))
			bites += e.kind == MonsterEvent::Kind::Bite ? 1 : 0;
		return bites;
	}
	// The party runs after it for `seconds`, stopped by the same fences.
	template <typename Each> void chase(Body& party, float seconds, Each each) {
		const ObstacleGround on(ground, decor);
		for (float t = 0.f; t < seconds; t += TICK) {
			MoveInput in;
			in.forward = 1.f;
			in.run = true;
			in.yawDeg = yawToward(party.x, party.z, one().x, one().z);
			moveBody(on, party, in, TICK);
			update({party.x, party.feet, party.z, party.eye()});
			each();
		}
	}
};

PartySpot partyAt(float x, float z) { return {x, 0.f, z, BodyTuning::EYE_HEIGHT}; }

} // namespace

TEST_CASE("creatures-fences: the walk grid: a thin fence shuts the straight line and the way, a gap opens it") {
	const Region region = flat();
	const WalkGrid shut(region, pen(NO_GAP)), open(region, pen(GAP));
	const PlanPoint in{60.f, 57.f}, out{60.f, 75.f};
	CHECK(shut.straight(52.f, 52.f, 68.f, 62.f)); // inside it
	CHECK_FALSE(shut.straight(in.x, in.z, out.x, out.z));
	CHECK_FALSE(open.straight(in.x, in.z, out.x, out.z));
	const std::optional<PlanPoint> at = shut.shutAt(in.x, in.z, out.x, out.z);
	REQUIRE(at);
	CHECK(std::abs(at->z - SOUTH) < 1.5f);

	const std::vector<PlanPoint> way = open.path(in.x, in.z, out.x, out.z);
	CHECK(WalkGrid::reaches(way, out));
	PlanPoint last = in;
	for (size_t i = way.size(); i-- > 0;) { // each step of it clear of the fences
		CHECK(open.clearLine(last.x, last.z, way[i].x, way[i].z));
		last = way[i];
	}
	// Shut in: to the nearest place in the pen.
	const std::vector<PlanPoint> none = shut.path(in.x, in.z, out.x, out.z);
	CHECK_FALSE(WalkGrid::reaches(none, out));
	REQUIRE_FALSE(none.empty());
	CHECK(inPen(none.front().x, none.front().z));
	CHECK(none.front().z > SOUTH - 2.f);
}

TEST_CASE("creatures-fences: a 2 m gap has a way through it wherever it lies and however the fence is turned") {
	const Region region = flat();
	for (int turn = 0; turn < 90; turn += 15)
		for (float off = 0.f; off < 1.f; off += 0.25f) {
			CAPTURE(turn);
			CAPTURE(off);
			// Two long fences in a line through (60, 60), 2 m between their ends.
			const float a = static_cast<float>(turn) * 0.0174533f;
			std::vector<Obstacle> decor;
			for (const float side : {-1.f, 1.f})
				decor.push_back(
					{CollisionBox{60.f, 0.1f, 0.f, 0.f, 1.2f},
					 60.f + off + side * 61.f * std::cos(a),
					 0.f,
					 60.f + off - side * 61.f * std::sin(a),
					 static_cast<float>(turn)}
				);
			const WalkGrid grid(region, decor);
			const float nx = std::sin(a) * 6.f, nz = std::cos(a) * 6.f;
			const PlanPoint to{60.f + nx, 60.f + nz};
			CHECK(WalkGrid::reaches(grid.path(60.f - nx, 60.f - nz, to.x, to.z), to));
		}
}

TEST_CASE("creatures-fences: a horse chased in its pen stays in it, pressed at the fence and in the corners") {
	World w(row("horse", Temper::Timid), 60.f, 57.f, pen(NO_GAP));
	Body party;
	party.x = 64.f;
	party.z = 58.f;
	bool stayed = true;
	float turned = 0.f, yaw = 0.f;
	for (int blow = 0; blow < 20; blow++) {
		w.monsters.hit(MonsterGround(w.region), 0, 1);
		w.chase(party, 2.f, [&] {
			stayed = stayed && inPen(w.one().x, w.one().z);
			turned += std::abs(std::remainder(w.one().yawDeg - yaw, 360.f)) > 45.f ? 1.f : 0.f;
			yaw = w.one().yawDeg;
		});
	}
	CHECK(stayed);
	CHECK(turned < 60.f); // in 40 s: it does not turn to and fro at the fence
}

TEST_CASE("creatures-fences: an animal outside its pen comes home by the gap") {
	World w(row("horse", Temper::Timid), 60.f, 54.f, pen(GAP));
	w.one().x = 66.f; // bolted out, past the south fence
	w.one().z = 72.f;
	w.one().state = MonsterState::Home;
	for (float t = 0.f; t < 60.f; t += TICK)
		w.update(partyAt(120.f, 120.f));
	CHECK(w.one().state == MonsterState::Idle);
	CHECK(std::hypot(w.one().x - 60.f, w.one().z - 54.f) < MonsterTuning::HOME_SLACK + 0.1f);
}

TEST_CASE("creatures-fences: with no gap one going home stops at the fence and stands") {
	World w(row("horse", Temper::Timid), 60.f, 54.f, pen(NO_GAP));
	w.one().x = 60.f;
	w.one().z = 72.f;
	w.one().state = MonsterState::Home;
	for (float t = 0.f; t < 60.f; t += TICK) // round to the north side, the nearest to its place
		w.update(partyAt(120.f, 120.f));
	CHECK(w.one().halted);
	const float x = w.one().x, z = w.one().z, yaw = w.one().yawDeg;
	CHECK_FALSE(inPen(x, z));
	CHECK(std::abs(z - NORTH) < 2.f);
	for (float t = 0.f; t < 5.f; t += TICK)
		w.update(partyAt(120.f, 120.f));
	CHECK(std::hypot(w.one().x - x, w.one().z - z) < 0.01f);
	CHECK(w.one().yawDeg == doctest::Approx(yaw));
}

TEST_CASE("creatures-fences: a hunter goes round by the gap; with none it stands at the fence, facing the party") {
	const PartySpot party = partyAt(66.f, 74.f);
	World open(row("wolf", Temper::Hostile), 66.f, 55.f, pen(GAP));
	int bites = 0;
	for (float t = 0.f; t < 20.f; t += TICK)
		bites += open.update(party);
	CHECK(bites > 0);

	World shut(row("wolf", Temper::Hostile), 66.f, 55.f, pen(NO_GAP));
	bites = 0;
	for (float t = 0.f; t < 20.f; t += TICK) {
		bites += shut.update(party);
		REQUIRE(inPen(shut.one().x, shut.one().z));
	}
	CHECK(bites == 0);
	CHECK(shut.one().state == MonsterState::Chase); // it has not given up: it sees the party, which can shoot it
	CHECK(shut.one().halted);
	CHECK(
		std::abs(std::remainder(shut.one().yawDeg - yawToward(shut.one().x, shut.one().z, party.x, party.z), 360.f)) <
		1.f
	);
}

TEST_CASE("creatures-fences: one held off its way by another that stands there goes on past it") {
	World w(row("horse", Temper::Timid), 60.f, 80.f, {});
	w.region.text.monsters.push_back({"horse", 80.f, 80.4f});
	w.region.text.monsters.back().yaw = 0.f; // in its shafts: nothing pushes it
	w.decor = {{CollisionBox{0.1f, 6.f, 0.f, 0.f, 1.1f}, 78.f, 0.f, 87.f, 0.f}};
	w.monsters = Monsters(MonsterGround(w.region), w.tables, w.decor, 1);
	for (Monster& m : w.monsters.all)
		m.radius = 0.8f;
	w.one().x = 90.f;
	w.one().z = 84.f;
	w.one().state = MonsterState::Home;
	for (float t = 0.f; t < 60.f; t += TICK)
		w.update(partyAt(20.f, 20.f));
	CHECK(w.one().state == MonsterState::Idle);
}

TEST_CASE("creatures-fences: a walker's round closes through a gap, a wanderer by a fence never stands pushing at it") {
	Region region = flat();
	Tables tables;
	for (const char* id : {"linas", "butrimas"}) {
		NpcRow r;
		r.id = r.name = r.model = r.texture = id;
		r.size = 1.7f;
		r.speed = 1.5f;
		tables.npcs.push_back(r);
	}
	const std::vector<Obstacle> decor = pen(GAP);
	region.text.walkers = {{"linas", 62.f, 60.f, 0.f, {{62.f, 70.f}}, 1}, {"butrimas", 66.f, 53.f, 5.f, {}, 2}};
	Walkers walkers(region, tables, decor, 3);
	const OutdoorGround base(region);
	const ObstacleGround ground(base, decor);
	bool there = false, back = false;
	float pushing = 0.f, longest = 0.f;
	for (float t = 0.f; t < 240.f; t += TICK) {
		const float x = walkers.all[1].x, z = walkers.all[1].z;
		walkers.update(region, ground, partyAt(10.f, 10.f), TICK);
		const Walker& path = walkers.all[0];
		const Walker& wanderer = walkers.all[1];
		there = there || std::hypot(path.x - 62.f, path.z - 70.f) < 0.5f;
		back = back || (there && std::hypot(path.x - 62.f, path.z - 60.f) < 0.5f);
		const bool still = wanderer.state == WalkerState::Walk && std::hypot(wanderer.x - x, wanderer.z - z) < 0.001f;
		pushing = still ? pushing + TICK : 0.f;
		longest = std::max(longest, pushing);
	}
	CHECK(there);
	CHECK(back);
	CHECK(longest < 1.5f);
}

TEST_CASE("creatures-fences: the party presses none over a cliff's edge") {
	World w(row("ox", Temper::Peaceful), 58.f, 60.f, {});
	for (int j = 0; j < w.region.depth; j++)
		for (int i = 32; i < w.region.width; i++) // 10 m down from x 62 to 64
			w.region.heights[static_cast<size_t>(j * w.region.width + i)] = -10.f;
	w.monsters = Monsters(MonsterGround(w.region), w.tables, w.decor, 1);
	w.one().radius = 0.8f;
	for (float x = 56.5f; x < 61.5f; x += TICK) // it walks into its flank
		w.update(partyAt(x, 60.01f));
	CHECK(w.one().x > 60.f);
	CHECK(w.one().x < 62.01f);
	CHECK(w.one().y == doctest::Approx(0.f));
}
