// Traps and secret doors (plan traps-secret-doors; src/rules/traps.h): the lines and their errors, the power against
// the difficulty, what is perceived, disarmed, set off once, the damage and its limits, a secret door, its face in the
// mesh, the save, an old save, the checker, the shipped ones.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/chests.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/traps.h"
#include "../../src/world/indoor_mesh.h"
#include "../../src/world/map_check.h"
#include "../../src/world/minimap.h"
#include "../../src/world/movers.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/trap_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include <array>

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

const Carries NO_KEYS = [](std::string_view) { return false; };

// Two rooms: a door in the straight wall between them (x 4 to 4.6, z 2 to 3.6), a plate in the first (x 1 to 2, z 5 to
// 6) under `lines`.
const std::string ROOMS = "indoor rooms\ntextures hearth_floor hearth_ceiling hearth_wall\nentrance in 1 0 1\n"
						  "sector room floor 0 ceil 3 poly 0,0 4,0 4,2 4,3.6 4,8 0,8 0,6 1,6 2,6 2,5 1,5 0,5\n"
						  "sector plate floor 0 ceil 3 poly 1,5 2,5 2,6 1,6\n"
						  "sector strip floor 0 ceil 3 poly 0,5 1,5 1,6 0,6\n"
						  "sector door floor 0 ceil 2.1 poly 4,2 4.6,2 4.6,3.6 4,3.6\n"
						  "sector cell floor 0 ceil 2.5 poly 4.6,0 9,0 9,5 4.6,5 4.6,3.6 4.6,2\n";
const std::string DOOR = "mover door ceil 0 2.1 speed 1 trigger use secret 6\n";
const std::string PLATE = "trap stones plate stones 6\n";

IndoorMap rooms(const std::string& lines, std::vector<std::string>& out) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(ROOMS + lines, errors);
	checkIndoor(map, shipped().tables, errors);
	out = errors.all();
	return map;
}

IndoorMap goodRooms(const std::string& lines) {
	std::vector<std::string> errors;
	IndoorMap map = rooms(lines, errors);
	REQUIRE_MESSAGE(errors.empty(), errors.front());
	return map;
}

bool has(const std::vector<std::string>& lines, const std::string& part) {
	return std::ranges::any_of(lines, [&](const std::string& l) { return l.contains(part); });
}
bool complains(const std::string& lines, const std::string& part) {
	std::vector<std::string> errors;
	rooms(lines, errors);
	return has(errors, part);
}

void teach(Character& c, Skill skill, Rank rank, int level) { c.skills[static_cast<size_t>(skill)] = {level, rank}; }

// The default party with neither skill.
Party plainParty() {
	Party party = defaultParty(shipped().party);
	for (Character& c : party.members)
		for (const Skill s : {Skill::Perception, Skill::DisarmTraps})
			c.skills[static_cast<size_t>(s)] = {};
	return party;
}

Body at(float x, float z, int sector = 0) {
	Body body;
	body.x = x;
	body.z = z;
	body.sector = sector;
	body.grounded = true;
	return body;
}

int numberOf(const TrapState& traps, const std::string& key) {
	for (size_t i = 0; i < traps.all().size(); i++)
		if (traps.all()[i].key == key)
			return static_cast<int>(i);
	return -1;
}

PlacedChest trapped(const std::string& kind, int difficulty) {
	PlacedChest c;
	c.id = "nook";
	c.trap = kind;
	c.trapDifficulty = difficulty;
	return c;
}

const SaveTables& saveTables() {
	static const SaveTables t{shipped().tables, shipped().party, MEDIA_DIR};
	return t;
}

} // namespace

