// The fight's rules without the game (plan architecture-game-state: FightState, src/rules/fight_state.h; plan
// monster-combat): a kill gives experience and leaves a corpse, the corpse's gold goes to the purse, the kills are
// remembered per map, a blow acts and recovers, a row without a model leaves its monster gone; every sound and message
// comes back as an event.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/world_update.h"
#include "../../src/rules/item.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/collision.h"
#include "../../src/world/indoor.h"
#include "../../src/world/map_state.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/people_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/item_row.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>
#include <utility>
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
	MapStates maps; // as GameState::maps: the map left stored, the one entered read (plan game-state-complete)
	std::string here;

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
	void enter(const std::string& map, const MonsterGround& ground) {
		if (!here.empty())
			fight.store(maps[here]);
		here = map;
		fight.enter(ground, tables, decor, maps[map], shapes(), errors);
	}
	void enter(const std::string& map) { enter(map, MonsterGround(region)); }
};

bool has(const std::vector<FightEvent>& events, FightEvent::Kind kind) {
	return std::ranges::any_of(events, [&](const FightEvent& e) { return e.kind == kind; });
}

bool says(const std::vector<FightEvent>& events, const std::string& part) {
	return std::ranges::any_of(events, [&](const FightEvent& e) {
		return e.kind == FightEvent::Kind::Message && e.text.find(part) != std::string::npos;
	});
}

ItemCells oneCell(const ItemRow&) { return {1, 1}; }

// Plan monster-loot: the field's rat carries a Gem ring of Might; it is killed, its corpse's number.
int fallenWithRing(Field& f) {
	f.tables.monsters[0].treasurePercent = 100;
	f.tables.monsters[0].treasureLevel = 3;
	std::erase_if(f.tables.items, [](const ItemRow& item) { return item.id != "ring_gem"; });
	std::erase_if(f.tables.enchantments, [](const EnchantmentRow& e) { return e.id != "of_might"; });
	f.enter("field");
	f.fight.killNearest(f.who());
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (int i = 0; i < 120; i++)
		f.fight.update(on, f.who(), 1.f / 60.f);
	static_cast<void>(f.fight.takeEvents());
	return f.fight.corpseInReach(f.who());
}

const Item* ringOf(const Character& c) {
	const auto at = std::ranges::find_if(c.inventory.items(), [](const auto& i) { return i.item.id == "ring_gem"; });
	return at == c.inventory.items().end() ? nullptr : &at->item;
}

// Plan reputation: `fight`'s first monster struck by the party until it dies, the rat let act `wait` updates before.
void slay(Field& f, FightState& fight, int wait) {
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (int i = 0; i < wait; i++)
		fight.update(on, f.who(), 1.f / 60.f);
	int selected = 0;
	for (int i = 0; i < 2000 && fight.alive() > 0; i++) {
		for (Character& c : f.party.members)
			c.health = c.healthMax;
		fight.attack(f.who(), selected, 0, 0);
		fight.update(on, f.who(), 1.f / 10.f);
	}
	REQUIRE(fight.alive() == 0);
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
		MapState{},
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

TEST_CASE("architecture-game-state: a kill leaves a corpse, its death an event, experience to each") {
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
	f.fight.loot(f.who(), corpse, 0, oneCell);
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(f.party.gold == gold + 7);
	CHECK(has(events, FightEvent::Kind::Coins));
	CHECK(says(events, "7 gold from the Rat"));
	CHECK(f.fight.corpses() == 0);
	CHECK(f.fight.corpseInReach(f.who()) == -1);
}

TEST_CASE("hirelings: the hired help's cut of a corpse's gold never reaches the purse, the line names it") {
	Field f;
	f.enter("field");
	f.party.hirelings.push_back({"mingaile", "cook"}); // 2%, rounded up: 1 of 7
	f.fight.killNearest(f.who());
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (int i = 0; i < 120; i++)
		f.fight.update(on, f.who(), 1.f / 60.f);
	const int gold = f.party.gold;
	f.fight.loot(f.who(), 0, 0, oneCell);
	CHECK(f.party.gold == gold + 6);
	CHECK(says(f.fight.takeEvents(), "7 gold from the Rat, 1 of it to the hired help"));
}

TEST_CASE("architecture-game-state: the kills are remembered per map: back on it, the corpse lies where it fell") {
	Field f;
	f.enter("field");
	f.fight.killNearest(f.who());
	f.enter("cellar", MonsterGround()); // a map without monsters
	CHECK(f.fight.monsters().empty());
	f.enter("field");
	CHECK(f.fight.alive() == 0);
	CHECK(f.fight.corpses() == 1);
	f.enter("other-field"); // another map: its own monsters
	CHECK(f.fight.alive() == 1);
}

TEST_CASE("dungeon-crawl-cleanup: a kill of a monster the map no longer has leaves the others standing") {
	Field f;
	f.maps["field"].kills["mummy:1#0"] = {.x = 60.f, .z = 40.f};
	f.maps["field"].wasting["ushabti:1#0"] = {2, 9.f};
	f.enter("field");
	CHECK_FALSE(f.fight.monsters().empty());
	for (const Monster& m : f.fight.monsters())
		CHECK(m.alive());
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

TEST_CASE("enchant-weapon-damage: a sword of Fire's hit adds its fire part, cut by the fire resistance alone") {
	Field f;
	f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Fire)] = IMMUNE;
	f.tables.monsters[0].hp = 1000;
	Item sword = foundItem(f.tables, "sword", "of_fire");
	sword.identified = true;
	for (Character& c : f.party.members)
		c.doll[static_cast<size_t>(Slot::MainHand)] = sword;
	f.enter("field");
	int selected = 0;
	for (int i = 0; i < PARTY_SIZE; i++)
		f.fight.attack(f.who(), selected, 0, 0);
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(says(events, " physical, 0 fire (immune)")); // the physical part in full
	CHECK(f.fight.monsters()[0].health < 1000);

	Field g;
	g.tables.monsters[0].hp = 1000;
	for (Character& c : g.party.members)
		c.doll[static_cast<size_t>(Slot::MainHand)] = sword;
	g.enter("field");
	selected = 0;
	for (int i = 0; i < PARTY_SIZE; i++)
		g.fight.attack(g.who(), selected, 0, 0);
	const std::vector<FightEvent> hits = g.fight.takeEvents();
	CHECK(std::ranges::any_of(hits, [](const FightEvent& e) {
		return e.kind == FightEvent::Kind::Message && e.text.find(" fire") != std::string::npos &&
			   e.text.find(" fire (") == std::string::npos;
	}));
}

TEST_CASE("weapon-oils: a coated sword's hit says its poison part, cut by the poison resistance") {
	Field f;
	f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Poison)] = 50;
	f.tables.monsters[0].hp = 1000;
	for (Character& c : f.party.members) {
		c.doll[static_cast<size_t>(Slot::MainHand)] = Item{"sword"};
		c.doll[static_cast<size_t>(Slot::MainHand)].coat = {DamageType::Poison, 4, 1e9};
	}
	f.enter("field");
	int selected = 0;
	for (int i = 0; i < PARTY_SIZE; i++)
		f.fight.attack(f.who(), selected, 0, 0);
	CHECK(says(f.fight.takeEvents(), " physical, 2 poison (50 % resisted)"));
}

// --- The wasting oil (plan alchemy-elements) ---

namespace {
// Everyone holds a sword with a wasting oil of `amount` a tick on it; the rat (or two) has `hp` health.
void wastingSwords(Field& f, int amount, int hp) {
	f.tables.monsters[0].hp = hp;
	for (Character& c : f.party.members) {
		c.doll[static_cast<size_t>(Slot::MainHand)] = Item{"sword"};
		c.doll[static_cast<size_t>(Slot::MainHand)].coat = {DamageType::Poison, amount, 1e9, true};
	}
}
// Blows until one lands; the messages.
std::vector<FightEvent> hitOnce(Field& f) {
	int selected = 0;
	for (int i = 0; i < 100; i++) {
		f.fight.readyAll();
		f.fight.attack(f.who(), selected, 0, 0);
		std::vector<FightEvent> events = f.fight.takeEvents();
		if (has(events, FightEvent::Kind::Hit))
			return events;
	}
	FAIL("no blow landed");
	return {};
}
void pass(Field& f, float seconds) { // in steps a frame long: an update counts at most a tenth of a second
	for (int i = 0; i < static_cast<int>(std::lround(seconds * 20.f)); i++)
		f.fight.update(OutdoorGround(f.region), f.who(), 0.05f);
}
} // namespace

TEST_CASE("alchemy-elements: a wasting hit adds no damage; the monster loses health every 3 seconds for 30") {
	Field f;
	wastingSwords(f, 2, 1000);
	f.enter("field");
	const Monster& m = f.fight.monsters()[0];
	const std::vector<FightEvent> events = hitOnce(f);
	const int after = m.health;
	CHECK(says(events, std::format("hits Rat for {}; it wastes away", 1000 - after))); // the blow's own, one part
	CHECK(hasCondition(m, MonsterCondition::Wasting));
	pass(f, 2.9f);
	CHECK(m.health == after);
	pass(f, 0.2f);
	CHECK(m.health == after - 2);
	pass(f, 26.8f); // 29.9 s: nine of the ten
	CHECK(m.health == after - 18);
	pass(f, 0.2f);
	CHECK(m.health == after - 20);
	CHECK_FALSE(hasCondition(m, MonsterCondition::Wasting));
	pass(f, 10.f);
	CHECK(m.health == after - 20);
}

TEST_CASE("alchemy-elements: a new hit renews the drain: no stacking, the stronger stays, the ticks keep their time") {
	Monster m;
	CHECK(m.startWasting(3));
	const auto left = [&] { return m.timers[static_cast<size_t>(MonsterCondition::Wasting)]; };
	CHECK(left() == doctest::Approx(30.f));
	m.setCondition(MonsterCondition::Wasting, 16.f); // 14 s on: the next tick in 1 s
	CHECK_FALSE(m.startWasting(1));
	CHECK(m.waste == 3);
	CHECK(left() == doctest::Approx(28.f)); // still in 1 s, then nine more
	CHECK_FALSE(m.startWasting(5));
	CHECK(m.waste == 5);
	m.setCondition(MonsterCondition::Wasting, 0.f);
	CHECK(m.startWasting(1)); // over: a new one, at its own strength
	CHECK(m.waste == 1);

	Field f; // hit again and again, faster than the ticks: it loses health all the same
	wastingSwords(f, 2, 100000);
	f.enter("field");
	hitOnce(f);
	const Monster& rat = f.fight.monsters()[0];
	int struck = 0;
	const int start = rat.health;
	for (int i = 0; i < 6; i++) {
		pass(f, 1.f);
		const int before = rat.health;
		const std::vector<FightEvent> events = hitOnce(f);
		CHECK_FALSE(says(events, "wastes away")); // renewed: said once
		struck += before - rat.health;
	}
	pass(f, 0.5f);
	CHECK(start - rat.health - struck == 4); // the ticks at 3 and 6 s
}

TEST_CASE("alchemy-elements: a drain's kill is a kill: experience, the message, the corpse and its gold") {
	Field f;
	wastingSwords(f, 50, 60);
	for (Character& c : f.party.members)
		c.attributes[static_cast<size_t>(Attribute::Might)] = 10;
	f.enter("field");
	hitOnce(f);
	REQUIRE(f.fight.monsters()[0].alive());
	std::int64_t before = 0;
	for (const Character& c : f.party.members)
		before += c.experience;
	pass(f, 6.1f);
	CHECK_FALSE(f.fight.monsters()[0].alive());
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(has(events, FightEvent::Kind::Die));
	CHECK(says(events, "Rat dies: 40 experience each"));
	std::int64_t after = 0;
	for (const Character& c : f.party.members)
		after += c.experience;
	CHECK(after - before == 160); // to each of the four (plan kill-experience-minimum)
	CHECK(f.fight.corpses() == 1);
	CHECK(f.fight.cleared({}));
	pass(f, 2.f);
	CHECK(f.fight.isCorpse(0));
	const int gold = f.party.gold;
	f.body.x = f.fight.monsters()[0].x;
	f.body.z = f.fight.monsters()[0].z;
	f.fight.loot(f.who(), 0, 0, oneCell);
	CHECK(f.party.gold == gold + 7);
	pass(f, 5.f); // no tick on the dead
	CHECK_FALSE(says(f.fight.takeEvents(), "dies"));
}

TEST_CASE("alchemy-elements: the poison resistance cuts the drain, down to 1; the immune do not waste") {
	const auto wasteOf = [](int percent) {
		Field f;
		f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Poison)] = percent;
		wastingSwords(f, 4, 1000);
		f.enter("field");
		const std::vector<FightEvent> events = hitOnce(f);
		CHECK(says(events, percent >= IMMUNE ? "; it is immune to the wasting" : "; it wastes away"));
		const Monster& m = f.fight.monsters()[0];
		return hasCondition(m, MonsterCondition::Wasting) ? m.waste : 0;
	};
	CHECK(wasteOf(0) == 4);
	CHECK(wasteOf(50) == 2);
	CHECK(wasteOf(90) == 1);
	CHECK(wasteOf(-50) == 6);
	CHECK(wasteOf(100) == 0);
}

TEST_CASE("alchemy-elements: the drain stays on its monster over a trip; a respawn ends it") {
	Field f;
	wastingSwords(f, 2, 1000);
	f.enter("field");
	hitOnce(f);
	pass(f, 10.f);
	f.enter("elsewhere");
	CHECK_FALSE(hasCondition(f.fight.monsters()[0], MonsterCondition::Wasting));
	f.enter("field");
	const Monster& m = f.fight.monsters()[0];
	CHECK(m.waste == 2);
	CHECK(m.timers[static_cast<size_t>(MonsterCondition::Wasting)] == doctest::Approx(20.f).epsilon(0.01));
	f.fight.respawn(f.tables, f.decor);
	CHECK_FALSE(hasCondition(f.fight.monsters()[0], MonsterCondition::Wasting));
	f.enter("elsewhere");
	CHECK(f.maps["field"].wasting.empty());
}

