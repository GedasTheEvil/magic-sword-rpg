// Plan animal-sounds: who calls when (AnimalVoices), the `voice` column, the files behind it.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/soundscape_mix.h"
#include "../../src/world/animal_voices.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace {

MonsterRow rowOf(const char* name, float gap, VoiceHours hours, float heard) {
	MonsterRow row;
	row.id = name;
	row.voice = {.name = name, .gap = gap, .hours = hours, .heard = heard};
	return row;
}

Monster at(const MonsterRow& row, float x, float z = 0.f) {
	Monster m;
	m.row = &row;
	m.x = x;
	m.z = z;
	return m;
}

// The calls of `seconds` at 20 updates a second.
std::vector<AnimalCall>
callsOver(AnimalVoices& voices, const std::vector<Monster>& all, const AnimalHearing& party, int seconds) {
	std::vector<AnimalCall> out;
	for (int i = 0; i < seconds * 20; i++) {
		const std::vector<AnimalCall> now = voices.update(all, party, 0.05f);
		out.insert(out.end(), now.begin(), now.end());
	}
	return out;
}

} // namespace

TEST_CASE("animal voices: a flock shares one timer, about one call a gap, by any of them") {
	const MonsterRow hen = rowOf("hen", 8.f, VoiceHours::Always, 25.f);
	const std::vector<Monster> flock{at(hen, 1.f), at(hen, 2.f), at(hen, 3.f), at(hen, 4.f), at(hen, 5.f)};
	AnimalVoices voices(1);
	const std::vector<AnimalCall> calls = callsOver(voices, flock, {}, 1600);
	CHECK(calls.size() > 160);
	CHECK(calls.size() < 240);
	for (int i = 0; i < std::ssize(flock); i++)
		CHECK(std::ranges::count(calls, i, &AnimalCall::monster) > 10);
	CHECK(std::ranges::none_of(calls, &AnimalCall::flees));
}

TEST_CASE("animal voices: the same seed calls the same") {
	const MonsterRow hen = rowOf("hen", 8.f, VoiceHours::Always, 25.f);
	const std::vector<Monster> flock{at(hen, 1.f), at(hen, 2.f)};
	AnimalVoices a(5), b(5);
	const std::vector<AnimalCall> first = callsOver(a, flock, {}, 100), second = callsOver(b, flock, {}, 100);
	REQUIRE(first.size() == second.size());
	for (size_t i = 0; i < first.size(); i++) {
		CHECK(first[i].monster == second[i].monster);
		CHECK(first[i].pick == second[i].pick);
	}
}

TEST_CASE("animal voices: only a calm, living one within hearing calls") {
	const MonsterRow cow = rowOf("cow", 4.f, VoiceHours::Always, 40.f);
	std::vector<Monster> all{at(cow, 10.f)};
	const auto count = [&] {
		AnimalVoices voices(2);
		return callsOver(voices, all, {}, 60).size();
	};
	CHECK(count() > 5);
	all[0].x = 41.f;
	CHECK(count() == 0);
	all[0].x = 10.f;
	for (const MonsterState s : {MonsterState::Dead, MonsterState::Chase, MonsterState::Flee, MonsterState::Attack}) {
		all[0].state = s;
		CHECK(count() == 0);
	}
	all[0].state = MonsterState::Wander;
	CHECK(count() > 5);
	all[0].aloft = true;
	CHECK(count() == 0);
}

TEST_CASE("animal voices: birds by day, wolves by night, none while the world stands still") {
	const MonsterRow crow = rowOf("crow", 4.f, VoiceHours::Day, 60.f);
	const MonsterRow wolf = rowOf("wolf", 4.f, VoiceHours::Night, 400.f);
	const std::vector<Monster> all{at(crow, 10.f), at(wolf, 200.f)};
	AnimalVoices voices(3);
	const auto byDay = callsOver(voices, all, {.night = false}, 60),
			   byNight = callsOver(voices, all, {.night = true}, 60);
	CHECK(byDay.size() > 5);
	CHECK(byNight.size() > 5);
	CHECK(std::ranges::all_of(byDay, [](const AnimalCall& c) { return c.monster == 0; }));
	CHECK(std::ranges::all_of(byNight, [](const AnimalCall& c) { return c.monster == 1; }));
	for (int i = 0; i < 1000; i++)
		CHECK(voices.update(all, {}, 0.f).empty());
}

