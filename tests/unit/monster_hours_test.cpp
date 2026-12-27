// Monsters stronger or weaker by the time of day (plan monster-time-of-day): the hours, indoors and out, the numbers of
// the shipped rows, the row that names none, what they notice and how they hit by the clock, the info box's lines.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/monster_info.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/collision.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monster_hours.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

const MonsterRow& rowOf(std::string_view id) {
	const MonsterRow* row = shipped().tables.monster(id);
	REQUIRE(row != nullptr);
	return *row;
}

constexpr MonsterHour NOON{DayPart::Noon, true}, NIGHT{DayPart::Night, true}, DUSK{DayPart::Dusk, true};
constexpr MonsterHour CAVE_NOON{DayPart::Noon, false}, CAVE_NIGHT{DayPart::Night, false};

bool sameAs(const MonsterRow& row, const MonsterHour& hour) {
	const MonsterStrength s = strengthAt(row, hour);
	return s.senses == 1.f && s.attack == row.attack && s.damage == row.damage && s.shot == row.shot;
}

// The clock's minutes on day 1 (25 May: the sun up from about 5 to 21).
constexpr double MIDNIGHT = 0.0, MIDDAY = 12.0 * 60.0;

// A shipped monster on a flat meadow, `metres` north of the party.
struct Meadow {
	Region region;
	Tables tables = shipped().tables;
	Party party = defaultParty(shipped().party);
	Body body;
	std::vector<Obstacle> decor;
	ModelInfo info;
	FightState fight{1};
	std::vector<std::string> errors;
	double minutes;

	Meadow(const char* id, float metres, double clock) : minutes(clock) {
		region.width = region.depth = 64;
		region.heights.assign(64 * 64, 0.f);
		region.surfaces.assign(64 * 64, SurfaceKind::Grass);
		region.text.monsters = {{.id = id, .x = 64.f, .z = 64.f - metres}};
		body.x = 64.f;
		body.z = 64.f;
		fight.enter(
			MonsterGround(region),
			tables,
			decor,
			MapState{},
			[this](const MonsterRow&, std::vector<std::string>&) { return &info; },
			errors
		);
	}
	FightParty who() {
		FightParty p{&tables, &shipped().party, &party, &body, 0.f};
		p.minutes = minutes;
		return p;
	}
	void step() {
		const OutdoorGround ground(region);
		fight.update(ObstacleGround(ground, decor), who(), 1.f / 60.f);
	}
	// The damage of its bites that landed, and how many of `bites` did.
	struct Blows {
		int landed = 0, damage = 0;
	};
	Blows blows(int bites) {
		Blows out;
		for (int i = 0; i < bites; i++) {
			int before = 0, after = 0;
			for (Character& c : party.members)
				before += c.health = c.healthMax;
			fight.strike(who(), 0);
			for (const Character& c : party.members)
				after += c.health;
			out.landed += after < before ? 1 : 0;
			out.damage += before - after;
		}
		return out;
	}
};

} // namespace

TEST_CASE("monster-time-of-day: the hours by the clock; daylight only under the open sky, dawn is a dusk") {
	CHECK(isNow(HourOf::Night, NIGHT));
	CHECK(isNow(HourOf::Night, CAVE_NIGHT));
	CHECK_FALSE(isNow(HourOf::Night, DUSK));
	for (const DayPart part : {DayPart::Morning, DayPart::Noon, DayPart::Evening}) {
		CHECK(isNow(HourOf::Day, {part, true}));
		CHECK(isNow(HourOf::Day, {part, false}));
		CHECK(isNow(HourOf::Daylight, {part, true}));
		CHECK_FALSE(isNow(HourOf::Daylight, {part, false}));
	}
	for (const DayPart part : {DayPart::Dawn, DayPart::Dusk}) {
		CHECK(isNow(HourOf::Dusk, {part, true}));
		CHECK_FALSE(isNow(HourOf::Day, {part, true}));
		CHECK_FALSE(isNow(HourOf::Daylight, {part, true}));
	}
	CHECK(monsterHour(MIDNIGHT, true).part == DayPart::Night);
	CHECK(monsterHour(MIDDAY, true).part == DayPart::Morning);
	CHECK(monsterHour(MINUTES_PER_DAY + 13 * 60.0, true).part == DayPart::Noon); // the next day
}