// --- The damage path to a character (plan fight-damage-paths) ---

TEST_CASE("fight-damage-paths: a bite is physical: the rolled damage in full, whatever the character's resistances") {
	Field f;
	f.tables.monsters[0].damage = {0, 0, 3}; // always 3
	f.tables.monsters[0].attack = 1000; // hits as often as it can
	f.enter("field");
	for (Character& c : f.party.members)
		c.resist.fill(200);
	int before = 0;
	for (const Character& c : f.party.members)
		before += c.health;
	int bites = 0;
	for (int i = 0; i < 20; i++) {
		f.fight.strike(f.who(), 0);
		for (const FightEvent& e : f.fight.takeEvents())
			if (e.kind == FightEvent::Kind::Message && e.text.find(" bites ") != std::string::npos) {
				CHECK(e.text.ends_with(" for 3"));
				bites++;
			}
	}
	int after = 0;
	for (const Character& c : f.party.members)
		after += c.health;
	CHECK(bites > 0);
	CHECK(before - after == 3 * bites);
}

TEST_CASE("fight-damage-paths: a monster's missile lands on its character, cut by the resistance to its type") {
	Field f;
	f.enter("field");
	Character& darius = f.party.members[0];
	darius.resist = {};
	darius.resist[static_cast<size_t>(Resistance::Fire)] = 50;
	const int health = darius.health;
	FightState::Missile m;
	m.x = 64.f;
	m.y = 1.f;
	m.z = 62.5f;
	m.dz = 1.f;
	m.left = 1.5f;
	m.from = {FightState::Caster::Kind::Monster, 0};
	m.target = 0;
	m.damage = 9;
	m.type = DamageType::Fire;
	m.hits = true;
	f.fight.launch(m);
	f.fight.flyMissiles(f.who(), 1.f);
	CHECK(f.fight.missiles().empty());
	CHECK(darius.health == health - 4); // 9, half resisted, rounded down
	CHECK(says(f.fight.takeEvents(), "Rat hits Darius for 4"));
	CHECK(f.fight.monsters()[0].health == f.tables.monsters[0].hp); // the rat is not hurt by its own

	m.hits = false; // a miss: nothing taken
	f.fight.launch(m);
	f.fight.flyMissiles(f.who(), 1.f);
	CHECK(darius.health == health - 4);
	CHECK(says(f.fight.takeEvents(), "Rat misses Darius"));
}

// --- Magic (plan magic-normal-spells) ---

namespace {

const SpellRow& spellRow(const Tables& tables, std::string_view id) {
	const SpellRow* s = tables.spell(id);
	REQUIRE(s != nullptr);
	return *s;
}

// The fight run on for `seconds`.
void run(Field& f, float seconds) {
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		f.fight.update(on, f.who(), 1.f / 60.f);
}

} // namespace

TEST_CASE("magic-normal-spells: a fire bolt spends the mana, recovers, flies and burns the rat for its rolled damage") {
	Field f;
	f.tables.monsters[0].hp = 100;
	f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Fire)] = 50;
	f.enter("field");
	Character& egle = f.party.members[3];
	egle.spells = {"fire_bolt"};
	egle.skills[static_cast<size_t>(Skill::Fire)] = {6, Rank::Normal}; // 4 + 6: 10, half resisted
	const int mana = egle.mana;
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "fire_bolt"), -1, -1, 99));
	CHECK(egle.mana == mana - 4);
	CHECK(f.fight.recovering(3) == doctest::Approx(1.f));
	CHECK(f.fight.acted() == 3);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].spell != nullptr);
	CHECK(has(f.fight.takeEvents(), FightEvent::Kind::Cast));
	run(f, 0.5f);
	CHECK(f.fight.missiles().empty());
	CHECK(f.fight.monsters()[0].health == 95);
	const std::vector<FightEvent> events = f.fight.takeEvents();
	CHECK(has(events, FightEvent::Kind::SpellHit));
	CHECK(says(events, "Eglė's Fire Bolt hits Rat for 5 (50 % resisted)"));
}

TEST_CASE("magic-normal-spells: a cast refused spends nothing: unknown, too little mana, recovering, no monster") {
	Field f;
	f.enter("field");
	Character& egle = f.party.members[3];
	const SpellRow& bolt = spellRow(f.tables, "fire_bolt");
	CHECK_FALSE(f.fight.cast(f.who(), 3, bolt, -1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "Eglė does not know Fire Bolt"));
	egle.spells = {"fire_bolt", "first_aid"};
	egle.mana = 3;
	CHECK_FALSE(f.fight.cast(f.who(), 3, bolt, -1, -1, 0));
	CHECK(egle.mana == 3);
	CHECK(says(f.fight.takeEvents(), "too little mana"));
	egle.mana = 20;
	REQUIRE(f.fight.cast(f.who(), 3, bolt, -1, -1, 0));
	CHECK_FALSE(f.fight.cast(f.who(), 3, bolt, -1, -1, 0)); // recovering
	CHECK(egle.mana == 16);
	(void)f.fight.takeEvents();
	Field away; // looking south: the rat behind
	away.enter("field");
	away.party.members[3].spells = {"fire_bolt"};
	away.party.members[3].skills[static_cast<size_t>(Skill::Fire)] = {1, Rank::Normal};
	FightParty back = away.who();
	back.yawDeg = 180.f;
	CHECK_FALSE(away.fight.cast(back, 3, bolt, -1, -1, 0));
	CHECK(says(away.fight.takeEvents(), "Fire Bolt: no monster in view"));
	CHECK(away.party.members[3].mana == away.party.members[3].manaMax);
	// A character spell needs its target.
	CHECK_FALSE(f.fight.cast(f.who(), 1, spellRow(f.tables, "first_aid"), -1, -1, 0));
}

TEST_CASE("magic-normal-spells: a bolt stops at a tree in the way") {
	Field f;
	f.tables.monsters[0].hp = 100;
	Obstacle tree;
	tree.box = {0.3f, 0.3f, 0.f, 0.f, 5.f};
	tree.x = 64.f;
	tree.z = 63.2f; // between the party and the rat
	f.decor.push_back(tree);
	f.enter("field");
	f.party.members[3].spells = {"fire_bolt"};
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "fire_bolt"), 0, -1, 0));
	run(f, 0.5f);
	CHECK(f.fight.monsters()[0].health == 100);
	CHECK(says(f.fight.takeEvents(), "is stopped by something in the way"));
}

TEST_CASE("magic-normal-spells: sparks fly in a fan, the middle one strikes the rat in front") {
	Field f;
	f.tables.monsters[0].hp = 100;
	f.tables.monsters[0].size = 2.f;
	f.enter("field");
	Character& egle = f.party.members[3];
	egle.spells = {"sparks"};
	egle.skills[static_cast<size_t>(Skill::Air)] = {3, Rank::Normal}; // a ball: 2 + 3
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "sparks"), -1, -1, 0));
	CHECK(f.fight.missiles().size() == 3); // normal: 3 balls
	run(f, 1.5f);
	CHECK(f.fight.monsters()[0].health <= 95);
	CHECK(says(f.fight.takeEvents(), "Eglė's Sparks hits Rat for 5"));
}

TEST_CASE("magic-normal-spells: sparks fall, bounce and lie glowing; unused they fade after SPARK_LIFE") {
	Field f; // the rat behind the party: the sparks fly south, away from it
	f.enter("field");
	f.party.members[3].spells = {"sparks"};
	FightParty back = f.who();
	back.yawDeg = 180.f;
	REQUIRE(f.fight.cast(back, 3, spellRow(f.tables, "sparks"), -1, -1, 0));
	(void)f.fight.takeEvents();
	const auto runBack = [&](float seconds) {
		const OutdoorGround ground(f.region);
		const ObstacleGround on(ground, f.decor);
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
			f.fight.update(on, back, 1.f / 60.f);
	};
	runBack(2.5f);
	REQUIRE(f.fight.missiles().size() == 3);
	for (const FightState::Missile& m : f.fight.missiles()) {
		CHECK(m.resting);
		CHECK(m.y == doctest::Approx(0.35f)); // hovering over the flat ground
		CHECK(m.z > 64.f + 3.f); // thrown south, a few metres off
		CHECK(m.z < 64.f + 20.f);
	}
	runBack(1.6f);
	CHECK(f.fight.missiles().empty());
	CHECK(f.fight.monsters()[0].health == f.fight.monsters()[0].row->hp);
}

TEST_CASE("magic-normal-spells: a spark lying on the ground goes off when a monster comes near, like a mine") {
	Field f;
	f.tables.monsters[0].hp = 100;
	f.tables.monsters[0].temper = Temper::Hostile;
	f.tables.monsters[0].speed = 2.f;
	f.tables.monsters[0].sight = 25.f;
	f.region.text.monsters[0].z = 64.f + 19.f; // 19 m south, coming at the party
	f.enter("field");
	Character& egle = f.party.members[3];
	egle.spells = {"sparks"};
	egle.skills[static_cast<size_t>(Skill::Air)] = {3, Rank::Normal}; // a ball: 2 + 3
	FightParty back = f.who();
	back.yawDeg = 180.f;
	REQUIRE(f.fight.cast(back, 3, spellRow(f.tables, "sparks"), -1, -1, 0));
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	float t = 0.f;
	for (; t < 2.f; t += 1.f / 60.f)
		f.fight.update(on, back, 1.f / 60.f);
	REQUIRE(f.fight.missiles().size() == 3);
	CHECK(std::ranges::all_of(f.fight.missiles(), [](const FightState::Missile& m) { return m.resting; }));
	CHECK(f.fight.monsters()[0].health == 100); // not yet
	for (; t < FightState::SPARK_LIFE - 0.1f && f.fight.monsters()[0].health == 100; t += 1.f / 60.f)
		f.fight.update(on, back, 1.f / 60.f);
	CHECK(f.fight.monsters()[0].health <= 95);
	CHECK(f.fight.missiles().size() < 3); // the one it stepped on is gone
	CHECK(says(f.fight.takeEvents(), "Eglė's Sparks hits Rat for 5"));
}

TEST_CASE("magic-normal-spells: tremor shakes the monsters on the ground near, a flyer feels nothing") {
	Field f;
	f.tables.monsters[0].hp = 100;
	f.enter("field");
	Character& egle = f.party.members[3];
	egle.spells = {"tremor"};
	egle.skills[static_cast<size_t>(Skill::Earth)] = {2, Rank::Normal}; // 2 + 2
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "tremor"), -1, -1, 0));
	CHECK(f.fight.monsters()[0].health == 96);

	Field bats;
	bats.tables.monsters[0].flies = true;
	bats.tables.monsters[0].hp = 100;
	bats.enter("field");
	bats.party.members[3].spells = {"tremor"};
	bats.party.members[3].skills[static_cast<size_t>(Skill::Earth)] = {2, Rank::Normal};
	REQUIRE(bats.fight.cast(bats.who(), 3, spellRow(bats.tables, "tremor"), -1, -1, 0));
	CHECK(bats.fight.monsters()[0].health == 100);
	CHECK(says(bats.fight.takeEvents(), "no monster on the ground"));
}

TEST_CASE("weak-half-damage: a weak one's bolt, sparks and tremor are half of the fit one's rolls") {
	for (const char* id : {"fire_bolt", "sparks", "tremor"}) {
		CAPTURE(id);
		// The same fight seed in both: the same rolls. What each missile carries, then what the tremor took.
		const auto dealt = [&](bool weak) {
			Field f;
			f.tables.monsters[0].hp = 1000;
			f.enter("field");
			Character& egle = f.party.members[3];
			egle.spells = {id};
			for (const Skill school : {Skill::Fire, Skill::Air, Skill::Earth})
				egle.skills[static_cast<size_t>(school)] = {6, Rank::Normal};
			if (weak)
				egle.conditions.set(static_cast<size_t>(Condition::Weak));
			REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, id), -1, -1, 0));
			std::vector<int> out;
			for (const FightState::Missile& m : f.fight.missiles())
				out.push_back(m.damage);
			if (out.empty())
				out.push_back(1000 - f.fight.monsters()[0].health);
			return out;
		};
		const std::vector<int> full = dealt(false), half = dealt(true);
		REQUIRE(full.size() == half.size());
		for (size_t i = 0; i < full.size(); i++) {
			CHECK(full[i] >= 2);
			CHECK(half[i] == full[i] / 2);
		}
	}
}

TEST_CASE("magic-normal-spells: turn undead: the unhurt undead in sight flee for the spirit length; a hit ends it") {
	Field f;
	f.tables.monsters[0].undead = true;
	f.tables.monsters[0].hp = 100;
	f.tables.monsters[0].temper = Temper::Hostile;
	f.enter("field");
	Character& g = f.party.members[2];
	g.spells = {"turn_undead"};
	REQUIRE(f.fight.cast(f.who(), 2, spellRow(f.tables, "turn_undead"), -1, -1, 0));
	const Monster& m = f.fight.monsters()[0];
	CHECK(
		m.timers[static_cast<size_t>(MonsterCondition::Turned)] == doctest::Approx(65.f)
	); // 1 hour + 5 minutes a level, game minutes as seconds
	CHECK(m.state == MonsterState::Flee);
	CHECK(says(f.fight.takeEvents(), "1 undead flees"));
	run(f, 3.f);
	CHECK(f.party.members[0].health == f.party.members[0].healthMax); // it bit no one
	f.party.members[3].spells = {"fire_bolt"}; // a hit ends it
	f.party.members[3].skills[static_cast<size_t>(Skill::Fire)] = {1, Rank::Normal};
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "fire_bolt"), 0, -1, 0));
	run(f, 1.f);
	REQUIRE(m.health < 100);
	CHECK(!hasCondition(m, MonsterCondition::Turned));

	Field hurt; // at normal rank a hurt one does not turn
	hurt.tables.monsters[0].undead = true;
	hurt.tables.monsters[0].hp = 100;
	hurt.enter("field");
	int who = 0;
	while (hurt.fight.monsters()[0].health == 100)
		hurt.fight.attack(hurt.who(), who, 0, 0), hurt.fight.update(OutdoorGround(hurt.region), hurt.who(), 2.f);
	hurt.party.members[2].spells = {"turn_undead"};
	REQUIRE(hurt.fight.cast(hurt.who(), 2, spellRow(hurt.tables, "turn_undead"), -1, -1, 0));
	CHECK(!hasCondition(hurt.fight.monsters()[0], MonsterCondition::Turned));
	CHECK(says(hurt.fight.takeEvents(), "no undead in sight"));
}