TEST_CASE("traps-secret-doors: the lines: a chest's trap, a floor's, a secret door, and their errors") {
	MapErrors errors("m");
	const std::string chest = "chest a 1 0 2 level 1 trap needle 4 items 2 holds dagger";
	const std::optional<PlacedChest> c = readPlacedChest(splitMapLines(chest).at(0), true, errors);
	REQUIRE(c);
	CHECK(errors.empty());
	CHECK(c->trap == "needle");
	CHECK(c->trapDifficulty == 4);
	CHECK(c->items == 2);
	CHECK(c->holds == std::vector<std::string>{"dagger"});

	const IndoorMap map = goodRooms(DOOR + PLATE);
	CHECK(map.movers[0].secret == 6);
	REQUIRE(map.traps.size() == 1);
	CHECK(map.traps[0].sector == "plate");
	CHECK(map.traps[0].trap == "stones");
	CHECK(map.traps[0].difficulty == 6);

	CHECK(complains("chest a 1 0 2 level 1 trap needle\n", "needs KIND DIFFICULTY"));
	CHECK(complains("chest a 1 0 2 level 1 trap needle 21\n", "needs KIND DIFFICULTY"));
	CHECK(complains("chest a 1 0 2 level 1 trap teeth 3\n", "unknown trap 'teeth'"));
	CHECK(complains("trap a plate teeth 3\n", "unknown trap 'teeth'"));
	CHECK(complains("trap a plate stones 0\n", "a difficulty is 1 to 20"));
	CHECK(complains("trap a plate needle 3\n", "not one for a floor"));
	CHECK(complains("trap a nowhere stones 3\n", "unknown sector 'nowhere'"));
	CHECK(complains("trap a cell stones 3\n", "wider than the trap's plate"));
	CHECK(complains(PLATE + PLATE, "again"));
	CHECK(complains("water 0.2\n" + PLATE, "lies under the water"));
	CHECK(complains("mover door ceil 0 2.1 speed 1 trigger use secret 0\n", "a difficulty is 1 to 20"));
	CHECK(complains("mover door ceil 0 2.1 speed 1 trigger step secret 6\n", "with trigger use"));
	CHECK(complains("mover door ceil 0 2.1 speed 1 trigger use secret 6 return 5\n", "without a key and return"));
	CHECK(complains("mover door ceil 0 1.9 speed 1 trigger use secret 6\n", "opens 2.1 m high"));
}

TEST_CASE(
	"traps-secret-doors: the power at each rank against the difficulty; the party's best conscious one perceives"
) {
	Party party = plainParty();
	CHECK(perceptionPower(party) == 0);
	teach(party.members[1], Skill::Perception, Rank::Normal, 3);
	CHECK(perceptionPower(party) == 3);
	teach(party.members[2], Skill::Perception, Rank::Expert, 4);
	CHECK(perceptionPower(party) == 8);
	party.members[2].conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(perceptionPower(party) == 3);
	Character& c = party.members[0];
	CHECK_FALSE(canDisarm(c, 1));
	teach(c, Skill::DisarmTraps, Rank::Normal, 4);
	CHECK(canDisarm(c, 4));
	CHECK_FALSE(canDisarm(c, 5));
	teach(c, Skill::DisarmTraps, Rank::Expert, 4);
	CHECK(canDisarm(c, 8));
	CHECK_FALSE(canDisarm(c, 9));
	teach(c, Skill::DisarmTraps, Rank::Master, 7);
	CHECK(canDisarm(c, 20));
	teach(c, Skill::DisarmTraps, Rank::Grandmaster, 1);
	CHECK(canDisarm(c, 20));
}