TEST_CASE("monster-time-of-day: a row that names no hours is the same at all of them") {
	int same = 0;
	for (const MonsterRow& m : shipped().tables.monsters) {
		if (m.stronger.when != HourOf::Never || m.weaker.when != HourOf::Never)
			continue;
		CAPTURE(m.id);
		same++;
		for (int part = 0; part <= static_cast<int>(DayPart::Night); part++)
			for (const bool sky : {true, false})
				CHECK(sameAs(m, {static_cast<DayPart>(part), sky}));
	}
	CHECK(same > 0);
}

TEST_CASE("monster-time-of-day: wolves and the dead stronger at night, bats weaker by day, the dead in daylight") {
	for (const char* id : {"wolf", "wolf_grey", "wolf_leader"}) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		CHECK(strengthAt(row, NIGHT).attack > row.attack);
		CHECK(strengthAt(row, NIGHT).senses > 1.f);
		CHECK(strengthAt(row, NIGHT).damage.bonus > row.damage.bonus);
		CHECK(sameAs(row, NOON));
		CHECK(sameAs(row, DUSK));
	}
	for (const char* id : {"drowned", "drowned_walker", "drowned_ghost", "withered", "withered_keeper"}) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		CHECK(strengthAt(row, NIGHT).attack > row.attack);
		CHECK(strengthAt(row, CAVE_NIGHT).attack > row.attack); // they know the hour under the earth
		CHECK(strengthAt(row, NOON).attack < row.attack);
		CHECK(strengthAt(row, NOON).senses < 1.f);
		CHECK(sameAs(row, CAVE_NOON)); // no daylight there
		CHECK(sameAs(row, DUSK));
	}
	for (const char* id : {"bat", "bat_giant", "bat_vampire"}) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		CHECK(strengthAt(row, NOON).attack < row.attack);
		CHECK(strengthAt(row, CAVE_NOON).attack < row.attack); // it sleeps there by day
		CHECK(sameAs(row, NIGHT));
	}
}

TEST_CASE("monster-time-of-day: the steps, rounded; the damage on the bonus, never below 0") {
	MonsterRow row;
	row.attack = 8;
	row.damage = {2, 4, 0}; // 5 on average
	row.shot = {4, 6, 0}; // 14
	row.shotRange = 10.f;
	row.stronger = {HourOf::Night, {30, 20, 15}};
	row.weaker = {HourOf::Day, {-25, -20, -90}};
	const MonsterStrength night = strengthAt(row, NIGHT);
	CHECK(night.senses == doctest::Approx(1.3f));
	CHECK(night.attack == 10); // 9.6
	CHECK(night.damage == Dice{2, 4, 1}); // 0.75
	CHECK(night.shot == Dice{4, 6, 2}); // 2.1
	const MonsterStrength day = strengthAt(row, NOON);
	CHECK(day.senses == doctest::Approx(0.75f));
	CHECK(day.attack == 6); // 6.4
	CHECK(day.damage == Dice{2, 4, -2}); // -4.5, but its least roll is 0
}

TEST_CASE("monster-time-of-day: a wolf notices the party from farther at night, by the fight's clock") {
	// Between a wolf's sight by day (18 m) and at night (23).
	Meadow night("wolf", 21.f, MIDNIGHT), day("wolf", 21.f, MIDDAY);
	night.step();
	day.step();
	CHECK(onParty(night.fight.monsters()[0]));
	CHECK_FALSE(onParty(day.fight.monsters()[0]));
	day.minutes = MIDNIGHT + MINUTES_PER_DAY; // the night falls on the same one
	day.step();
	CHECK(onParty(day.fight.monsters()[0]));
}

TEST_CASE("monster-time-of-day: a drowned man rises from farther at night, only close by in daylight") {
	const auto rises = [](float metres, double clock) {
		Meadow m("drowned", metres, clock);
		m.step();
		return m.fight.monsters()[0].state == MonsterState::Rise;
	};
	// Its `rise` is 9 m from edge to edge: 11.7 at night, 6.75 by day.
	CHECK(rises(11.5f, MIDNIGHT));
	CHECK_FALSE(rises(11.5f, MIDDAY));
	CHECK_FALSE(rises(9.f, MIDDAY));
	CHECK(rises(6.f, MIDDAY));
}