TEST_CASE("magic-normal-spells: a party spell through the fight: Torchlight's buff from the party's clock") {
	Field f;
	f.enter("field");
	f.party.members[3].spells = {"torchlight"};
	FightParty p = f.who();
	p.minutes = 500.0;
	REQUIRE(f.fight.cast(p, 3, spellRow(f.tables, "torchlight"), -1, -1, 0));
	const Buff* light = partyBuff(f.party, SpellEffect::Light);
	REQUIRE(light != nullptr);
	CHECK(light->until == doctest::Approx(560.0));
	CHECK(says(f.fight.takeEvents(), "Eglė casts Torchlight"));
}

TEST_CASE(
	"animal-models: the two dogs differ in name and model alone; a save's killed dog that is a laika now is let be"
) {
	const Tables& tables = shipped().tables;
	const MonsterRow* spitz = tables.monster("dog"); // the id old saves and maps know
	const MonsterRow* laika = tables.monster("dog_laika");
	REQUIRE(spitz != nullptr);
	REQUIRE(laika != nullptr);
	CHECK(spitz->model != laika->model);
	CHECK(spitz->hp == laika->hp);
	CHECK(spitz->speed == laika->speed);
	CHECK(spitz->temper == laika->temper);
	CHECK(spitz->shy == laika->shy);
	Field f;
	f.maps["field"].kills["dog:2#0"] = {.x = 60.f, .z = 40.f};
	f.enter("field");
	REQUIRE(f.fight.monsters().size() == 1);
	CHECK(f.fight.monsters()[0].alive());
}

TEST_CASE("animals-fight-back: every shipped animal bites, weakly, and is timid") {
	int animals = 0;
	for (const MonsterRow& row : shipped().tables.monsters) {
		if (row.temper != Temper::Timid)
			continue;
		CAPTURE(row.id);
		animals++;
		CHECK(row.animal);
		CHECK(row.damage.max() >= 1);
		CHECK(row.damage.max() <= 8); // the bull's and the stag's 2d4 the hardest
	}
	CHECK(animals >= 9);
}

TEST_CASE("bull: a timid animal like the cow, the strongest of the farm animals") {
	const Tables& tables = shipped().tables;
	const MonsterRow* bull = tables.monster("bull");
	REQUIRE(bull != nullptr);
	CHECK(bull->temper == Temper::Timid);
	CHECK(bull->speed == tables.monster("cow")->speed);
	for (const char* id : {"cow", "donkey", "horse", "goat"}) {
		CAPTURE(id);
		CHECK(bull->hp > tables.monster(id)->hp);
		CHECK(bull->attack > tables.monster(id)->attack);
		CHECK(bull->damage.max() > tables.monster(id)->damage.max());
	}
}

TEST_CASE("animal-click-no-attack: a click refuses a timid monster alone, naming it") {
	const Tables& tables = shipped().tables;
	for (const char* id :
		 {"cow",
		  "bull",
		  "goat",
		  "dog",
		  "dog_laika",
		  "donkey",
		  "horse",
		  "hen",
		  "crow",
		  "sparrow",
		  "deer",
		  "stag",
		  "fox"}) {
		CAPTURE(id);
		const MonsterRow* row = tables.monster(id);
		REQUIRE(row != nullptr);
		CHECK(clickRefusal(*row) == row->name + " can't talk");
	}
	CHECK(clickRefusal(*tables.monster("cow")) == "Cow can't talk");
	CHECK_FALSE(clickRefusal(*tables.monster("rat")).has_value());
	CHECK_FALSE(clickRefusal(ratRow()).has_value());
}

// --- Spells and walls (plan spells-through-walls) ---

namespace {

// Indoors: the party at 64, 64 in a room whose north wall is 2 m ahead; a second room behind it, the rat in it.
struct Walled : Field {
	IndoorMap map;

	Walled() {
		MapErrors bad("walled");
		map = parseIndoorText(
			"indoor walled\ntextures stone stone stone\n"
			"sector near floor 0 ceil 4 poly 60,62 68,62 68,68 60,68\n"
			"sector far floor 0 ceil 4 poly 60,54 68,54 68,61.5 60,61.5\n",
			bad
		);
		REQUIRE(bad.empty());
		map.monsters = {{.id = "test-rat", .x = 64.f, .z = 60.f}};
		tables.monsters[0].hp = 100;
		enter("walled", MonsterGround(map));
		REQUIRE(fight.alive() == 1);
	}
};

// The spells' missiles in flight alone: the monsters stand.
void flySpells(Field& f, float seconds) {
	for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
}

} // namespace

TEST_CASE("spells-through-walls: a bolt stops at a hill in the way") {
	Field f;
	f.tables.monsters[0].hp = 100;
	f.region.text.monsters[0].z = 56.f;
	for (int i = 0; i < 64; i++)
		f.region.heights[static_cast<size_t>(30 * 64 + i)] = 4.f; // a ridge at z 60
	f.enter("field");
	f.party.members[3].spells = {"fire_bolt"};
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "fire_bolt"), 0, -1, 0));
	flySpells(f, 1.f);
	CHECK(f.fight.monsters()[0].health == 100);
	CHECK(says(f.fight.takeEvents(), "is stopped by something in the way"));
}

TEST_CASE("spells-through-walls: a bolt stops at an indoor wall") {
	Walled f;
	f.party.members[3].spells = {"fire_bolt"};
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "fire_bolt"), 0, -1, 0));
	flySpells(f, 1.f);
	CHECK(f.fight.monsters()[0].health == 100);
	CHECK(f.fight.missiles().empty());
	CHECK(says(f.fight.takeEvents(), "is stopped by something in the way"));
}

TEST_CASE("spells-through-walls: sparks bounce off an indoor wall, none go through it") {
	Walled f;
	f.party.members[3].spells = {"sparks"};
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "sparks"), -1, -1, 0));
	for (int i = 0; i < 180; i++) {
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
		for (const FightState::Missile& m : f.fight.missiles())
			REQUIRE(m.z >= 62.f);
	}
	REQUIRE(f.fight.missiles().size() == 3);
	for (const FightState::Missile& m : f.fight.missiles())
		CHECK(m.z > 62.5f); // thrown back into the room
	CHECK(f.fight.monsters()[0].health == 100);
}

TEST_CASE("spells-through-walls: a bolt close to a wall, or up a slope, still flies and lands") {
	Walled wall;
	wall.body.z = 62.05f; // at the wall, the rat on this side of it
	wall.map.monsters[0].z = 66.f;
	wall.here.clear();
	wall.enter("walled-again", MonsterGround(wall.map));
	wall.party.members[3].spells = {"fire_bolt"};
	FightParty back = wall.who();
	back.yawDeg = 180.f;
	REQUIRE(wall.fight.cast(back, 3, spellRow(wall.tables, "fire_bolt"), 0, -1, 0));
	flySpells(wall, 1.f);
	CHECK(wall.fight.monsters()[0].health < 100);

	Field hill;
	hill.tables.monsters[0].hp = 100;
	hill.region.text.monsters[0].z = 56.f;
	for (int j = 0; j < 32; j++)
		for (int i = 0; i < 64; i++) // rising 0.2 m a metre north of the party
			hill.region.heights[static_cast<size_t>(j * 64 + i)] = static_cast<float>(32 - j) * 0.4f;
	hill.enter("field");
	hill.party.members[3].spells = {"fire_bolt"};
	REQUIRE(hill.fight.cast(hill.who(), 3, spellRow(hill.tables, "fire_bolt"), 0, -1, 0));
	flySpells(hill, 1.f);
	CHECK(hill.fight.monsters()[0].health < 100);
}

TEST_CASE("spells-through-walls: the scope: Tremor still hits a monster behind an indoor wall") {
	Walled f;
	Character& egle = f.party.members[3];
	egle.spells = {"tremor"};
	egle.skills[static_cast<size_t>(Skill::Earth)] = {2, Rank::Normal}; // 2 + 2
	REQUIRE(f.fight.cast(f.who(), 3, spellRow(f.tables, "tremor"), -1, -1, 0));
	CHECK(f.fight.monsters()[0].health == 96);
}

// --- The free shot (plan free-shot) ---

namespace {

// The field with its rat out of the way behind the party, and a bow (always 1d6 + skill) on the first character.
struct Range : Field {
	explicit Range(float ratZ = 90.f) {
		tables.monsters[0].hp = 100;
		region.text.monsters[0].z = ratZ;
		party.members[0].doll[static_cast<size_t>(Slot::Ranged)].id = "bow";
		enter("field");
	}
	// Level ahead (north), up by `dy`.
	[[nodiscard]] ViewRay ahead(float dy = 0.f) const {
		const float flat = std::sqrt(1.f - dy * dy);
		return {body.x, body.eye(), body.z, 0.f, dy, -flat};
	}
	void block(float z) { // a thin fence across the way, its middle at z
		Obstacle fence;
		fence.box = {3.f, 0.02f, 0.f, 0.f, 5.f};
		fence.x = 64.f;
		fence.z = z;
		decor.push_back(fence);
		enter("field");
	}
};

} // namespace

TEST_CASE("free-shot: an arrow at no target flies along the ray, the shooter recovers") {
	Range f;
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 7));
	CHECK(has(f.fight.takeEvents(), FightEvent::Kind::Release));
	CHECK(f.fight.recovering(0) == doctest::Approx(1.f));
	CHECK(f.fight.acted() == 0);
	CHECK(f.fight.actedAt() == 7);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].target == -1);
	run(f, 0.5f);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].x == doctest::Approx(64.f));
	CHECK(f.fight.missiles()[0].z == doctest::Approx(44.f).epsilon(0.03)); // 40 m a second
	CHECK_FALSE(f.fight.shootFree(f.who(), 0, f.ahead(), 8)); // recovering, the others have no bow
}

TEST_CASE("free-shot: no shot without an archer in the party") {
	Range f;
	f.party.members[0].doll[static_cast<size_t>(Slot::Ranged)].id.clear();
	CHECK_FALSE(f.fight.shootFree(f.who(), 1, f.ahead(), 0));
	CHECK(f.fight.missiles().empty());
	CHECK(f.fight.recovering(1) == 0.f);
	CHECK(f.fight.takeEvents().empty());
}

TEST_CASE("free-shot: the arrow sticks in a thin fence, then vanishes") {
	Range f;
	f.block(54.f);
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 0));
	run(f, 1.f);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].resting);
	CHECK(f.fight.missiles()[0].z > 54.f);
	CHECK(f.fight.missiles()[0].z < 55.f);
	run(f, FightState::STUCK_SECONDS);
	CHECK(f.fight.missiles().empty());
}

TEST_CASE("free-shot: past its range the arrow falls and sticks in the ground; in the water it sinks") {
	Range f;
	f.body.z = 100.f; // 100 m of grass ahead
	f.region.text.monsters[0].z = 120.f;
	f.enter("field");
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(0.5f), 0)); // at the sky
	run(f, 3.f);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].resting);
	CHECK(f.fight.missiles()[0].dy < 0.f);
	CHECK(f.fight.missiles()[0].y < 1.f);
	CHECK(f.fight.missiles()[0].z < 100.f - CombatTuning::SHOT_RANGE * 0.8f);
	Range wet;
	wet.region.text.water = 0.5f;
	REQUIRE(wet.fight.shootFree(wet.who(), 0, wet.ahead(-0.3f), 0));
	run(wet, 1.f);
	CHECK(wet.fight.missiles().empty());
}

TEST_CASE("free-shot: the arrow hits the first monster on its path, one that comes between too") {
	int hits = 0, misses = 0;
	for (int i = 0; i < 40; i++) {
		Range r(54.f);
		r.tables.monsters[0].armour = 10;
		r.fight = FightState(static_cast<std::uint64_t>(i) + 1);
		r.here.clear();
		r.enter("field");
		REQUIRE(r.fight.shootFree(r.who(), 0, r.ahead(-0.12f), 0));
		run(r, 0.4f);
		const std::vector<FightEvent> events = r.fight.takeEvents();
		const Monster& rat = r.fight.monsters()[0];
		CHECK(rat.hostile); // a miss angers it too
		if (says(events, "Darius shoots Rat for")) {
			hits++;
			CHECK(rat.health < 100);
			CHECK(has(events, FightEvent::Kind::ArrowHit));
			CHECK(r.fight.missiles().empty());
		} else {
			misses++;
			CHECK(says(events, "Darius misses Rat"));
			CHECK(rat.health == 100);
			CHECK(r.fight.missiles().size() == 1); // it flew on
		}
	}
	CHECK(hits > 0);
	CHECK(misses > 0);
}

TEST_CASE("free-shot: an animal on the arrow's path fights back (plan animals-fight-back), it does not turn hostile") {
	Range f(54.f);
	f.tables.monsters[0].temper = Temper::Timid;
	f.enter("field");
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(-0.12f), 0));
	run(f, 0.4f);
	CHECK(f.fight.monsters()[0].state == MonsterState::Chase);
	CHECK_FALSE(f.fight.monsters()[0].hostile);
}

