// The wolves' hunts (plan wolves-hunt-deer; src/world/monsters_hunt.cpp): they start and last only in the party's
// sight, end after their time, the pack rests; the party comes first. The shipped rows, on a meadow.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/combat.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr float TICK = 1.f / 30.f;
constexpr float SIDE = 256.f; // the meadow's
constexpr float MID = SIDE / 2.f;

const Tables& tables() {
	static const std::optional<Tables> loaded = [] {
		std::vector<std::string> errors;
		return loadTables(CONTENT_DIR "tables/", errors);
	}();
	REQUIRE(loaded);
	return *loaded;
}

PartySpot partyAt(float x, float z) { return {.x = x, .feet = 0.f, .z = z, .eye = BodyTuning::EYE_HEIGHT}; }

// Two wolves (0, 1) and, `gap` metres north of them, three hinds (2 to 4); nobody wanders. 0 health: every bite misses.
struct Hunt {
	Region region;
	OutdoorGround ground{region};
	Monsters monsters;
	Rng rng;
	int landed = 0;

	explicit Hunt(float gap = 14.f, std::uint64_t seed = 1) : rng(seed) {
		region.width = region.depth = static_cast<int>(SIDE / 2.f);
		region.heights.assign(static_cast<size_t>(region.width) * static_cast<size_t>(region.depth), 0.f);
		region.surfaces.assign(region.heights.size(), SurfaceKind::Grass);
		region.text.monsters = {
			{.id = "wolf", .x = MID, .z = MID, .count = 2, .radius = 2.f, .wander = 0.f},
			{.id = "deer", .x = MID, .z = MID - gap, .count = 3, .radius = 3.f, .wander = 0.f}
		};
		monsters = Monsters(MonsterGround(region), tables(), {}, 1);
		for (Monster& m : monsters.all) {
			m.radius = m.row->size * 0.3f;
			m.recovery = monsterRecovery(*m.row);
		}
	}
	// The bites at monsters roll as the game rolls them when `blows`.
	void run(const PartySpot& party, float seconds, bool blows = false) {
		const MonsterGround world(region);
		for (float t = 0.f; t < seconds; t += TICK)
			for (const MonsterEvent& e : monsters.update(world, ground, party, TICK, rng)) {
				if (e.kind != MonsterEvent::Kind::Bite || e.foe == THE_PARTY || !blows)
					continue;
				const MonsterRow& row = *at(e.monster).row;
				const bool hits = rollHit(row.attack, at(e.foe).row->armour, rng);
				landed += hits ? 1 : 0;
				monsters.hit(world, e.foe, hits ? rollDice(row.damage, rng) : 0, e.monster);
			}
	}
	Monster& at(int i) { return monsters.all[static_cast<size_t>(i)]; }
	Monster& wolf() { return at(0); }
	[[nodiscard]] int hunters() const { return static_cast<int>(std::ranges::count_if(monsters.all, hunting)); }
	[[nodiscard]] int dead() const {
		return static_cast<int>(std::ranges::count_if(monsters.all, [](const Monster& m) { return !m.alive(); }));
	}
};

const PartySpot WATCHING = partyAt(MID + 32.f, MID);

} // namespace

TEST_CASE("wolves-hunt-deer: the pack runs at a deer the party sees too, the herd flees; the party is left alone") {
	Hunt h;
	h.run(WATCHING, 0.5f);
	CHECK(h.hunters() == 2);
	CHECK(h.wolf().foe >= 2);
	CHECK(h.at(1).foe == h.wolf().foe);
	CHECK_FALSE(onParty(h.wolf()));
	h.run(WATCHING, 4.f);
	for (const int deer : {2, 3, 4})
		CHECK(h.at(deer).state == MonsterState::Flee);
}