TEST_CASE("animal voices: a flock that takes to flight cries once, again when it flees anew") {
	const MonsterRow hen = rowOf("hen", 1000.f, VoiceHours::Always, 25.f);
	std::vector<Monster> all{at(hen, 1.f), at(hen, 2.f), at(hen, 60.f)};
	AnimalVoices voices(4);
	const auto step = [&] { return voices.update(all, {}, 0.05f); };
	CHECK(step().empty());
	all[2].state = MonsterState::Flee; // out of hearing
	CHECK(step().empty());
	all[0].state = all[1].state = MonsterState::Flee;
	const std::vector<AnimalCall> cry = step();
	REQUIRE(cry.size() == 1);
	CHECK(cry[0].flees);
	CHECK(callsOver(voices, all, {}, 5).empty());
	all[1].state = MonsterState::Idle;
	CHECK(step().empty());
	all[1].state = MonsterState::Flee;
	CHECK(step().size() == 1);
	// A map entered with one already in flight: no cry.
	voices.enter();
	CHECK(step().empty());
}

TEST_CASE("heardFrom: a howl carries farther than the rest") {
	CHECK(heardFrom({}, 0.f, -200.f).gain == 0.f);
	CHECK(heardFrom({}, 0.f, -200.f, 400.f).gain == doctest::Approx(0.254f).epsilon(0.01));
	CHECK(heardFrom({}, 0.f, -2.f, 400.f).gain == 1.f);
}

TEST_CASE("the voice column: every animal of the maps has its sounds") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	int voiced = 0;
	for (const MonsterRow& row : tables->monsters) {
		const bool game = row.id == "deer" || row.id == "stag" || row.id == "fox"; // silent so far (forest-wildlife)
		if (row.clips == ClipSet::Animal && !game)
			CHECK_MESSAGE(!row.voice.name.empty(), row.id);
		if (row.voice.name.empty())
			continue;
		voiced++;
		const auto has = [&](const std::string& end) {
			const std::string file = Paths::find(MEDIA_DIR "sounds/monsters", row.voice.name + end + ".wav");
			return std::filesystem::is_regular_file(file);
		};
		CHECK_MESSAGE(has("_idle_1"), row.id);
		CHECK_MESSAGE(has("_idle_2"), row.id);
		if (row.shy > 0.f)
			CHECK_MESSAGE(has("_flee"), row.id);
	}
	CHECK(voiced >= 17); // plan cows-from-set: the trial cow's second row is gone
}

TEST_CASE("the voice column: its form, and rows of one voice alike") {
	const auto errorsOf = [](const std::string& first, const std::string& second) {
		MapErrors errors("m.tsv");
		(void)parseMonsters(
			"id\tname\tfamily\ttier\tmodel\tsize\thp\tdamage\tvoice\ncow\tCow\tcow\t1\tcow\t1\t5\t1d2\t" + first +
				"\ncow_red\tCow\tcow\t2\tcow\t1\t5\t1d2\t" + second + "\n",
			errors
		);
		return errors.all().size();
	};
	CHECK(errorsOf("cow 40 always 40", "cow 40 always 40") == 0);
	CHECK(errorsOf("cow 40 always 40", "") == 0);
	CHECK(errorsOf("cow 40 always 40", "cow 30 always 40") == 1);
	CHECK(errorsOf("", "cow 40 noon 40") == 1);
	CHECK(errorsOf("", "cow 40 day") == 1);
	CHECK(errorsOf("", "cow 0 day 40") == 1);
}

TEST_CASE("the voice column: the shipped hens and crows shy from the party, crying, and never fight") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	for (const char* id : {"hen", "crow"}) {
		CAPTURE(id);
		const MonsterRow* row = tables->monster(id);
		REQUIRE(row != nullptr);
		CHECK(row->temper == Temper::Timid);
		CHECK(row->shy > 0.f);
		CHECK_FALSE(row->voice.name.empty()); // its flee file: the case above
	}
	CHECK(tables->monster("crow")->flies);
}