// --- Who attacks (plan q-skips-archers) ---

namespace {

// Bows on the first and the last character: the two between cannot shoot.
struct Archers : Range {
	explicit Archers(float ratZ = 90.f) : Range(ratZ) {
		party.members[3].doll[static_cast<size_t>(Slot::Ranged)].id = "bow";
	}
	// Nobody recovers but `members`.
	void checkRecovering(const std::vector<int>& members) const {
		for (int i = 0; i < PARTY_SIZE; i++) {
			CAPTURE(i);
			CHECK((fight.recovering(i) > 0.f) == std::ranges::contains(members, i));
		}
	}
};

} // namespace

TEST_CASE("q-skips-archers: two free shots in a row are by the two archers") {
	Archers f;
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 0));
	CHECK(f.fight.acted() == 0);
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 1));
	CHECK(f.fight.acted() == 3);
	f.checkRecovering({0, 3});
	CHECK(has(f.fight.takeEvents(), FightEvent::Kind::Release));
	CHECK_FALSE(f.fight.shootFree(f.who(), 0, f.ahead(), 2));
	CHECK(f.fight.takeEvents().empty());
}

TEST_CASE("q-skips-archers: the selected one without a bow, the next archer after it shoots, wrapping round") {
	Archers f;
	REQUIRE(f.fight.shootFree(f.who(), 1, f.ahead(), 0));
	CHECK(f.fight.acted() == 3);
	REQUIRE(f.fight.shootFree(f.who(), 1, f.ahead(), 1));
	CHECK(f.fight.acted() == 0);
	f.checkRecovering({0, 3});
}

TEST_CASE("q-skips-archers: a monster out of reach is shot by an archer, in reach the selected one strikes") {
	Archers far(54.f);
	int selected = 1;
	REQUIRE(far.fight.attack(far.who(), selected, 0, 0));
	CHECK(far.fight.acted() == 3);
	CHECK(has(far.fight.takeEvents(), FightEvent::Kind::Release));
	far.checkRecovering({3});

	Archers near(62.5f);
	REQUIRE(near.fight.attack(near.who(), selected, 0, 0));
	CHECK(near.fight.acted() == 1);
	CHECK(has(near.fight.takeEvents(), FightEvent::Kind::Swing));
	near.checkRecovering({1});
}

TEST_CASE("q-skips-archers: nobody can reach: the selected one's line, nobody recovers") {
	Range f(54.f);
	f.party.members[0].doll[static_cast<size_t>(Slot::Ranged)].id.clear();
	int selected = 1;
	CHECK_FALSE(f.fight.attack(f.who(), selected, 0, 0));
	CHECK(says(f.fight.takeEvents(), f.party.members[1].name + " cannot reach the Rat"));
	CHECK_FALSE(f.fight.shootFree(f.who(), 1, f.ahead(), 0));
	CHECK(f.fight.takeEvents().empty());
	for (int i = 0; i < PARTY_SIZE; i++)
		CHECK(f.fight.recovering(i) == 0.f);
}

TEST_CASE("q-skips-archers: in turn mode one who passed is not picked, one passed over can still act") {
	Archers f;
	FightParty round = f.who();
	round.done[0] = true; // passed with B: no recovery, only the turn knows
	REQUIRE(f.fight.shootFree(round, 1, f.ahead(), 0));
	CHECK(f.fight.acted() == 3);
	round.done[3] = true;
	CHECK_FALSE(f.fight.shootFree(round, 1, f.ahead(), 1));
	CHECK(f.fight.actor(round, 0) == 1); // passed over: still its turn
	f.checkRecovering({3});

	Archers far(54.f);
	FightParty passed = far.who();
	passed.done[0] = passed.done[3] = true;
	int selected = 1;
	CHECK_FALSE(far.fight.attack(passed, selected, 0, 0));
	far.checkRecovering({});
}

TEST_CASE("bog-dead: the shipped bog's dead: undead, resist poison and mind, weak to fire, tougher by tier") {
	const Tables& t = shipped().tables;
	auto percent = [](const MonsterRow& r, DamageType d) { return r.resist[static_cast<size_t>(d)]; };
	int hp = 0;
	for (const char* id : {"drowned", "drowned_walker", "drowned_ghost"}) {
		CAPTURE(id);
		const MonsterRow* row = t.monster(id);
		REQUIRE(row != nullptr);
		CHECK(row->undead);
		CHECK(row->family == "drowned");
		CHECK(percent(*row, DamageType::Poison) >= 75);
		CHECK(percent(*row, DamageType::Mind) >= 75);
		CHECK(percent(*row, DamageType::Fire) < 0);
		CHECK(row->hp > hp);
		hp = row->hp;
	}
	CHECK(t.monster("drowned")->rise > 0.f);
	CHECK(t.monster("drowned_walker")->rise > 0.f);
	CHECK(t.monster("drowned_ghost")->hover > 0.f);
	CHECK(t.monster("drowned_ghost")->opacity < 1.f);
}

TEST_CASE("bog-dead: Turn Undead: a drowned one still lying is not seen; getting up it stands, then flees") {
	Field f;
	MonsterRow row = *shipped().tables.monster("drowned");
	row.rise = 3.f;
	f.tables.monsters = {row};
	f.region.text.monsters = {{.id = "drowned", .x = 64.f, .z = 58.f}};
	f.enter("field");
	f.party.members[2].spells = {"turn_undead"};
	const Monster& m = f.fight.monsters()[0];
	REQUIRE(m.state == MonsterState::Lie);
	std::vector<Obstacle> boxes;
	f.fight.addObstacles(boxes);
	CHECK(boxes.empty()); // walked over
	REQUIRE(f.fight.cast(f.who(), 2, spellRow(f.tables, "turn_undead"), -1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "no undead in sight"));
	f.body.z = 60.5f;
	run(f, 0.5f);
	REQUIRE(m.state == MonsterState::Rise);
	f.party.members[2].mana = 20;
	f.fight.readyAll();
	REQUIRE(f.fight.cast(f.who(), 2, spellRow(f.tables, "turn_undead"), -1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "1 undead flees"));
	CHECK(m.state == MonsterState::Rise);
	run(f, MonsterTuning::RISE_SECONDS + 2.f);
	CHECK(m.state == MonsterState::Flee);
	CHECK(m.z < 57.5f); // away from the party
}

TEST_CASE("bog-dead: a killed one stays dead when the map is entered again, the others lie as before") {
	Field f;
	f.tables.monsters = {*shipped().tables.monster("drowned")};
	f.region.text.monsters = {{.id = "drowned", .x = 64.f, .z = 60.f, .count = 2, .radius = 3.f}};
	f.enter("field");
	f.fight.killNearest(f.who());
	CHECK(f.fight.alive() == 1);
	f.enter("field");
	CHECK(f.fight.alive() == 1);
	for (const Monster& m : f.fight.monsters())
		CHECK(m.state == (m.alive() ? MonsterState::Lie : MonsterState::Dead));
}

TEST_CASE("party-conditions: a landed bite gives the condition, the message line says so") {
	Field f;
	f.tables.monsters[0].attack = 500;
	f.tables.monsters[0].inflicts = {Condition::Diseased, 100};
	for (Character& c : f.party.members)
		c.resist = {};
	f.enter("field");
	std::vector<FightEvent> events;
	for (int i = 0; i < 10 && !says(events, "is diseased"); i++) {
		f.fight.strike(f.who(), 0);
		events = f.fight.takeEvents();
	}
	CHECK(says(events, "is diseased"));
	CHECK(std::ranges::any_of(f.party.members, [](const Character& c) {
		return c.conditions.test(static_cast<size_t>(Condition::Diseased));
	}));
}

TEST_CASE("party-conditions: afraid with no bow strikes nothing; a fumbled blow recovers and harms nobody") {
	Field f;
	f.tables.monsters[0].hp = 100000;
	for (Character& c : f.party.members) {
		c.doll = {};
		c.conditions.set(static_cast<size_t>(Condition::Afraid));
	}
	f.enter("field");
	int selected = 0;
	CHECK_FALSE(f.fight.attack(f.who(), selected, 0, 0));
	CHECK(says(f.fight.takeEvents(), "too afraid"));
	for (Character& c : f.party.members) {
		c.conditions.reset();
		c.conditions.set(static_cast<size_t>(Condition::Cursed));
	}
	bool fumbled = false;
	for (int i = 0; i < 100 && !fumbled && f.fight.alive() == 1; i++) {
		f.fight.readyAll();
		const int health = f.fight.monsters()[0].health;
		CHECK(f.fight.attack(f.who(), selected, 0, 0));
		if (says(f.fight.takeEvents(), "is cursed")) {
			fumbled = true;
			CHECK(f.fight.monsters()[0].health == health);
			CHECK(f.fight.recovering(f.fight.acted()) > 0.f);
		}
	}
	CHECK(fumbled);
}

TEST_CASE("party-conditions: an insane one's blow lands on any monster in reach, not only the one aimed at") {
	Field f;
	f.tables.monsters[0].hp = 100000;
	f.region.text.monsters.push_back({.id = "test-rat", .x = 64.f, .z = 65.5f}); // behind the party
	f.enter("field");
	REQUIRE(f.fight.alive() == 2);
	int selected = 0;
	const auto swing = [&] {
		for (int i = 0; i < 60; i++) {
			f.fight.readyAll();
			f.fight.attack(f.who(), selected, 0, 0);
		}
	};
	swing();
	CHECK(f.fight.monsters()[1].health == 100000);
	for (Character& c : f.party.members)
		c.conditions.set(static_cast<size_t>(Condition::Insane));
	swing();
	CHECK(f.fight.monsters()[1].health < 100000);
}

TEST_CASE("weak-half-damage: a weak archer's free shot carries half; the condition when it leaves counts") {
	const auto shot = [](bool weak) {
		Range f;
		if (weak)
			f.party.members[0].conditions.set(static_cast<size_t>(Condition::Weak));
		REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 0));
		f.party.members[0].conditions.flip(static_cast<size_t>(Condition::Weak)); // after it left
		return f.fight.missiles()[0].damage;
	};
	const int full = shot(false);
	CHECK(shot(true) == std::max(1, full / 2));
}

TEST_CASE("village-guards: an archer's arrow flies to one of the party and takes the shot's damage") {
	Field f;
	MonsterRow& archer = f.tables.monsters[0];
	archer.name = "Guard";
	archer.temper = Temper::Hostile;
	archer.sight = 40.f;
	archer.attack = 1000;
	archer.damage = {0, 0, 50};
	archer.shot = {0, 0, 2}; // always 2
	archer.shotRange = 30.f;
	f.region.text.monsters = {{.id = "test-rat", .x = 64.f, .z = 50.f}};
	f.enter("field");
	int before = 0, after = 0;
	for (Character& c : f.party.members) {
		c.resist.fill(0);
		before += c.health;
	}
	const OutdoorGround ground(f.region);
	const auto run = [&](float seconds) {
		for (float t = 0.f; t < seconds; t += 0.02f)
			f.fight.update(ground, f.who(), 0.02f, true);
	};
	run(MonsterTuning::SHOT_SECONDS - MonsterTuning::SHOT_AFTER + 0.06f);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].from.monster());
	CHECK(f.fight.missiles()[0].dz > 0.9f); // south, at the party
	CHECK(has(f.fight.takeEvents(), FightEvent::Kind::Release));
	run(0.6f);
	CHECK(f.fight.missiles().empty());
	for (const Character& c : f.party.members)
		after += c.health;
	CHECK((before - after) % 2 == 0);
	CHECK(before - after <= 2); // one arrow, not the axe's 50
	// In turns it strikes from afar too, by the same rule.
	const std::vector<int> strikers = f.fight.strikers(f.who());
	REQUIRE(strikers.size() == 1);
	f.fight.strike(f.who(), strikers[0]);
	CHECK(f.fight.missiles().size() == 1);
}

TEST_CASE("village-guards: a walker joins the fight as its npcs.tsv row says, a guard as the guards' monster") {
	Field f;
	MonsterRow villager = ratRow(), guard = ratRow();
	villager.id = "villager";
	guard.id = "test-guard";
	guard.hp = 60;
	guard.shot = {1, 6, 0};
	guard.shotRange = 25.f;
	f.tables.monsters.push_back(villager);
	f.tables.monsters.push_back(guard);
	f.enter("field");
	NpcRow farmer, hunter;
	farmer.id = "farmer";
	farmer.name = "Farmer";
	farmer.fights = "villager";
	hunter.id = "hunter";
	hunter.name = "Hunter";
	hunter.fights = "test-guard";
	const std::vector<FightState::Joiner> all = {
		{.npc = &farmer, .walker = 0, .x = 60.f, .y = 0.f, .z = 40.f, .yawDeg = 0.f},
		{.npc = &hunter, .walker = 1, .x = 68.f, .y = 0.f, .z = 40.f, .yawDeg = 0.f}
	};
	f.fight.join(f.tables, all, 0, f.shapes());
	REQUIRE(f.fight.monsters().size() == 3);
	CHECK(f.fight.monsters()[1].row->hp == 5);
	CHECK(f.fight.monsters()[2].row->name == "Hunter");
	CHECK(f.fight.monsters()[2].health == 60);
	CHECK(f.fight.monsters()[2].row->shotRange == 25.f);
}

TEST_CASE("monster-loot: the corpse's item goes to the selected member, unknown when enchanted, once") {
	Field f;
	const int corpse = fallenWithRing(f);
	REQUIRE(corpse == 0);
	const int gold = f.party.gold;
	f.fight.loot(f.who(), corpse, 2, oneCell);
	CHECK(f.party.gold == gold + 7);
	REQUIRE(ringOf(f.party.members[2]) != nullptr);
	const Item& item = *ringOf(f.party.members[2]);
	CHECK(item.enchantment == "of_might");
	CHECK(item.amount >= 1);
	CHECK(item.amount <= 5);
	CHECK_FALSE(item.identified);
	CHECK(says(f.fight.takeEvents(), "7 gold from the Rat; " + f.party.members[2].name + " takes the Unknown ring"));
	CHECK(f.fight.corpses() == 0);
}

