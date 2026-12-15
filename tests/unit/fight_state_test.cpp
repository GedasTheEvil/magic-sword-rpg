// The fight's rules without the game (plan architecture-game-state: FightState, src/rules/fight_state.h; plan
// monster-combat): a kill shares experience and leaves a corpse, the corpse's gold goes to the purse, the kills are
// remembered per map, a blow acts and recovers, a row without a model leaves its monster gone; every sound and message
// comes back as an event.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <string>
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

MonsterRow ratRow() {
	MonsterRow row;
	row.id = "test-rat";
	row.name = "Rat";
	row.family = "rat";
	row.hp = 5;
	row.attack = 1;
	row.damage = {1, 2, 0};
	row.gold = {1, 1, 6}; // always 7
	row.xp = 40;
	row.speed = 3.f;
	row.temper = Temper::Peaceful;
	row.sight = 15.f;
	row.reach = 2.f;
	row.size = 1.f;
	return row;
}

// A flat region with one rat 1.5 m north of the party; the default party at its middle, looking north.
struct Field {
	Region region;
	Tables tables = shipped().tables;
	Party party = defaultParty(shipped().party);
	Body body;
	std::vector<Obstacle> decor;
	ModelInfo info; // the rat's model: unit size
	FightState fight{1};
	std::vector<std::string> errors;

	Field() {
		region.width = region.depth = 64;
		region.heights.assign(64 * 64, 0.f);
		region.surfaces.assign(64 * 64, SurfaceKind::Grass);
		tables.monsters = {ratRow()};
		region.text.monsters = {{.id = "test-rat", .x = 64.f, .z = 62.5f}};
		body.x = 64.f;
		body.z = 64.f;
	}
	FightState::ShapeOf shapes() {
		return [this](const MonsterRow&, std::vector<std::string>&) { return &info; };
	}
	FightParty who() { return {&tables, &shipped().party, &party, &body, 0.f}; }
	void enter(const std::string& map) { fight.enter(MonsterGround(region), tables, decor, map, shapes(), errors); }
};

bool has(const std::vector<FightEvent>& events, FightEvent::Kind kind) {
	return std::ranges::any_of(events, [&](const FightEvent& e) { return e.kind == kind; });
}

bool says(const std::vector<FightEvent>& events, const std::string& part) {
	return std::ranges::any_of(events, [&](const FightEvent& e) {
		return e.kind == FightEvent::Kind::Message && e.text.find(part) != std::string::npos;
	});
}

} // namespace

TEST_CASE("architecture-game-state: FightState places the region's monsters, one per row with a model") {
	Field f;
	f.enter("field");
	CHECK(f.errors.empty());
	CHECK(f.fight.alive() == 1);
	CHECK(f.fight.corpses() == 0);
	CHECK(f.fight.monsters().size() == 1);
	CHECK(f.fight.shown()[0].info == &f.info);
}

TEST_CASE("architecture-game-state: a monster whose row has no model is gone, the error kept") {
	Field f;
	f.fight.enter(
		MonsterGround(f.region),
		f.tables,
		f.decor,
		"field",
		[](const MonsterRow& row, std::vector<std::string>& errors) -> const ModelInfo* {
			errors.push_back("no model " + row.model);
			return nullptr;
		},
		f.errors
	);
	CHECK(f.errors.size() == 1);
	CHECK(f.fight.alive() == 0);
	CHECK(f.fight.gone(0));
}

TEST_CASE("architecture-game-state: a kill leaves a corpse, its death an event, the experience shared") {
	Field f;
	f.enter("field");
	const int before = f.party.members[0].experience;
	f.fight.killNearest(f.who());
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(has(events, FightEvent::Kind::Die));
	CHECK(says(events, "Rat dies"));
	CHECK(f.fight.alive() == 0);
	CHECK(f.fight.corpses() == 1);
	CHECK(f.party.members[0].experience > before);
	CHECK(f.fight.takeEvents().empty()); // taken once
}

TEST_CASE("architecture-game-state: the corpse in reach is looted into the purse, then gone") {
	Field f;
	f.enter("field");
	f.fight.killNearest(f.who());
	CHECK(f.fight.corpseInReach(f.who()) == -1); // dying: not yet a corpse
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (int i = 0; i < 120; i++) // its death clip's 1.5 s and more
		f.fight.update(on, f.who(), 1.f / 60.f);
	const int corpse = f.fight.corpseInReach(f.who());
	REQUIRE(corpse == 0);
	const int gold = f.party.gold;
	f.fight.loot(f.who(), corpse);
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(f.party.gold == gold + 7);
	CHECK(has(events, FightEvent::Kind::Coins));
	CHECK(says(events, "7 gold from the Rat"));
	CHECK(f.fight.corpses() == 0);
	CHECK(f.fight.corpseInReach(f.who()) == -1);
}

TEST_CASE("architecture-game-state: the kills are remembered per map: back on it, the corpse lies where it fell") {
	Field f;
	f.enter("field");
	f.fight.killNearest(f.who());
	f.fight.enter(MonsterGround(), f.tables, f.decor, "cellar", f.shapes(), f.errors); // a map without monsters
	CHECK(f.fight.monsters().empty());
	f.enter("field");
	CHECK(f.fight.alive() == 0);
	CHECK(f.fight.corpses() == 1);
	f.enter("other-field"); // another map: its own monsters
	CHECK(f.fight.alive() == 1);
}

TEST_CASE("architecture-game-state: a blow in reach acts, the actor recovers, the sounds come as events") {
	Field f;
	f.enter("field");
	int selected = 0;
	REQUIRE(f.fight.attack(f.who(), selected, -1, 1234));
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(has(events, FightEvent::Kind::Swing));
	CHECK(!events.empty());
	CHECK(f.fight.acted() == 0);
	CHECK(f.fight.actedAt() == 1234);
	CHECK(f.fight.recovering(0) == doctest::Approx(1.f));
	CHECK(f.fight.recovering(1) == doctest::Approx(0.f));
}

TEST_CASE(
	"monster-resistances: a monster immune to physical damage takes none of the party's blows, the line says so"
) {
	Field f;
	f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Physical)] = IMMUNE;
	f.tables.monsters[0].name = "Ooze";
	f.enter("field");
	int selected = 0;
	for (int i = 0; i < PARTY_SIZE; i++) // each one strikes: the hits land often enough
		f.fight.attack(f.who(), selected, 0, 0);
	CHECK(says(f.fight.takeEvents(), "Ooze is immune to physical damage"));
	CHECK(f.fight.monsters()[0].health == f.tables.monsters[0].hp);
}

TEST_CASE("monster-resistances: a monster half resistant to physical damage, the line names the share") {
	Field f;
	f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Physical)] = 50;
	f.tables.monsters[0].hp = 1000;
	f.enter("field");
	int selected = 0;
	for (int i = 0; i < PARTY_SIZE; i++)
		f.fight.attack(f.who(), selected, 0, 0);
	CHECK(says(f.fight.takeEvents(), "(50 % resisted)"));
	CHECK(f.fight.monsters()[0].health < 1000);
}