TEST_CASE("traps-secret-doors: perceived near, in sight, by enough power; it stays seen; spent once") {
	const IndoorMap map = goodRooms(PLATE);
	Party party = plainParty();
	TrapState traps;
	traps.enter({}, {trapped("needle", 4)}, &map, shipped().tables);
	REQUIRE(traps.all().size() == 2);
	const auto needle = static_cast<size_t>(numberOf(traps, "chest:nook"));
	const auto stones = static_cast<size_t>(numberOf(traps, "floor:stones"));
	CHECK(traps.all()[stones].x == doctest::Approx(1.5f));
	CHECK(traps.all()[stones].z == doctest::Approx(5.5f));
	CHECK(traps.armed() == 2);
	const Body near = at(1.5f, 2.f);
	CHECK(traps.perceive(party, near, {}).empty()); // nobody has the skill
	teach(party.members[0], Skill::Perception, Rank::Normal, 4);
	CHECK(traps.perceive(party, near, [](float, float, float) { return false; }).empty()); // a wall between
	CHECK(traps.perceive(party, near, {}) == std::vector<size_t>{needle}); // the stones: too hard
	teach(party.members[0], Skill::Perception, Rank::Normal, 6);
	CHECK(traps.perceive(party, at(1.5f, 0.2f), {}).empty()); // too far
	CHECK(traps.inReach(at(1.5f, 4.f), 180.f) == -1); // not seen yet
	CHECK(traps.perceive(party, near, {}) == std::vector<size_t>{stones});
	CHECK(traps.perceive(party, near, {}).empty()); // once
	CHECK(traps.found() == 2);
	CHECK(traps.hint(needle) == "Chest: a poisoned needle in the lock (Space to disarm)");
	CHECK(traps.hint(stones) == "A loose stone plate, falling stones: Space to disarm");
	CHECK(traps.inReach(at(1.5f, 4.f), 180.f) == static_cast<int>(stones));
	CHECK(traps.inReach(at(1.5f, 4.f), 0.f) == -1); // behind
	CHECK(traps.inReach(at(1.5f, 3.f), 180.f) == -1); // too far

	const int plate = map.sectorIndex("plate");
	CHECK(traps.underfoot(at(1.5f, 5.5f, plate)) == static_cast<int>(stones));
	Body jump = at(1.5f, 5.5f, plate);
	jump.grounded = false;
	CHECK(traps.underfoot(jump) == -1);
	CHECK(traps.underfoot(at(0.5f, 5.5f, map.sectorIndex("strip"))) == -1); // round it
	traps.spend(stones);
	CHECK(traps.underfoot(at(1.5f, 5.5f, plate)) == -1);
	CHECK(traps.inReach(at(1.5f, 4.f), 180.f) == -1);
	CHECK(traps.ofChest(0) == static_cast<int>(needle));
	CHECK(traps.disarmText(needle, party.members[0]) == party.members[0].name + " disarms the poisoned needle");
	traps.spend(needle);
	CHECK(traps.ofChest(0) == -1);
	CHECK(traps.armed() == 0);
}

TEST_CASE("traps-secret-doors: the needle stings who opens, the others hit all; the perceptive take half") {
	const Tables& t = shipped().tables;
	const TrapRow& needle = *t.trap("needle");
	Party party = plainParty();
	for (Character& c : party.members)
		c.health = c.healthMax = 100;
	Rng rng(9);
	const std::string text = springTrap(t, shipped().party, party, needle, 4, 1, 0.0, rng);
	CHECK(party.members[0].health == 100);
	CHECK(party.members[2].health == 100);
	CHECK(party.members[1].health < 100);
	CHECK(party.members[1].health >= 88);
	CHECK(text.starts_with("Poisoned needle: " + party.members[1].name + " loses "));

	int whole = 0, half = 0;
	for (int i = 0; i < 200; i++) {
		Party sharp = plainParty();
		for (Character& c : sharp.members) {
			c.health = c.healthMax = 100;
			c.resist = {};
			c.flatResist = {};
		}
		teach(sharp.members[3], Skill::Perception, Rank::Normal, 6);
		springTrap(t, shipped().party, sharp, *t.trap("stones"), 6, 0, 0.0, rng);
		for (const Character& c : sharp.members)
			CHECK(c.health < 100);
		whole += 100 - sharp.members[0].health;
		half += 100 - sharp.members[3].health;
	}
	CHECK(half < whole * 6 / 10);
	CHECK(half > whole * 4 / 10);
}