TEST_CASE("monster-loot: with no room the item stays on the corpse, its gold taken once, also over a trip") {
	Field f;
	const int corpse = fallenWithRing(f);
	REQUIRE(corpse == 0);
	const int gold = f.party.gold;
	const auto huge = [](const ItemRow&) { return ItemCells{99, 99}; };
	f.fight.loot(f.who(), corpse, 0, huge);
	CHECK(f.party.gold == gold + 7);
	CHECK(says(f.fight.takeEvents(), "7 gold from the Rat; no room for the Unknown ring"));
	CHECK(f.fight.corpses() == 1);
	f.enter("cellar", MonsterGround());
	f.enter("field");
	REQUIRE(f.fight.corpseInReach(f.who()) == corpse);
	f.fight.loot(f.who(), corpse, 0, huge);
	CHECK(says(f.fight.takeEvents(), "No room for the Unknown ring"));
	f.fight.loot(f.who(), corpse, 0, oneCell);
	CHECK(f.party.gold == gold + 7);
	CHECK(ringOf(f.party.members[0]) != nullptr);
	CHECK(f.fight.corpses() == 0);
}

TEST_CASE("reputation: people who come because they hate the party are not provoked; their dead stay dead in peace") {
	Field f;
	MonsterRow villager = ratRow();
	villager.id = "villager";
	f.tables.monsters.push_back(villager);
	f.enter("field");
	NpcRow farmer;
	farmer.id = "farmer";
	farmer.name = "Farmer";
	const std::vector<FightState::Joiner> both = {
		{.npc = &farmer, .walker = 0, .x = 60.f, .z = 40.f, .key = "farmer:1"},
		{.npc = &farmer, .walker = 1, .x = 68.f, .z = 40.f, .key = "farmer:2"}
	};
	f.fight.join(f.tables, both, -1, f.shapes(), false);
	REQUIRE(f.fight.monsters().size() == 3);
	CHECK(f.fight.monsters()[1].hostile);
	CHECK_FALSE(f.fight.provoked());
	f.maps["field"].kills["walker:farmer:2"] = {.x = 68.f, .z = 40.f}; // the second one was killed
	f.here.clear();
	f.enter("field");
	f.fight.join(f.tables, {both[1]}, -1, f.shapes(), false); // at peace: the dead one alone joins, a corpse
	REQUIRE(f.fight.monsters().size() == 2);
	CHECK_FALSE(f.fight.monsters()[1].alive());
	CHECK_FALSE(f.fight.provoked());
	f.fight.join(f.tables, {both[0]}, 0, f.shapes()); // attacked
	CHECK(f.fight.provoked());
	f.fight.join(f.tables, {}, 0, f.shapes(), false);
	CHECK(f.fight.provoked()); // it stays so
}

TEST_CASE("reputation: an animal the party struck first is prey, one that went for the party or is no animal is not") {
	const auto preys = [](bool animal, Temper temper, int wait) {
		Field f;
		f.tables.monsters[0].animal = animal;
		f.tables.monsters[0].temper = temper;
		f.enter("field");
		slay(f, f.fight, wait);
		return f.fight.takePrey().size();
	};
	CHECK(preys(true, Temper::Peaceful, 0) == 1);
	CHECK(preys(true, Temper::Timid, 0) == 1);
	CHECK(preys(true, Temper::Hostile, 30) == 0); // it was after the party
	CHECK(preys(true, Temper::Hostile, 0) == 1); // it had not noticed it yet
	CHECK(preys(false, Temper::Peaceful, 0) == 0);
}

TEST_CASE("reputation: a kill in a sacred forest drops the Balts' good name, a hit alone or a kill outside does not") {
	for (const bool inside : {true, false}) {
		CAPTURE(inside);
		Field f;
		f.tables.monsters[0].animal = true;
		f.region.text.sacred = {{.x = 64.f, .z = inside ? 62.f : 20.f, .radius = 10.f, .name = "Grove"}};
		GameState g;
		g.party = f.party;
		MapState state;
		g.fight.enter(MonsterGround(f.region), f.tables, f.decor, state, f.shapes(), f.errors);
		int selected = 0;
		g.fight.attack(f.who(), selected, 0, 0);
		if (g.fight.alive() > 0)
			CHECK(sacredHunt(f.tables, g, f.region.text).empty()); // hit, not killed
		slay(f, g.fight, 0);
		const std::vector<std::string> said = sacredHunt(f.tables, g, f.region.text);
		CHECK(said.size() == (inside ? 1 : 0));
		CHECK(reputation(g.party, BALTIC) == (inside ? REPUTATION_SACRED : 0));
		CHECK(sacredHunt(f.tables, g, f.region.text).empty()); // once
	}
}

// --- The bow master's two arrows, the grandmaster's shield (plan weapon-armour-ranks) ---

TEST_CASE("weapon-armour-ranks: a bow master looses two arrows at one action, each its own roll") {
	Range f(50.f); // the rat 14 m ahead
	f.party.members[0].skills[static_cast<size_t>(Skill::Bow)] = {7, Rank::Master};
	int selected = 0;
	REQUIRE(f.fight.attack(f.who(), selected, 0, 0));
	REQUIRE(f.fight.missiles().size() == 2);
	CHECK(f.fight.missiles()[0].x != doctest::Approx(f.fight.missiles()[1].x)); // side by side
	int hits = 0, differ = 0;
	for (int i = 0; i < 40; i++) {
		Range g(50.f);
		g.fight = FightState(static_cast<std::uint64_t>(i) + 1);
		g.enter("field");
		g.party.members[0].skills[static_cast<size_t>(Skill::Bow)] = {7, Rank::Master};
		REQUIRE(g.fight.attack(g.who(), selected, 0, 0));
		const std::vector<FightState::Missile>& m = g.fight.missiles();
		REQUIRE(m.size() == 2);
		differ += m[0].hits != m[1].hits || m[0].damage != m[1].damage ? 1 : 0;
		const int dealt = (m[0].hits ? m[0].damage : 0) + (m[1].hits ? m[1].damage : 0);
		if (m[0].hits && m[1].hits) {
			hits++;
			g.fight.flyMissiles(g.who(), 2.f);
			CHECK(g.fight.monsters()[0].health == 100 - dealt); // both land
		}
	}
	CHECK(hits > 0);
	CHECK(differ > 0);
}

TEST_CASE("weapon-armour-ranks: a master's free shot: the first arrow on the line, the second 3 degrees off") {
	Range f;
	f.party.members[0].skills[static_cast<size_t>(Skill::Bow)] = {7, Rank::Master};
	REQUIRE(f.fight.shootFree(f.who(), 0, f.ahead(), 0));
	REQUIRE(f.fight.missiles().size() == 2);
	CHECK(f.fight.missiles()[0].dx == doctest::Approx(0.f));
	CHECK(f.fight.missiles()[1].dx == doctest::Approx(std::sin(3.f * 3.14159f / 180.f)).epsilon(0.01));
}

TEST_CASE("weapon-armour-ranks: a grandmaster's shield halves a missile, a master's harness a quarter of the rest") {
	Field f;
	f.enter("field");
	Character& darius = f.party.members[0];
	darius.health = darius.healthMax = 100;
	darius.skills[static_cast<size_t>(Skill::Shield)] = {10, Rank::Grandmaster};
	darius.doll[static_cast<size_t>(Slot::OffHand)] = foundItem(f.tables, "round_shield");
	FightState::Missile m;
	m.left = 1.f;
	m.from = {FightState::Caster::Kind::Monster, 0};
	m.target = 0;
	m.damage = 24;
	m.hits = true;
	f.fight.launch(m);
	f.fight.flyMissiles(f.who(), 1.f);
	CHECK(darius.health == 88);
	darius.skills[static_cast<size_t>(Skill::HeavyArmour)] = {7, Rank::Master};
	darius.doll[static_cast<size_t>(Slot::Body)] = foundItem(f.tables, "plate_armour");
	f.fight.launch(m);
	f.fight.flyMissiles(f.who(), 1.f);
	CHECK(darius.health == 79); // 24, 12, 9
}

// --- Plan monster-spells: a shot with a type is a spell ---

namespace {

// The field's monster 10 m north of the party casts: always 10 damage of the type.
Field casterField(DamageType type) {
	Field f;
	MonsterRow& row = f.tables.monsters[0];
	row.name = "Bog ghost";
	row.temper = Temper::Hostile;
	row.sight = 40.f;
	row.attack = 1; // a roll to hit would often miss
	row.damage = {0, 0, 50};
	row.shot = {0, 0, 10};
	row.shotRange = 30.f;
	row.shotType = type;
	row.shotName = "Cold breath";
	row.inflicts = {Condition::Diseased, 100}; // the bite's, never the shot's
	row.breaks = 100;
	f.region.text.monsters = {{.id = "test-rat", .x = 64.f, .z = 54.f}};
	for (Character& c : f.party.members) {
		c.resist.fill(0);
		c.flatResist.fill(0);
		c.doll = {};
		c.health = c.healthMax = 1000;
	}
	return f;
}

int lost(const Field& f) {
	int n = 0;
	for (const Character& c : f.party.members)
		n += 1000 - c.health;
	return n;
}

bool anyOne(const Field& f, Condition condition) {
	return std::ranges::any_of(f.party.members, [&](const Character& c) {
		return c.conditions.test(static_cast<size_t>(condition));
	});
}

// Monster 0 casts once, its spell flies to its end.
void castOnce(Field& f) {
	f.fight.strike(f.who(), 0);
	for (int i = 0; i < 120 && !f.fight.missiles().empty(); i++)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
}

// The monster has noticed the party: it may shoot.
void notice(Field& f) {
	f.enter("field");
	const OutdoorGround ground(f.region);
	f.fight.update(ground, f.who(), 0.001f, false);
	static_cast<void>(f.fight.takeEvents());
}

} // namespace

TEST_CASE("monster-spells: a typed shot always lands, cut by the resistance to its type; not the bite's condition") {
	for (const auto& [resistance, taken] : {std::pair{0, 10}, {50, 5}, {100, 0}, {150, 0}}) {
		CAPTURE(resistance);
		Field f = casterField(DamageType::Water);
		for (Character& c : f.party.members)
			c.resist[static_cast<size_t>(Resistance::Water)] = resistance;
		notice(f);
		for (int k = 1; k <= 12; k++) {
			castOnce(f);
			CHECK(lost(f) == k * taken);
		}
		const std::vector<FightEvent> events = f.fight.takeEvents();
		CHECK(has(events, FightEvent::Kind::Cast));
		CHECK(has(events, FightEvent::Kind::SpellHit));
		CHECK(says(events, "Bog ghost's Cold breath hits "));
		CHECK(says(events, std::format(" for {}", taken)));
		CHECK(says(events, "% resisted") == (resistance > 0));
		CHECK_FALSE(says(events, "breaks"));
		CHECK_FALSE(anyOne(f, Condition::Diseased));
	}
}

TEST_CASE("monster-spells: a shot without a type stays an arrow: it rolls to hit, no resistance cuts it") {
	Field f = casterField(DamageType::Physical);
	for (Character& c : f.party.members)
		c.resist.fill(100);
	notice(f);
	for (int k = 0; k < 30; k++)
		castOnce(f);
	CHECK(lost(f) > 0);
	CHECK(lost(f) < 300); // some missed
	CHECK(says(f.fight.takeEvents(), "Bog ghost misses "));
	Field sure = casterField(DamageType::Physical);
	sure.tables.monsters[0].attack = 100000;
	for (Character& c : sure.party.members)
		c.resist.fill(100);
	notice(sure);
	castOnce(sure);
	CHECK(lost(sure) == 10);
}

TEST_CASE("monster-spells: the shot's own condition, by its chance less the resistance to it, and its own break") {
	const auto cursed = [](int percent, int spirit) {
		Field f = casterField(DamageType::Fire);
		f.tables.monsters[0].shotInflicts = {Condition::Cursed, percent};
		f.tables.monsters[0].shot = {0, 0, 0};
		for (Character& c : f.party.members)
			c.flatResist[static_cast<size_t>(DamageType::Spirit)] = spirit;
		notice(f);
		int hits = 0;
		for (int k = 0; k < 400; k++) {
			castOnce(f);
			hits += anyOne(f, Condition::Cursed) ? 1 : 0;
			for (Character& c : f.party.members)
				c.conditions.reset(static_cast<size_t>(Condition::Cursed));
		}
		return hits;
	};
	CHECK(cursed(100, 0) == 400);
	CHECK(cursed(100, 100) == 0);
	CHECK(cursed(50, 0) == doctest::Approx(200).epsilon(0.2));
	CHECK(cursed(50, 50) == doctest::Approx(100).epsilon(0.3));

	Field f = casterField(DamageType::Body);
	f.tables.monsters[0].shotBreaks = 100;
	for (Character& c : f.party.members)
		c.doll[static_cast<size_t>(Slot::MainHand)] = Item{"sword"};
	notice(f);
	castOnce(f);
	CHECK(says(f.fight.takeEvents(), "Bronze sword breaks!"));
}

TEST_CASE("monster-spells: the ball follows the party; what stands in the way stops it") {
	Field f = casterField(DamageType::Air);
	notice(f);
	f.fight.strike(f.who(), 0);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].glows());
	f.body.x += 6.f; // out of its line
	for (int i = 0; i < 120 && !f.fight.missiles().empty(); i++)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
	CHECK(lost(f) == 10);

	Field walled = casterField(DamageType::Air);
	Obstacle wall;
	wall.box = {.halfX = 5.f, .halfZ = 0.5f, .height = 4.f};
	wall.x = 64.f;
	wall.z = 59.f;
	walled.decor.push_back(wall);
	notice(walled);
	castOnce(walled);
	CHECK(lost(walled) == 0);
	CHECK(says(walled.fight.takeEvents(), "Something stops Bog ghost's Cold breath"));
}