TEST_CASE("wolves-hunt-deer: no hunt out of the party's sight, nor past the wolf's, nor at other prey") {
	SUBCASE("the party too far off") {
		Hunt h;
		h.run(partyAt(MID + MonsterTuning::HUNT_SEEN + 10.f, MID), 5.f);
		CHECK(h.hunters() == 0);
	}
	SUBCASE("a hill between") {
		Hunt h;
		for (int j = 0; j < h.region.depth; j++)
			for (int i = 70; i < 74; i++)
				h.region.heights[static_cast<size_t>(j * h.region.width + i)] = 20.f;
		h.run(WATCHING, 5.f);
		CHECK(h.hunters() == 0);
	}
	SUBCASE("the deer past the wolf's sight") {
		Hunt h(30.f);
		h.run(WATCHING, 5.f);
		CHECK(h.hunters() == 0);
	}
	SUBCASE("a stag") {
		Hunt h;
		for (const int i : {2, 3, 4})
			h.at(i).row = tables().monster("stag");
		h.run(WATCHING, 5.f);
		CHECK(h.hunters() == 0);
	}
	SUBCASE("the way the party looks does not count: unseen by the wolves it may watch too") {
		Hunt h;
		PartySpot party = WATCHING;
		party.unseen = true;
		h.run(party, 1.f);
		CHECK(h.hunters() == 2);
	}
}

TEST_CASE("wolves-hunt-deer: it ends when the party looks on no more, all go home, none dies unseen") {
	Hunt h;
	h.run(WATCHING, 1.f);
	REQUIRE(h.hunters() == 2);
	const PartySpot gone = partyAt(20.f, 240.f);
	h.run(gone, MonsterTuning::HUNT_UNSEEN - 0.5f);
	h.run(gone, 1.f, true);
	CHECK(h.hunters() == 0);
	h.run(gone, 60.f, true);
	CHECK(h.dead() == 0);
	for (const Monster& m : h.monsters.all) {
		CHECK(m.foe == THE_PARTY);
		CHECK(m.state == MonsterState::Idle);
	}
}

TEST_CASE("wolves-hunt-deer: over after its time at the latest, then the pack rests some minutes and hunts again") {
	Hunt h;
	h.run(WATCHING, 1.f);
	REQUIRE(h.hunters() == 2);
	h.run(WATCHING, MonsterTuning::HUNT_SECONDS);
	CHECK(h.hunters() == 0);
	h.run(WATCHING, MonsterTuning::HUNT_REST - 20.f);
	CHECK(h.hunters() == 0);
	int most = 0;
	for (int s = 0; s < 30; s++) {
		h.run(WATCHING, 1.f);
		most = std::max(most, h.hunters());
	}
	CHECK(most == 2);
}

TEST_CASE("wolves-hunt-deer: the party within 8 m, or a hit of its, turns the pack on it") {
	Hunt h;
	h.run(WATCHING, 1.f);
	REQUIRE(h.hunters() == 2);
	PartySpot party = WATCHING;
	SUBCASE("near") {
		party = partyAt(h.wolf().x + 6.f, h.wolf().z);
		h.run(party, 0.1f);
	}
	SUBCASE("a hit") {
		h.monsters.hit(MonsterGround(h.region), 0, 1);
		h.run(party, 0.1f);
	}
	CHECK(h.hunters() == 0);
	CHECK(onParty(h.at(0)));
	CHECK(onParty(h.at(1)));
}

TEST_CASE("wolves-hunt-deer: a bitten deer runs, whole or not, and is held back") {
	Hunt h;
	h.run(WATCHING, 0.5f);
	const int prey = h.wolf().foe;
	h.monsters.hit(MonsterGround(h.region), prey, 1, 0);
	CHECK(h.at(prey).state == MonsterState::Flee);
	CHECK(hasCondition(h.at(prey), MonsterCondition::Slowed));
}

TEST_CASE("wolves-hunt-deer: about one hunt in four kills") {
	constexpr int HUNTS = 200;
	int kills = 0;
	for (int k = 0; k < HUNTS; k++) {
		Hunt h(14.f, static_cast<std::uint64_t>(k) + 1);
		h.run(WATCHING, 30.f, true);
		kills += h.dead();
	}
	MESSAGE("kills in ", HUNTS, " hunts: ", kills);
	CHECK(kills > HUNTS * 15 / 100);
	CHECK(kills < HUNTS * 35 / 100);
}