TEST_CASE("traps-secret-doors: a resistance cuts it; it never kills; foul air leaves them weak") {
	const Tables& t = shipped().tables;
	TrapRow flame = *t.trap("flame");
	flame.damage = {.count = 0, .sides = 1, .bonus = 40};
	Rng rng(4);
	Party party = plainParty();
	for (Character& c : party.members)
		c.health = c.healthMax = 100;
	Buff resist;
	resist.spell = "fire_resistance";
	resist.effect = SpellEffect::Resist;
	resist.school = Skill::Fire;
	resist.amount = 50;
	resist.until = 1e9;
	party.members[2].buffs.push_back(resist);
	springTrap(t, shipped().party, party, flame, 5, 0, 0.0, rng);
	CHECK(100 - party.members[2].health <= 20);
	CHECK(100 - party.members[0].health > 20);
	for (Character& c : party.members)
		c.health = 1;
	flame.damage.bonus = 500;
	springTrap(t, shipped().party, party, flame, 5, 0, 0.0, rng);
	for (const Character& c : party.members) {
		CHECK(c.health <= 0);
		CHECK_FALSE(c.conditions.test(static_cast<size_t>(Condition::Dead)));
	}
	int weak = 0;
	for (int i = 0; i < 20; i++) {
		Party air = plainParty();
		const std::string text = springTrap(t, shipped().party, air, *t.trap("foul_air"), 8, 0, 0.0, rng);
		for (const Character& c : air.members)
			if (c.conditions.test(static_cast<size_t>(Condition::Weak))) {
				weak++;
				CHECK(text.contains("; " + c.name + " is weak"));
			}
	}
	CHECK(weak > 20);
}

TEST_CASE("traps-secret-doors: the worst roll takes at most a third of a full party's health at the dungeon's level") {
	const auto partyHealth = [](int level) {
		int sum = 0;
		for (Character c : defaultParty(shipped().party).members) {
			c.level = level;
			updateMaxima(shipped().party, c);
			sum += c.healthMax;
		}
		return sum;
	};
	const auto worst = [](const std::string& kind) {
		const TrapRow& row = *shipped().tables.trap(kind);
		return (row.damage.count * row.damage.sides + row.damage.bonus) * (row.party ? PARTY_SIZE : 1);
	};
	const int cave = partyHealth(1), deep = partyHealth(10);
	CAPTURE(cave);
	CAPTURE(deep);
	CHECK(worst("needle") <= cave / 3);
	for (const TrapRow& row : shipped().tables.traps) {
		CAPTURE(row.id);
		CHECK(worst(row.id) <= deep / 3);
	}
}

TEST_CASE("traps-secret-doors: a secret door: seen it says so, unseen it opens too, once and for good") {
	for (const bool seen : {true, false}) {
		CAPTURE(seen);
		IndoorMap map = goodRooms(DOOR);
		MapMovers movers(map);
		TrapState traps;
		traps.enter({}, {}, &map, shipped().tables);
		REQUIRE(traps.all().size() == 2); // both faces
		const Body body = at(3.f, 2.8f);
		Party party = plainParty();
		if (seen) {
			teach(party.members[0], Skill::Perception, Rank::Expert, 3);
			CHECK_FALSE(traps.perceive(party, body, {}).empty());
			CHECK(traps.found() == 1);
		}
		CHECK(movers.secretInReach(body, 270.f) == 0);
		CHECK(movers.secretInReach(body, 90.f) == -1);
		const int door = traps.seenDoor(0);
		CHECK((door >= 0) == seen);
		if (seen)
			CHECK(traps.hint(static_cast<size_t>(door)) == "A hollow wall: Space to open");
		CHECK(movers.use(body, 270.f, NO_KEYS).result == Triggered::Result::Moved);
		Body still = body;
		for (int i = 0; i < 30; i++)
			movers.update(still, 0.1f, NO_KEYS);
		CHECK(map.sector("door")->ceiling.height == doctest::Approx(2.1f));
		CHECK(movers.secretInReach(body, 270.f) == -1);
		CHECK(movers.use(body, 270.f, NO_KEYS).result == Triggered::Result::None); // never shut again
		CHECK(movers.states()[0].phase == MoverPhase::AtTo);
		traps.openedDoor(0);
		CHECK(traps.spent(0));
		CHECK(traps.found() == 1); // opened unseen: known from then on
	}
}