TEST_CASE("monster-spells: no shipped spell fells a healthy character of level 9 alone, whatever it rolls") {
	Party party = defaultParty(shipped().party);
	int weakest = 1000;
	for (Character& c : party.members) {
		while (c.level < 9)
			c.level++;
		updateMaxima(shipped().tables, shipped().party, c);
		weakest = std::min(weakest, c.healthMax);
	}
	int casters = 0;
	for (const MonsterRow& m : shipped().tables.monsters)
		if (m.casts()) {
			CAPTURE(m.id);
			casters++;
			CHECK(m.shot.count * m.shot.sides + m.shot.bonus < weakest);
		}
	CHECK(casters == 8); // plan saturn-signs: the worshipper priest
}

// --- The expert spells with a new effect (plan magic-expert-effects) ---

namespace {

const SpellRow& shippedSpell(std::string_view id) {
	const SpellRow* s = shipped().tables.spell(id);
	REQUIRE(s != nullptr);
	return *s;
}

// Eglė knows `spell` in its school at `known`, ready with mana.
Character& teach(Field& f, const char* spell, SkillLevel known) {
	Character& egle = f.party.members[3];
	egle.spells.emplace_back(spell);
	egle.skills[static_cast<size_t>(shippedSpell(spell).school)] = known;
	egle.mana = egle.manaMax = 200;
	return egle;
}

// Sturdy rats at the places (x, z) from the party's, which stands at (64, 64) looking north.
void rats(Field& f, const std::vector<std::pair<float, float>>& places) {
	f.tables.monsters[0].hp = 1000;
	f.region.text.monsters.clear();
	for (const auto& [x, z] : places)
		f.region.text.monsters.push_back({.id = "test-rat", .x = 64.f + x, .z = 64.f + z});
}

// A box of decor 4 m high.
void wall(Field& f, float x, float z, float halfX, float halfZ) {
	Obstacle o;
	o.box = {.halfX = halfX, .halfZ = halfZ, .height = 4.f};
	o.x = x;
	o.z = z;
	f.decor.push_back(o);
}

bool hurt(const Field& f, size_t monster) {
	return f.fight.monsters()[monster].health < f.fight.monsters()[monster].row->hp;
}

} // namespace

TEST_CASE("magic-expert-effects: the ring burns all round, behind a wall and in the air; the party is not hurt") {
	Field f;
	teach(f, "circle_of_flames", {5, Rank::Expert});
	wall(f, 64.f, 61.5f, 3.f, 0.2f);
	rats(f, {{0.f, -5.f}, {0.f, 5.f}, {0.f, 9.f}});
	f.tables.monsters[0].flies = true;
	f.enter("field");
	std::array<int, PARTY_SIZE> before{};
	for (size_t i = 0; i < before.size(); i++)
		before[i] = f.party.members[i].health;
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("circle_of_flames"), -1, -1, 0));
	CHECK(hurt(f, 0)); // behind the wall
	CHECK(hurt(f, 1)); // behind the party
	CHECK_FALSE(hurt(f, 2)); // past 6 m
	const int lost = 1000 - f.fight.monsters()[0].health;
	CHECK(lost >= 4 + 5);
	CHECK(lost <= 4 + 20);
	for (size_t i = 0; i < before.size(); i++)
		CHECK(f.party.members[i].health == before[i]);
	CHECK_FALSE(f.fight.flares().empty());
	for (int i = 0; i < 60; i++)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
	CHECK(f.fight.flares().empty()); // a moment only
}

TEST_CASE("magic-expert-effects: a burst burns those near where it hits, not one behind a pillar") {
	Field f;
	teach(f, "bursting_flame", {5, Rank::Expert});
	rats(f, {{0.f, -10.f}, {2.f, -10.f}, {-2.5f, -10.f}, {0.f, -16.f}});
	// A pillar between the first and the third.
	wall(f, 62.6f, 54.f, 0.3f, 1.5f);
	f.enter("field");
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("bursting_flame"), 0, -1, 0));
	for (int i = 0; i < 60; i++)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
	CHECK(hurt(f, 0));
	CHECK(hurt(f, 1));
	CHECK_FALSE(hurt(f, 2)); // behind the pillar
	CHECK_FALSE(hurt(f, 3)); // too far
	CHECK(f.fight.missiles().empty());
}

TEST_CASE("magic-expert-effects: a burst stopped by a wall goes off there") {
	Field f;
	teach(f, "bursting_flame", {5, Rank::Expert});
	rats(f, {{0.f, -10.f}, {1.f, -5.f}});
	wall(f, 64.f, 57.f, 3.f, 0.3f);
	f.enter("field");
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("bursting_flame"), 0, -1, 0));
	for (int i = 0; i < 60; i++)
		f.fight.flyMissiles(f.who(), 1.f / 60.f);
	CHECK_FALSE(hurt(f, 0)); // the wall is between
	CHECK(hurt(f, 1)); // on the party's side of it
}

TEST_CASE("magic-expert-effects: Icy Breath: ahead within 30 degrees and 8 metres, in sight") {
	Field f;
	teach(f, "icy_breath", {5, Rank::Expert});
	const auto at = [](float degrees, float metres) {
		const float a = degrees * 3.14159265f / 180.f;
		return std::pair{metres * std::sin(a), -metres * std::cos(a)};
	};
	rats(
		f,
		{at(0.f, 6.f), at(27.f, 6.f), at(33.f, 6.f), at(-33.f, 6.f), at(180.f, 4.f), at(0.f, 12.f), at(-20.f, 7.f)}
	);
	const auto [x, z] = at(-20.f, 5.f);
	wall(f, 64.f + x, 64.f + z, 0.4f, 0.4f);
	f.enter("field");
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("icy_breath"), -1, -1, 0));
	const std::array<bool, 7> expected = {true, true, false, false, false, false, false};
	for (size_t i = 0; i < expected.size(); i++) {
		CAPTURE(i);
		CHECK(hurt(f, i) == expected[i]);
	}
}

TEST_CASE("magic-expert-effects: Burning Blade refused without a weapon, no mana spent") {
	Field f;
	const Character& egle = teach(f, "burning_blade", {4, Rank::Expert});
	f.enter("field");
	for (Item& worn : f.party.members[1].doll)
		worn = {};
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("burning_blade"), -1, 1, 0));
	CHECK(egle.mana == 200);
	CHECK(f.fight.recovering(3) == 0.f);
	CHECK(says(f.fight.takeEvents(), "holds no weapon"));
}

TEST_CASE("magic-expert-effects: Wind Wall takes half an arrow; beside a grandmaster's shield not a quarter") {
	Field f;
	f.enter("field");
	Character& darius = f.party.members[0];
	darius.healthMax = darius.health = 500;
	const auto shot = [&] {
		const int before = darius.health;
		FightState::Missile arrow;
		arrow.left = 0.01f;
		arrow.from = {FightState::Caster::Kind::Monster, 0};
		arrow.target = 0;
		arrow.damage = 40;
		arrow.hits = true;
		f.fight.launch(arrow);
		f.fight.flyMissiles(f.who(), 0.1f);
		return before - darius.health;
	};
	const int bare = shot();
	Rng rng(1);
	f.party.members[3].skills[static_cast<size_t>(Skill::Air)] = {4, Rank::Expert};
	CHECK(castOnParty(f.tables, shipped().party, f.party, 3, -1, shippedSpell("wind_wall"), 0.0, rng).worked);
	CHECK(shot() == bare / 2);
	darius.skills[static_cast<size_t>(Skill::Shield)] = {10, Rank::Grandmaster};
	darius.doll[static_cast<size_t>(Slot::OffHand)] = Item{"round_shield"};
	CHECK(shot() == bare / 2);
}

// --- Plan monster-conditions ---

namespace {

// Eglė casts the shipped spell at monster 0, level 6 expert, and it lands.
std::vector<FightEvent> afflicted(Field& f, const char* id) {
	teach(f, id, {6, Rank::Expert});
	f.fight.readyAll();
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell(id), 0, -1, 0));
	for (int i = 0; i < 100 && !f.fight.missiles().empty(); i++)
		f.fight.flyMissiles(f.who(), 0.02f);
	return f.fight.takeEvents();
}
float secondsOf(const Field& f, MonsterCondition c, size_t i = 0) {
	return f.fight.monsters()[i].timers[static_cast<size_t>(c)];
}

} // namespace

TEST_CASE("monster-conditions: the spells bring their condition for their length, cut by the resistance") {
	struct Case {
		const char* spell;
		MonsterCondition condition;
		float seconds;
		const char* word;
		bool angers;
	};
	for (const Case& c :
		 {Case{"heavy_feet", MonsterCondition::Slowed, 60.f, "slowed", true},
		  Case{"knock_down", MonsterCondition::Stunned, 3.f, "stunned", true},
		  Case{"dread", MonsterCondition::Frightened, 11.f, "frightened", true},
		  Case{"calm", MonsterCondition::Calmed, 60.f, "calmed", false}}) {
		CAPTURE(c.spell);
		const auto type = static_cast<size_t>(schoolDamage(shippedSpell(c.spell).school));
		Field f;
		f.enter("field");
		CHECK(says(afflicted(f, c.spell), std::format("{}: Rat is {}", shippedSpell(c.spell).name, c.word)));
		CHECK(secondsOf(f, c.condition) == doctest::Approx(c.seconds));
		CHECK(f.fight.monsters()[0].health == 5); // no damage
		CHECK(f.fight.monsters()[0].hostile == c.angers); // the rat was peaceful

		Field half;
		half.tables.monsters[0].resist[type] = 50;
		half.enter("field");
		afflicted(half, c.spell);
		CHECK(secondsOf(half, c.condition) == doctest::Approx(c.seconds / 2.f));

		Field proof;
		proof.tables.monsters[0].resist[type] = 100;
		proof.enter("field");
		CHECK(says(afflicted(proof, c.spell), "Rat is immune to"));
		CHECK(secondsOf(proof, c.condition) == 0.f);
	}
}

TEST_CASE("monster-conditions: Ice Spear and Icy Breath slow whom they hurt by half for 5 seconds") {
	for (const char* id : {"ice_spear", "icy_breath"}) {
		CAPTURE(id);
		Field f;
		f.tables.monsters[0].hp = 500;
		f.enter("field");
		CHECK(says(afflicted(f, id), "; it is slowed"));
		CHECK(f.fight.monsters()[0].health < 500);
		CHECK(secondsOf(f, MonsterCondition::Slowed) == doctest::Approx(5.f));
		CHECK(speedFactor(f.fight.monsters()[0]) == doctest::Approx(0.5f));
	}
}

TEST_CASE("monster-conditions: in turns a stunned one misses the attack phase, a slowed one every second") {
	Field f;
	f.tables.monsters[0].temper = Temper::Hostile;
	f.tables.monsters[0].hp = 500;
	f.enter("field");
	run(f, 0.5f);
	REQUIRE(f.fight.strikers(f.who()).size() == 1);
	afflicted(f, "knock_down");
	f.fight.update(OutdoorGround(f.region), f.who(), 0.f, false);
	CHECK(f.fight.strikers(f.who()).empty());
	static_cast<void>(f.fight.takeEvents());
	f.fight.strike(f.who(), 0); // stunned after the strikers were named: nothing either
	CHECK(f.fight.takeEvents().empty());

	Field slow;
	slow.tables.monsters[0].temper = Temper::Hostile;
	slow.enter("field");
	run(slow, 0.5f);
	afflicted(slow, "heavy_feet");
	std::string rounds;
	const OutdoorGround ground(slow.region);
	for (int i = 0; i < 4; i++) {
		slow.fight.update(ground, slow.who(), 0.f, false); // the world stands still between the phases
		const std::vector<int> up = slow.fight.strikers(slow.who());
		rounds += up.empty() ? '-' : 'x';
		for (const int m : up)
			slow.fight.strike(slow.who(), m);
	}
	CHECK(rounds == "x-x-");
}

TEST_CASE("monster-conditions: a master's mace stuns by its chance, a grandmaster's holds; never what is immune") {
	const auto blows = [](const char* weapon, Skill skill, Rank rank, int resist) {
		Field f;
		f.tables.monsters[0].hp = 1000000;
		f.tables.monsters[0].armour = 0;
		f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Physical)] = resist;
		f.enter("field");
		Character& darius = f.party.members[0];
		darius.doll = {};
		darius.doll[static_cast<size_t>(Slot::MainHand)] = Item{weapon};
		darius.skills[static_cast<size_t>(skill)] = {50, rank}; // 30 at most
		int stunned = 0, held = 0, hits = 0;
		for (int i = 0; i < 1000; i++) {
			// A fresh monster each time: no hardening.
			f.fight.enter(MonsterGround(f.region), f.tables, f.decor, MapState{}, f.shapes(), f.errors);
			f.fight.readyAll();
			int who = 0;
			static_cast<void>(f.fight.takeEvents());
			REQUIRE(f.fight.attack(f.who(), who, 0, 0));
			hits += has(f.fight.takeEvents(), FightEvent::Kind::Hit) ? 1 : 0;
			stunned += secondsOf(f, MonsterCondition::Stunned) == doctest::Approx(2.f) ? 1 : 0;
			held += secondsOf(f, MonsterCondition::Held) == doctest::Approx(5.f) ? 1 : 0;
		}
		REQUIRE(hits > 800);
		return std::array<int, 2>{stunned * 100 / hits, held * 100 / hits};
	};
	const auto about30 = [](int percent) { return percent >= 25 && percent <= 35; };
	const auto master = blows("mace", Skill::Mace, Rank::Master, 0);
	CHECK(about30(master[0]));
	CHECK(master[1] == 0);
	const auto grandmaster = blows("mace", Skill::Mace, Rank::Grandmaster, 0);
	CHECK(grandmaster[0] == 0);
	CHECK(about30(grandmaster[1]));
	CHECK(about30(blows("staff", Skill::Staff, Rank::Master, 0)[0]));
	CHECK(blows("mace", Skill::Mace, Rank::Expert, 0) == std::array<int, 2>{0, 0});
	CHECK(blows("mace", Skill::Mace, Rank::Master, 100) == std::array<int, 2>{0, 0});
}

