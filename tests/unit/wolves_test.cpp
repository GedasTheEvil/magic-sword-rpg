// The forest's wolves (plan wolves): the family's three tiers, their packs in Pagirys and by Kernavė's north road far
// from what a new party does there, and the howl: once for a pack, by the first that notices the party.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/collision.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monster_hours.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/monster_row.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> read = loadTables(TABLES_DIR, errors);
		REQUIRE(read.has_value());
		return *std::move(read);
	}();
	return t;
}

const MonsterRow& rowOf(std::string_view id) {
	const auto at = std::ranges::find(tables().monsters, id, &MonsterRow::id);
	REQUIRE(at != tables().monsters.end());
	return *at;
}

Region regionOf(const char* name) {
	std::vector<std::string> errors;
	std::optional<Region> r = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), tables(), errors);
	REQUIRE(r.has_value());
	CHECK(errors.empty());
	return *std::move(r);
}

bool wolf(const PlacedMonster& m) { return rowOf(m.id).family == "wolf"; }

// How near to (x, z) a wolf of this group can come without having seen the party, and still see it, at night, when it
// sees farthest (plan monster-time-of-day).
float slack(const PlacedMonster& m, float x, float z) {
	const MonsterRow& row = rowOf(m.id);
	const float wander = m.wander.value_or(row.wander);
	return std::hypot(m.x - x, m.z - z) - m.radius - wander -
		   row.sight * strengthAt(row, {DayPart::Night, true}).senses;
}

} // namespace

TEST_CASE("wolves: one family, each tier bigger, harder and worth more than the last") {
	const MonsterRow& wolf = rowOf("wolf");
	const MonsterRow& grey = rowOf("wolf_grey");
	const MonsterRow& leader = rowOf("wolf_leader");
	for (const auto& [low, high] : {std::pair{&wolf, &grey}, std::pair{&grey, &leader}}) {
		CHECK(high->family == low->family);
		CHECK(high->tier == low->tier + 1);
		CHECK(high->size > low->size);
		CHECK(high->hp > low->hp);
		CHECK(high->attack > low->attack);
		CHECK(high->xp > low->xp);
	}
	CHECK(leader.animal);
}

TEST_CASE("wolves: in Pagirys no pack sees the start, a door, a walker or a forage spot; all stand in the forest") {
	const Region r = regionOf("pagirys");
	int groups = 0;
	for (const PlacedMonster& m : r.text.monsters) {
		if (!wolf(m))
			continue;
		groups++;
		CAPTURE(m.id);
		CAPTURE(m.x);
		CHECK(r.surfaceAt(m.x, m.z) == SurfaceKind::Forest);
		CHECK(slack(m, r.text.start->x, r.text.start->z) > 100.f);
		for (const RegionDoor& d : r.text.doors)
			CHECK(slack(m, d.x, d.z) > 10.f);
		for (const PlacedWalker& w : r.text.walkers)
			CHECK(slack(m, w.x, w.z) > 100.f);
		for (const PlacedForage& f : r.text.forage)
			CHECK(slack(m, f.x, f.z) > f.radius);
	}
	CHECK(groups == 6);
}

TEST_CASE("wolves: Kernavė's pack sees neither the bell nor the north road") {
	const Region r = regionOf("kernave");
	int groups = 0;
	for (const PlacedMonster& m : r.text.monsters) {
		if (!wolf(m))
			continue;
		groups++;
		CHECK(slack(m, 352.f, 60.f) > 20.f);
		for (int z = 0; z < 130; z += 2)
			for (int x = 290; x < 350; x += 2)
				if (r.surfaceAt(static_cast<float>(x), static_cast<float>(z)) == SurfaceKind::Road)
					CHECK(slack(m, static_cast<float>(x), static_cast<float>(z)) > 20.f);
	}
	CHECK(groups == 2);
}

TEST_CASE("wolves: the one that notices the party brings its pack along, not a far one, not another kind") {
	Region region;
	region.width = region.depth = 64;
	region.heights.assign(64 * 64, 0.f);
	region.surfaces.assign(64 * 64, SurfaceKind::Grass);
	region.text.monsters = {
		{.id = "wolf", .x = 64.f, .z = 48.f, .wander = 0.f}, // 16 m from the party: sees it
		{.id = "wolf_grey", .x = 64.f, .z = 40.f, .wander = 0.f}, // 24 m: does not
		{.id = "rat_giant", .x = 66.f, .z = 40.f, .wander = 0.f},
		{.id = "wolf", .x = 64.f, .z = 16.f, .wander = 0.f}, // 32 m from the first: out of its call
	};
	const std::vector<Obstacle> decor;
	const MonsterGround world(region);
	Monsters monsters(world, tables(), decor, 1);
	const OutdoorGround ground(region);
	PartySpot party;
	party.x = party.z = 64.f;
	party.eye = 1.7f;
	Rng rng{1};
	monsters.update(world, ground, party, 0.05f, rng);
	REQUIRE(monsters.all.size() == 4);
	CHECK(monsters.all[0].state == MonsterState::Chase);
	CHECK(monsters.all[1].state == MonsterState::Chase);
	CHECK(monsters.all[2].state != MonsterState::Chase);
	CHECK(monsters.all[3].state != MonsterState::Chase);
}

TEST_CASE("wolves: a pack that notices the party howls once") {
	Region region;
	region.width = region.depth = 64;
	region.heights.assign(64 * 64, 0.f);
	region.surfaces.assign(64 * 64, SurfaceKind::Grass);
	region.text.monsters = {
		{.id = "wolf", .x = 64.f, .z = 54.f, .count = 3, .radius = 3.f},
		{.id = "wolf_leader", .x = 66.f, .z = 52.f}
	};
	static const PartyTables partyTables = [] {
		std::vector<std::string> errors;
		return *loadPartyTables(TABLES_DIR, errors);
	}();
	Party party = defaultParty(partyTables);
	Body body;
	body.x = 64.f;
	body.z = 64.f;
	const ModelInfo info;
	const std::vector<Obstacle> decor;
	std::vector<std::string> errors;
	FightState fight{1};
	fight.enter(
		MonsterGround(region),
		tables(),
		decor,
		MapState{},
		[&](const MonsterRow&, std::vector<std::string>&) { return &info; },
		errors
	);
	const OutdoorGround ground(region);
	const ObstacleGround on(ground, decor);
	const FightParty who{&tables(), &partyTables, &party, &body, 0.f};
	int howls = 0;
	for (int i = 0; i < 60; i++) {
		fight.update(on, who, 1.f / 30.f);
		howls += static_cast<int>(std::ranges::count(fight.takeEvents(), FightEvent::Kind::Notice, &FightEvent::kind));
	}
	CHECK(howls == 1);
	CHECK(std::ranges::all_of(fight.monsters(), [](const Monster& m) {
		return m.state == MonsterState::Chase || m.state == MonsterState::Attack;
	}));
}