TEST_CASE("traps-secret-doors: a chest's use: a seen trap is disarmed first, an unseen or a forced one springs") {
	IndoorMap map = goodRooms("chest a 1 0 2 level 1 trap needle 2\nchest b 1 0 3 level 1\n");
	TrapState traps;
	traps.enter({}, map.chests, &map, shipped().tables);
	const auto trap = static_cast<size_t>(traps.ofChest(0));
	REQUIRE(traps.ofChest(0) >= 0);
	CHECK(traps.chestUse(0, true, false) == ChestUse::Spring); // nobody saw it
	CHECK(traps.chestUse(0, false, false) == ChestUse::Open); // locked: the lock says so, the needle waits
	Party party = plainParty();
	teach(party.members[0], Skill::Perception, Rank::Expert, 4);
	Body body;
	body.x = 1.5f;
	body.z = 3.f;
	CHECK_FALSE(traps.perceive(party, body, {}).empty());
	REQUIRE(traps.seen(trap));
	CHECK(traps.chestUse(0, true, false) == ChestUse::Disarm);
	CHECK(traps.chestUse(0, true, true) == ChestUse::Spring); // Shift
	CHECK(traps.chestUse(0, false, true) == ChestUse::Open);
	traps.spend(trap);
	CHECK(traps.chestUse(0, true, false) == ChestUse::Open); // the next use
	CHECK(traps.chestUse(1, true, false) == ChestUse::Open); // never had one
}

TEST_CASE("traps-secret-doors: the minimap leaves out what lies behind a secret door until it opens") {
	IndoorMap map = goodRooms(DOOR);
	const auto toneAt = [&](float x, float z) { // one cell
		return minimapTones(map, shipped().tables, {x, z, 1.f, 1}, 0.f).at(0);
	};
	const auto door = static_cast<size_t>(map.sectorIndex("door"));
	map.sectors[door].ceiling.height = 0.f;
	CHECK(toneAt(2.f, 2.f) != MapTone::None);
	CHECK(toneAt(4.3f, 2.8f) == MapTone::None);
	CHECK(toneAt(7.f, 2.f) == MapTone::None);
	map.sectors[door].ceiling.height = 2.1f;
	CHECK(toneAt(4.3f, 2.8f) != MapTone::None);
	CHECK(toneAt(7.f, 2.f) != MapTone::None);
	map.sectors[door].ceiling.height = 0.f;
	map.movers[0].secret.reset(); // a door as any other hides nothing
	CHECK(toneAt(7.f, 2.f) != MapTone::None);
}

TEST_CASE("traps-secret-doors: a door's face is turned into its room") {
	const IndoorMap map = goodRooms(DOOR);
	TrapState traps;
	traps.enter({}, {}, &map, shipped().tables);
	for (const TrapState::Thing& t : traps.all()) // from the first room (west) the face looks west, 270; else east, 90
		CHECK(std::remainder(t.yawDeg - (t.x < 4.3f ? 270.f : 90.f), 360.f) == doctest::Approx(0.f));
}

TEST_CASE("traps-secret-doors: shut, its face runs on in the wall's texture; open, the texture has gone up with it") {
	IndoorMap map = goodRooms(DOOR);
	// By vertex of the first room's east wall (x 4) at height y: its u less z over the texture's metres, its v less
	// y's.
	const auto checkWall = [&](float raised) {
		int found = 0;
		for (const SurfaceMesh& m : buildIndoorMesh(map))
			for (size_t i = 0; i < m.vertices.size(); i += SurfaceMesh::VERTEX_FLOATS) {
				const float* v = &m.vertices[i];
				if (v[0] != 4.f || v[3] != -1.f)
					continue;
				const bool face = v[2] >= 2.f && v[2] <= 3.6f && v[1] >= raised && raised > 0.f;
				found++;
				CHECK(v[6] == doctest::Approx(v[2] / TEXTURE_METRES));
				if (raised == 0.f || face)
					CHECK(
						(v[7] == doctest::Approx((v[1] - raised) / TEXTURE_METRES) ||
						 v[7] == doctest::Approx(v[1] / TEXTURE_METRES))
					);
			}
		CHECK(found >= 12);
	};
	map.sectors[static_cast<size_t>(map.sectorIndex("door"))].ceiling.height = 0.f;
	checkWall(0.f);
	map.sectors[static_cast<size_t>(map.sectorIndex("door"))].ceiling.height = 1.f;
	checkWall(1.f);
}