TEST_CASE("monster-conditions: a calmed guard leaves the party alone, the map's people stay provoked") {
	Field f;
	MonsterRow villager = ratRow(), guard = ratRow();
	villager.id = "villager";
	guard.id = "test-guard";
	guard.hp = 60;
	guard.xp = 150;
	guard.temper = Temper::Hostile;
	f.tables.monsters = {villager, guard};
	f.region.text.monsters.clear();
	NpcRow npc;
	npc.id = "watch";
	npc.name = "Guard";
	npc.fights = "test-guard";
	f.enter("town");
	const std::vector<FightState::Joiner> walkers = {{.npc = &npc, .walker = 0, .x = 64.f, .z = 60.f}};
	REQUIRE(f.fight.join(f.tables, walkers, 0, f.shapes()) == 0);
	run(f, 1.f);
	REQUIRE(f.fight.hostile() == 1);
	afflicted(f, "calm");
	run(f, 4.f);
	CHECK(f.fight.hostile() == 0);
	CHECK(f.fight.monsters()[0].z < 62.f); // back where it stood
	CHECK(f.fight.provoked());
	const std::int64_t before = f.party.members[0].experience;
	f.fight.killNearest(f.who());
	CHECK(f.party.members[0].experience > before);
	MapState left;
	f.fight.store(left);
	CHECK(left.provoked);
	CHECK(left.kills.size() == 1);
}

TEST_CASE("fort-steward: a place is cleared by its keys, whoever of the same kind lives on elsewhere") {
	Field f;
	f.tables.monsters = shipped().tables.monsters;
	f.region.text.monsters = {
		{.id = "nykstukas", .x = 64.f, .z = 54.f, .key = "fort_gate"},
		{.id = "rat_giant", .x = 60.f, .z = 50.f, .key = "village_rats"},
		{.id = "nykstukas", .x = 20.f, .z = 20.f, .key = "village_road"}
	};
	f.enter("hill");
	f.body.x = 64.f;
	f.body.z = 56.f;
	CHECK_FALSE(f.fight.cleared({}, "fort_"));
	f.fight.killNearest(f.who());
	CHECK(f.fight.cleared({}, "fort_"));
	CHECK_FALSE(f.fight.cleared({"nykstukas"}));
	CHECK_FALSE(f.fight.cleared({"nykstukas"}, "village_"));
	f.body.x = f.body.z = 21.f;
	f.fight.killNearest(f.who());
	CHECK(f.fight.cleared({"nykstukas"}, "village_")); // the rat does not count
	CHECK_FALSE(f.fight.cleared({}, "village_"));
	CHECK_FALSE(f.fight.cleared({}, "mine_")); // nobody was there
}

TEST_CASE("monster-conditions: a quest's monster frightened off comes home, and killed later it still counts") {
	for (const char* id : {"wolf_leader", "bear_old"}) {
		CAPTURE(id);
		Field f;
		f.tables.monsters = shipped().tables.monsters;
		f.region.text.monsters = {{.id = id, .x = 64.f, .z = 54.f}};
		f.enter("den");
		run(f, 1.f);
		afflicted(f, "dread");
		for (Character& c : f.party.members)
			c.health = c.healthMax = 100000;
		run(f, 10.f);
		const Monster& m = f.fight.monsters()[0];
		CHECK(m.z < 50.f); // it ran, past its place
		CHECK(f.party.members[0].health == 100000);
		f.body.x = f.body.z = 118.f; // the party goes away
		run(f, 40.f);
		CHECK(std::hypot(m.x - 64.f, m.z - 54.f) <= m.wander + 2.f);
		CHECK_FALSE(f.fight.cleared({id}));
		f.fight.killNearest(f.who());
		CHECK(f.fight.cleared({id}));
	}
}

TEST_CASE("monster-conditions: no one is kept out of a fight without end, whatever the mana") {
	// An expert of level 6 casts the spells at whichever monster is free; how long until the first bite, and
	// the share of five minutes the monsters could not act.
	struct Kept {
		float firstBite = 300.f, share = 0.f;
		int mana = 0;
	};
	const auto keep = [](const char* id, int count, const std::vector<std::string>& spells, int mana) {
		Field f;
		f.tables.monsters = shipped().tables.monsters;
		f.region.text.monsters.clear();
		for (int i = 0; i < count; i++)
			f.region.text.monsters.push_back({.id = id, .x = 60.f + 2.f * static_cast<float>(i), .z = 54.f});
		f.enter("den");
		Character& c = f.party.members[3];
		c.skills[static_cast<size_t>(Skill::Earth)] = c.skills[static_cast<size_t>(Skill::Mind)] = {6, Rank::Expert};
		c.spells = spells;
		c.mana = c.manaMax = mana;
		const auto health = [&] {
			int sum = 0;
			for (const Character& o : f.party.members)
				sum += o.health;
			return sum;
		};
		for (Character& o : f.party.members)
			o.health = o.healthMax = 1000000;
		Kept out;
		const int whole = health();
		float idle = 0.f;
		for (float t = 0.f; t < 300.f; t += 0.1f) {
			for (int i = 0; i < count; i++) {
				const Monster& m = f.fight.monsters()[static_cast<size_t>(i)];
				if (!canAct(m)) {
					idle += 0.1f;
					continue;
				}
				for (const std::string& id2 : spells) {
					const SpellRow& row = shippedSpell(id2);
					const Monster::Hardened& h = m.hardened[static_cast<size_t>(*row.afflicts)];
					const float seconds = static_cast<float>(lengthMinutes(row, {6, Rank::Expert}));
					if (f.fight.recovering(3) <= 0.f && c.mana >= row.mana &&
						std::ldexp(seconds, -h.times) >= MonsterTuning::CONDITION_LEAST)
						f.fight.cast(f.who(), 3, row, i, -1, 0);
				}
			}
			run(f, 0.1f);
			if (out.firstBite >= 300.f && health() < whole)
				out.firstBite = t;
		}
		out.share = idle / 300.f / static_cast<float>(count);
		out.mana = mana - c.mana;
		return out;
	};
	const Kept bear = keep("bear_old", 1, {"calm", "dread", "knock_down"}, 100000);
	CHECK(bear.firstBite < 180.f);
	CHECK(bear.share < 0.9f);
	CHECK(keep("bear_old", 1, {"knock_down"}, 100000).share < 0.1f);
	CHECK(keep("wolf", 5, {"calm", "dread", "knock_down"}, 84).firstBite < 10.f);
}

// --- The master spells (plan magic-master) ---

namespace {

constexpr SkillLevel MASTER = {7, Rank::Master}; // a scroll's

// The world's seconds pass, the party standing.
void passTime(Field& f, float seconds) {
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (float t = 0.f; t < seconds; t += 1.f / 30.f)
		f.fight.update(on, f.who(), 1.f / 30.f);
}

int lost(const Field& f, size_t monster) {
	return f.fight.monsters()[monster].row->hp - f.fight.monsters()[monster].health;
}

} // namespace

TEST_CASE("magic-master: Falling Fire: 12 balls of 15 round the target, none on the party; a roof takes them") {
	Field f;
	teach(f, "falling_fire", MASTER);
	rats(f, {{0.f, -15.f}, {1.5f, -15.f}, {0.f, -28.f}});
	f.enter("field");
	const int health = f.party.members[0].health;
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("falling_fire"), 0, -1, 0));
	CHECK(f.fight.missiles().size() == 12);
	flySpells(f, 1.5f);
	CHECK_FALSE(f.fight.missiles().empty()); // they fall one after another
	flySpells(f, 5.f);
	CHECK(f.fight.missiles().empty());
	CHECK(lost(f, 0) >= 15);
	CHECK(lost(f, 0) <= 12 * 15);
	CHECK(lost(f, 0) % 15 == 0);
	CHECK(lost(f, 2) == 0); // 13 m from the middle
	CHECK(f.party.members[0].health == health);

	Field roofed;
	teach(roofed, "falling_fire", MASTER);
	rats(roofed, {{0.f, -15.f}});
	Obstacle roof;
	roof.box = {.halfX = 12.f, .halfZ = 12.f, .height = 0.5f};
	roof.x = 64.f;
	roof.z = 49.f;
	roof.y = 5.f;
	roofed.decor.push_back(roof);
	roofed.enter("field");
	REQUIRE(roofed.fight.cast(roofed.who(), 3, shippedSpell("falling_fire"), 0, -1, 0));
	flySpells(roofed, 7.f);
	CHECK(lost(roofed, 0) == 0);
	CHECK(roofed.fight.missiles().empty());
}

TEST_CASE("magic-master: Falling Fire only under the sky, Sea of Flames only between walls: no mana spent") {
	Walled in;
	Character& egle = in.party.members[3];
	egle.spells = {"falling_fire", "sea_of_flames"};
	egle.skills[static_cast<size_t>(Skill::Fire)] = MASTER;
	egle.mana = egle.manaMax = 200;
	CHECK_FALSE(in.fight.cast(in.who(), 3, spellRow(in.tables, "falling_fire"), 0, -1, 0));
	CHECK(says(in.fight.takeEvents(), "Falling Fire needs the open sky"));
	CHECK(egle.mana == 200);
	REQUIRE(in.fight.cast(in.who(), 3, spellRow(in.tables, "sea_of_flames"), -1, -1, 0));
	CHECK(in.fight.monsters()[0].health == 100); // behind the wall: not in sight
	CHECK(egle.mana == 175);

	Field out;
	const Character& c = teach(out, "sea_of_flames", MASTER);
	out.enter("field");
	CHECK_FALSE(out.fight.cast(out.who(), 3, shippedSpell("sea_of_flames"), -1, -1, 0));
	CHECK(says(out.fight.takeEvents(), "needs walls and a roof"));
	CHECK(c.mana == 200);
	CHECK(out.fight.recovering(3) == 0.f);
}

TEST_CASE("magic-master: Burning Cloak: every 3 seconds each enemy within 3 m; no beast that means no harm") {
	Field f;
	teach(f, "burning_cloak", MASTER);
	rats(f, {{0.f, -2.f}, {0.f, 40.f}});
	f.tables.monsters[0].temper = Temper::Hostile;
	f.tables.monsters[0].speed = 0.f;
	f.tables.monsters[0].damage = {};
	f.tables.monsters[0].attack = -100;
	f.enter("field");
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("burning_cloak"), -1, -1, 0));
	REQUIRE(partyBuff(f.party, SpellEffect::Cloak) != nullptr);
	CHECK(partyBuff(f.party, SpellEffect::Cloak)->until - f.who().minutes == doctest::Approx(21.0));
	passTime(f, 0.1f);
	CHECK(lost(f, 0) == 11); // 4 + 1 a level
	passTime(f, 6.2f);
	CHECK(lost(f, 0) == 33);
	CHECK(lost(f, 1) == 0);
	f.fight.burnNear(f.who()); // a round of the turn mode
	CHECK(lost(f, 0) == 44);
	f.party.buffs.clear();
	passTime(f, 4.f);
	CHECK(lost(f, 0) == 44);

	Field calm;
	teach(calm, "burning_cloak", MASTER);
	rats(calm, {{0.f, -2.f}});
	calm.enter("field"); // a peaceful rat
	REQUIRE(calm.fight.cast(calm.who(), 3, shippedSpell("burning_cloak"), -1, -1, 0));
	passTime(calm, 1.f);
	CHECK(lost(calm, 0) == 0);
	CHECK_FALSE(calm.fight.monsters()[0].hostile);
}

TEST_CASE("magic-master: Crushing Air lands at once, past a tree; not on one out of sight or range") {
	Field f;
	Character& egle = teach(f, "crushing_air", MASTER);
	rats(f, {{0.f, -10.f}, {0.f, -60.f}});
	wall(f, 64.f, 59.f, 1.f, 0.3f); // a tree's box: a bolt would stop at it
	f.enter("field");
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("crushing_air"), 1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "too far"));
	CHECK(egle.mana == 200);
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("crushing_air"), 0, -1, 0));
	CHECK(f.fight.missiles().empty());
	CHECK(lost(f, 0) >= 12 + 7);
	CHECK(lost(f, 0) <= 12 + 70);
	Walled in;
	in.party.members[3].spells = {"crushing_air"};
	in.party.members[3].mana = 200;
	CHECK_FALSE(in.fight.cast(in.who(), 3, spellRow(in.tables, "crushing_air"), 0, -1, 0));
	CHECK(says(in.fight.takeEvents(), "out of sight"));
}

TEST_CASE("magic-master: Ice Burst slows those near where it hits, Stone Rain batters them") {
	for (const auto& [id, least, most] : {std::tuple{"ice_burst", 19, 40}, {"stone_rain", 27, 27}}) {
		CAPTURE(id);
		Field f;
		teach(f, id, MASTER);
		rats(f, {{0.f, -12.f}, {4.5f, -12.f}, {0.f, -20.f}});
		f.enter("field");
		REQUIRE(f.fight.cast(f.who(), 3, shippedSpell(id), 0, -1, 0));
		flySpells(f, 2.f);
		for (const size_t i : {0U, 1U}) {
			CHECK(lost(f, i) >= least);
			CHECK(lost(f, i) <= most);
			CHECK(hasCondition(f.fight.monsters()[i], MonsterCondition::Slowed) == (std::string(id) == "ice_burst"));
		}
		CHECK(lost(f, 2) == 0);
	}
}