TEST_CASE("monster-time-of-day: at night a wolf's bites land more often and hurt more") {
	Meadow night("wolf", 2.f, MIDNIGHT), day("wolf", 2.f, MIDDAY);
	const Meadow::Blows dark = night.blows(4000), light = day.blows(4000);
	CHECK(dark.landed > light.landed);
	REQUIRE(light.landed > 0);
	CHECK(
		static_cast<float>(dark.damage) / static_cast<float>(dark.landed) >
		static_cast<float>(light.damage) / static_cast<float>(light.landed) + 0.5f
	);
}

TEST_CASE("monster-time-of-day: the info box names the hours from expert, and tells the hour's numbers") {
	const auto value = [](const MonsterInfo& info, const char* label) -> std::string {
		const auto at = std::ranges::find(info.numbers, label, &MonsterInfoLine::label);
		return at == info.numbers.end() ? "no line" : at->value;
	};
	const MonsterRow& ghost = rowOf("drowned_ghost");
	const MonsterInfo night = monsterInfo(ghost, ghost.name, ghost.hp, {}, NIGHT);
	const MonsterInfo day = monsterInfo(ghost, ghost.name, ghost.hp, {}, NOON);
	CHECK(value(night, "Stronger") == "at night");
	CHECK(value(night, "Weaker") == "in daylight");
	CHECK(value(day, "Stronger") == "at night"); // whatever the hour
	CHECK(value(night, "Attack") == std::to_string(strengthAt(ghost, NIGHT).attack));
	CHECK(value(night, "Attack") != value(day, "Attack"));
	CHECK(value(night, "Damage") == diceText(strengthAt(ghost, NIGHT).damage));
	CHECK(value(monsterInfo(rowOf("bat"), "Bat", 1, {}, NOON), "Weaker") == "by day");
	CHECK(value(monsterInfo(rowOf("bat"), "Bat", 1, {}, NOON), "Stronger") == "no line");
	CHECK(value(monsterInfo(rowOf("rat"), "Rat", 1, {}, NOON), "Weaker") == "no line");
	for (const auto& [rank, told] : {std::pair{Rank::Normal, "?"}, {Rank::Expert, "at night"}}) {
		MonsterInfo info = night;
		hideUnknown(info, rank, false);
		CHECK(value(info, "Stronger") == told);
	}
}

TEST_CASE("monster-time-of-day: the tables refuse one hour for both, an unknown one and a step the wrong way") {
	const auto monsters = [](const std::string& hours) {
		MapErrors errors("m.tsv");
		static_cast<void>(parseMonsters(
			"id\tname\tfamily\ttier\tmodel\tsize\thp\tdamage\tstronger\tweaker\n"
			"rat\tRat\trat\t1\trat\t1\t1\t1\t" +
				hours + "\n",
			errors
		));
		return errors.empty();
	};
	CHECK(monsters("night\tday"));
	CHECK(monsters("\tdusk"));
	CHECK_FALSE(monsters("night\tnight"));
	CHECK_FALSE(monsters("day\tdaylight"));
	CHECK_FALSE(monsters("noon\t"));
	const auto steps = [](const std::string& rows) {
		MapErrors errors("h.tsv");
		static_cast<void>(parseMonsterHours("id\tsight\tattack\tdamage\n" + rows, errors));
		return errors.empty();
	};
	CHECK(steps("stronger\t30\t20\t15\nweaker\t-25\t-20\t-15\n"));
	CHECK_FALSE(steps("stronger\t30\t20\t15\n"));
	CHECK_FALSE(steps("stronger\t30\t20\t15\nstronger\t30\t20\t15\n"));
	CHECK_FALSE(steps("stronger\t-30\t20\t15\nweaker\t-25\t-20\t-15\n"));
	CHECK_FALSE(steps("stronger\t30\t20\t15\nweaker\t25\t-20\t-15\n"));
}