TEST_CASE("traps-secret-doors: saved and loaded; an old save of the dungeons has every trap armed and nothing seen") {
	GameState g = newGameState(shipped().party, defaultParty(shipped().party), {.mapDir = "pagirys"});
	g.maps["bog-cave"].traps = {{"chest:nook", {true, false}}, {"floor:stones", {true, true}}};
	SaveHead head;
	head.map = g.mapDir;
	std::string error;
	std::vector<std::string> warnings;
	const auto back = readSave(writeSave(g, head), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->maps.at("bog-cave").traps == g.maps.at("bog-cave").traps);

	std::string text;
	REQUIRE(readWholeFile("tests/saves/v1-dungeons.sav", text));
	const auto old = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(old, error);
	CHECK(warnings.empty());
	for (const char* name : {"bog-cave", "fire-proving-grounds"}) {
		CAPTURE(name);
		std::vector<std::string> errors;
		auto map = loadIndoor(Paths::findDir(CONTENT_DIR "maps", name), shipped().tables, errors);
		REQUIRE(map);
		const MapState& state = old->maps.at(name);
		TrapState traps;
		traps.enter(state, map->chests, &*map, shipped().tables);
		CHECK(traps.armed() >= 2);
		CHECK(traps.found() == 0);
		MapMovers movers(*map); // the secret door, unknown to the save, is shut; the stone door stands open
		movers.restore(state.movers);
		for (size_t i = 0; i < map->movers.size(); i++)
			CHECK((movers.states()[i].phase == MoverPhase::AtFrom) == map->movers[i].secret.has_value());
	}
}

TEST_CASE("traps-secret-doors: the checker: a quest's thing behind a secret door is an error, a chest is none") {
	const auto check = [](const std::string& lines) {
		CheckedMap map;
		map.dir = "maps/rooms";
		map.tables = &shipped().tables;
		map.indoor = goodRooms(lines);
		return checkMap(map, [](const std::string&) { return nullptr; }).errors;
	};
	CHECK(check(DOOR + "chest a 7 0 2 level 3\n").empty());
	CHECK(has(check(DOOR + "item proof_of_fire 7 0 2\n"), "but through a secret door"));
	CHECK(has(check(DOOR + "monster withered 7 0 1\n"), "but through a secret door"));
	CHECK(check(DOOR + "item proof_of_fire 2 0 2\n").empty());
}

TEST_CASE("traps-secret-doors: every shipped dungeon's traps and secret doors pass the checker") {
	int floors = 0, doors = 0, chests = 0;
	for (const char* name : {"bat-cave", "bog-cave", "fire-proving-grounds"}) {
		CAPTURE(name);
		CheckedMap map;
		map.dir = Paths::findDir(CONTENT_DIR "maps", name);
		map.tables = &shipped().tables;
		std::vector<std::string> errors;
		map.indoor = loadIndoor(map.dir, shipped().tables, errors);
		REQUIRE(errors.empty());
		for (const std::string& e : checkMap(map, [](const std::string&) { return nullptr; }).errors) {
			CAPTURE(e);
			CHECK((e.contains("the exit leads") || e.contains("the party wakes"))); // no other map is loaded here
		}
		TrapState traps;
		traps.enter({}, map.indoor->chests, &*map.indoor, shipped().tables);
		for (const TrapState::Thing& t : traps.all()) {
			floors += t.kind == TrapState::Kind::Floor ? 1 : 0;
			doors += t.kind == TrapState::Kind::Door ? 1 : 0;
			chests += t.kind == TrapState::Kind::Chest ? 1 : 0;
		}
	}
	CHECK(floors == 2);
	CHECK(doors == 4); // two, both faces of each
	CHECK(chests == 4);
}