TEST_CASE("magic-master: Unseen: a hostile one does not come; a blow, a shot, a spell at one ends it") {
	const auto unseen = [](Field& f) {
		teach(f, "unseen", MASTER);
		f.tables.monsters[0].temper = Temper::Hostile;
		f.enter("field");
		REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("unseen"), -1, -1, 0));
		CHECK(partyBuff(f.party, SpellEffect::Unseen)->until == doctest::Approx(70.0));
		f.fight.readyAll();
	};
	Field f;
	rats(f, {{0.f, -2.f}});
	unseen(f);
	passTime(f, 5.f);
	CHECK(f.fight.hostile() == 0);
	int selected = 0;
	REQUIRE(f.fight.attack(f.who(), selected, 0, 0)); // whoever can reach
	CHECK(partyBuff(f.party, SpellEffect::Unseen) == nullptr);
	CHECK(says(f.fight.takeEvents(), "gives itself away"));
	passTime(f, 1.f);
	CHECK(f.fight.hostile() == 1);

	// One after the party: refused; were it on all the same (a map entered), that one forgets the party.
	f.fight.readyAll();
	f.party.members[3].mana = 200;
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("unseen"), -1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "they have seen the party"));
	CHECK(f.party.members[3].mana == 200);
	addBuff(f.party.buffs, {"unseen", SpellEffect::Unseen, Skill::Air, Rank::Master, 0, 1000.0});
	passTime(f, 0.5f);
	CHECK(f.fight.hostile() == 0);

	Field spell;
	rats(spell, {{0.f, -6.f}});
	teach(spell, "calm", {4, Rank::Expert});
	unseen(spell);
	REQUIRE(spell.fight.cast(spell.who(), 3, shippedSpell("calm"), 0, -1, 0));
	CHECK(partyBuff(spell.party, SpellEffect::Unseen) == nullptr);

	Field bless; // a spell on the party alone keeps it
	rats(bless, {{0.f, -6.f}});
	teach(bless, "bless", {4, Rank::Expert});
	unseen(bless);
	REQUIRE(bless.fight.cast(bless.who(), 3, shippedSpell("bless"), -1, -1, 0));
	CHECK(partyBuff(bless.party, SpellEffect::Unseen) != nullptr);
}

TEST_CASE("magic-master: Way Home: the fight tells the game once; refused with an enemy within 30 m") {
	Field f;
	const Character& egle = teach(f, "way_home", MASTER);
	rats(f, {{0.f, -25.f}});
	f.tables.monsters[0].sight = 5.f;
	f.enter("field");
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("way_home"), -1, -1, 0)); // a peaceful rat
	CHECK(f.fight.takeHomeward());
	CHECK_FALSE(f.fight.takeHomeward());
	CHECK(egle.mana == 180);
	f.tables.monsters[0].temper = Temper::Hostile;
	f.enter("other");
	f.fight.readyAll();
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("way_home"), -1, -1, 0));
	CHECK(says(f.fight.takeEvents(), "there are enemies nearby"));
	CHECK_FALSE(f.fight.takeHomeward());
	CHECK(egle.mana == 180);
}

TEST_CASE("magic-master-self: Soul Lash within 4 m alone, at once; too far: no mana spent") {
	Field f;
	const Character& egle = teach(f, "soul_lash", MASTER);
	rats(f, {{0.f, -3.f}, {0.f, -15.f}});
	f.enter("field");
	const int mana = egle.mana;
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("soul_lash"), 1, -1, 0));
	CHECK(egle.mana == mana);
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("soul_lash"), 0, -1, 0));
	CHECK(f.fight.missiles().empty());
	CHECK(egle.mana == mana - 15);
	CHECK(lost(f, 0) >= 10 + 7 * 2);
	CHECK(lost(f, 0) <= 10 + 7 * 8);
	CHECK(lost(f, 1) == 0);
}

TEST_CASE("magic-master-self: Great Dread: every enemy in sight runs; not one that means no harm, not the undead") {
	const auto scared = [](Temper temper, int mindResist) {
		Field f;
		teach(f, "great_dread", MASTER);
		rats(f, {{0.f, -6.f}, {4.f, -10.f}, {0.f, 12.f}});
		f.tables.monsters[0].temper = temper;
		f.tables.monsters[0].resist[static_cast<size_t>(DamageType::Mind)] = mindResist;
		f.enter("field");
		REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("great_dread"), -1, -1, 0));
		int n = 0;
		for (const Monster& m : f.fight.monsters())
			n += hasCondition(m, MonsterCondition::Frightened) ? 1 : 0;
		return n;
	};
	CHECK(scared(Temper::Hostile, 0) == 2); // the third is behind the party
	CHECK(scared(Temper::Hostile, 100) == 0);
	CHECK(scared(Temper::Peaceful, 0) == 0);
}

TEST_CASE("magic-master-self: Call Back in a fight: the dead one stands up, a living one costs nothing") {
	Field f;
	const Character& egle = teach(f, "call_back", MASTER);
	f.enter("field");
	const int mana = egle.mana;
	CHECK_FALSE(f.fight.cast(f.who(), 3, shippedSpell("call_back"), -1, 0, 0));
	CHECK(egle.mana == mana);
	loseHealth(f.party.members[0], 1000);
	REQUIRE(f.fight.cast(f.who(), 3, shippedSpell("call_back"), -1, 0, 0));
	CHECK(f.party.members[0].health == 1);
	CHECK(egle.mana == mana - 20);
}

// --- Monsters against monsters (plan monsters-fight-monsters) ---

namespace {

// A wolf (1000 health, a sure hit of 10) north of the party, its enemy the deer beside it.
struct Feud : Field {
	explicit Feud(int deerHealth = 30, float z = 50.f) {
		MonsterRow wolf = ratRow();
		wolf.id = wolf.name = wolf.family = "wolf";
		wolf.temper = Temper::Peaceful;
		wolf.hp = 1000;
		wolf.attack = 500;
		wolf.damage = {0, 0, 10};
		wolf.enemies = {"deer"};
		MonsterRow deer = ratRow();
		deer.id = deer.name = deer.family = "deer";
		deer.temper = Temper::Peaceful;
		deer.animal = true;
		deer.hp = deerHealth;
		deer.attack = 0;
		deer.damage = {0, 0, 1};
		deer.xp = 400;
		tables.monsters = {wolf, deer};
		region.text.monsters = {{.id = "wolf", .x = 64.f, .z = z}, {.id = "deer", .x = 64.f, .z = z - 4.f}};
		enter("field");
	}
	std::vector<FightEvent> watch(float seconds, bool blows = true) {
		const OutdoorGround ground(region);
		const ObstacleGround on(ground, decor);
		std::vector<FightEvent> seen;
		for (float t = 0.f; t < seconds; t += 1.f / 60.f) {
			fight.update(on, who(), 1.f / 60.f, blows);
			std::ranges::move(fight.takeEvents(), std::back_inserter(seen));
		}
		return seen;
	}
	[[nodiscard]] const Monster& deer() const { return fight.monsters()[1]; }
	[[nodiscard]] std::int64_t experience() const {
		std::int64_t sum = 0;
		for (const Character& c : party.members)
			sum += c.experience;
		return sum;
	}
};

} // namespace

TEST_CASE("monsters-fight-monsters: a monster's kill: no experience, no lost standing, a corpse to loot, one message") {
	Feud f;
	const std::int64_t before = f.experience();
	const std::vector<FightEvent> seen = f.watch(12.f);
	REQUIRE_FALSE(f.deer().alive());
	CHECK(f.experience() == before);
	CHECK(f.fight.takePrey().empty());
	CHECK(says(seen, "wolf kills deer"));
	CHECK_FALSE(says(seen, "experience"));
	CHECK(f.fight.corpses() == 1);
	CHECK(f.fight.hostile() == 0);
	CHECK_FALSE(f.fight.enemyNear(64.f, 64.f, 60.f)); // the party may rest beside it
	for (const Character& c : f.party.members)
		CHECK(c.health > 0);
}

TEST_CASE("monsters-fight-monsters: the last hit decides: the party's gives all the experience, the wolf's none") {
	Feud f(35);
	const std::int64_t before = f.experience();
	SUBCASE("the wolf hurt it, the party kills it") {
		f.watch(3.f);
		REQUIRE(f.deer().alive());
		REQUIRE(f.deer().health < 35);
		f.body.z = f.deer().z - 1.5f; // beside it, the wolf behind it
		f.body.x = f.deer().x;
		f.fight.killNearest(f.who());
		REQUIRE_FALSE(f.deer().alive());
		CHECK(f.experience() > before);
	}
	SUBCASE("the party hurt it, the wolf kills it") {
		f.party.members[0].doll[static_cast<size_t>(Slot::Ranged)].id = "bow";
		int selected = 0;
		static_cast<void>(f.fight.attack(f.who(), selected, 1, 0));
		f.watch(15.f);
		REQUIRE_FALSE(f.deer().alive());
		CHECK(f.experience() == before);
	}
}

TEST_CASE("wolves-hunt-deer: a deer the party hurt, then killed in a hunt: no experience, no lost standing") {
	Feud f(35);
	for (MonsterRow& row : f.tables.monsters) {
		if (row.id == "wolf")
			row.hunts = std::exchange(row.enemies, {});
		else
			row.temper = Temper::Timid, row.speed = 0.5f; // too slow to get away
	}
	f.enter("field");
	const std::int64_t before = f.experience();
	f.party.members[0].doll[static_cast<size_t>(Slot::Ranged)].id = "bow";
	int selected = 0;
	static_cast<void>(f.fight.attack(f.who(), selected, 1, 0));
	const std::vector<FightEvent> seen = f.watch(20.f);
	REQUIRE_FALSE(f.deer().alive());
	CHECK(f.deer().struck);
	CHECK(f.experience() == before);
	CHECK(f.fight.takePrey().empty());
	CHECK(says(seen, "wolf kills deer"));
}

TEST_CASE("monsters-fight-monsters: armour and resistance count between monsters") {
	Feud f(30);
	f.tables.monsters[1].resist[static_cast<size_t>(DamageType::Physical)] = IMMUNE;
	f.watch(8.f);
	CHECK(f.deer().alive());
	CHECK(f.deer().health == 30);
}

TEST_CASE("monsters-fight-monsters: an archer's arrow and a caster's spell hit the monster they fly at") {
	Feud f(500);
	f.tables.monsters[0].shot = {0, 0, 7};
	f.tables.monsters[0].shotRange = 20.f;
	f.region.text.monsters[1].z = 36.f; // 14 m
	SUBCASE("an arrow") {}
	SUBCASE("a spell") {
		f.tables.monsters[0].shotType = DamageType::Fire;
		f.tables.monsters[0].shotName = "Fire breath";
	}
	f.here.clear();
	f.enter("field");
	const std::array<int, 4> before =
		{f.party.members[0].health, f.party.members[1].health, f.party.members[2].health, f.party.members[3].health};
	f.watch(2.5f);
	CHECK(f.deer().health == 493);
	for (size_t i = 0; i < before.size(); i++)
		CHECK(f.party.members[i].health == before[i]);
}

TEST_CASE("monsters-fight-monsters: in turn mode a monster on another strikes in the round, one far off does not") {
	const auto strikes = [](float z) {
		Feud f(500, z);
		f.watch(4.f, false); // the monsters' walk phase: no blows
		REQUIRE(f.deer().health == 500);
		const std::vector<int> strikers = f.fight.strikers(f.who());
		for (const int i : strikers)
			f.fight.strike(f.who(), i);
		return std::pair{std::ranges::contains(strikers, 0), 500 - f.deer().health};
	};
	CHECK(strikes(50.f) == std::pair{true, 10});
	CHECK(strikes(10.f) == std::pair{false, 0});
}

TEST_CASE("monster-info: a ray finds the nearest monster it hits, its corpse too, not a looted one or a miss") {
	Field f;
	f.region.text.monsters = {{.id = "test-rat", .x = 64.f, .z = 62.5f}, {.id = "test-rat", .x = 64.f, .z = 58.f}};
	f.enter("field");
	REQUIRE(f.fight.monsters().size() == 2);
	const ViewRay north{.x = 64.f, .y = 0.4f, .z = 64.f};
	CHECK(f.fight.pick(north) == 0); // of two in line the nearer
	CHECK(f.fight.pick({.x = 64.f, .y = 0.4f, .z = 60.f}) == 1); // the other lies behind the eye
	CHECK(f.fight.pick({.x = 61.f, .y = 0.4f, .z = 64.f}) == -1); // 3 m beside them
	CHECK(f.fight.pick({.x = 64.f, .y = 0.4f, .z = 64.f, .dz = 1.f}) == -1); // looking away
	f.fight.killNearest(f.who());
	const OutdoorGround ground(f.region);
	const ObstacleGround on(ground, f.decor);
	for (int i = 0; i < 120; i++)
		f.fight.update(on, f.who(), 1.f / 60.f);
	REQUIRE(f.fight.corpses() == 1);
	const Monster& corpse = f.fight.monsters()[0];
	const ViewRay down{.x = corpse.x, .y = 2.f, .z = corpse.z, .dy = -1.f, .dz = 0.f};
	CHECK(f.fight.pick(down) == 0);
	REQUIRE(f.fight.corpseInReach(f.who()) == 0);
	f.fight.loot(f.who(), 0, 0, oneCell);
	CHECK(f.fight.pick(down) == -1);
}

TEST_CASE("monster-combat: a respawn brings the monsters back and forgets the kills, over a trip too") {
	Field f;
	f.enter("field");
	f.fight.killNearest(f.who());
	CHECK(f.fight.alive() == 0);
	f.fight.respawn(f.tables, f.decor);
	CHECK(f.fight.alive() == 1);
	CHECK(f.fight.corpses() == 0);
	f.enter("elsewhere");
	CHECK(f.maps["field"].kills.empty());
	f.enter("field");
	CHECK(f.fight.alive() == 1);
}
