// The fire proving grounds (plan fire-proving-grounds): an indoor map's spell marks (`mark`: read and checked, struck
// by a missile of its own spell only, a set of them opens its door for good, what they block, the save), and the
// shipped dungeon played through its marks by a party with nothing but scrolls.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/scrolls.h"
#include "../../src/world/links.h"
#include "../../src/world/map_check.h"
#include "../../src/world/movers.h"
#include "../../src/world/region.h"
#include "../../src/world/spell_marks.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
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

const Carries NO_KEYS = [](std::string_view) { return false; };

const std::string ROOTS =
	"mark roots dry_roots 6 0 2 spell fire_bolt becomes dry_roots_burnt yaw 90 hint Dry roots says "
	"They burn\n";
const std::string BOWLS = "mark one fire_bowl 2 0 1 spell fire_bolt becomes fire_bowl_lit moves gate\n"
						  "mark two fire_bowl 2 0 3 spell fire_bolt becomes fire_bowl_lit moves gate\n";
const std::string GATE = "mover gate ceil 0 3 speed 1 trigger switch\n";

// A room (x 0 to 4), a passage the dry roots shut (4 to 8), a gate (8 to 8.5) and a room behind it, with `lines`.
IndoorMap rooms(const std::string& lines, MapErrors& errors) {
	IndoorMap map = parseIndoorText(
		"indoor rooms\ntextures hearth_floor hearth_ceiling hearth_wall\nentrance in 1 0 2\n"
		"sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nsector way floor 0 ceil 3 poly 4,0 8,0 8,4 4,4\n"
		"sector gate floor 0 ceil 3 poly 8,0 8.5,0 8.5,4 8,4\nsector end floor 0 ceil 3 poly 8.5,0 12,0 12,4 8.5,4\n" +
			lines,
		errors
	);
	checkIndoor(map, shipped().tables, errors);
	return map;
}

// The one error `lines` give.
std::string errorOf(const std::string& lines) {
	MapErrors errors("m");
	rooms(lines, errors);
	for (const std::string& e : errors.all())
		CAPTURE(e);
	REQUIRE(errors.all().size() == 1);
	return errors.all()[0];
}

IndoorMap dungeon() {
	std::vector<std::string> errors;
	std::optional<IndoorMap> map = loadIndoor(
		Paths::findDir(CONTENT_DIR "maps", "fire-proving-grounds"),
		shipped().tables,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(map.has_value());
	return *std::move(map);
}

// The default party on an indoor map with its marks, its monsters left out.
struct Hall {
	IndoorMap map;
	SpellMarks marks;
	Party party = defaultParty(shipped().party);
	Body body;
	float yaw = 0.f;
	ModelInfo info;
	FightState fight{1};
	std::vector<std::string> errors;

	explicit Hall(IndoorMap from) : map(std::move(from)), marks(map, shipped().tables) {
		map.monsters.clear();
		fight.enter(
			MonsterGround(map, &marks),
			shipped().tables,
			{},
			MapState{},
			[this](const MonsterRow&, std::vector<std::string>&) { return &info; },
			errors
		);
	}
	void stand(float x, float z, float yawDeg) {
		body.x = x;
		body.z = z;
		body.sector = map.sectorUnder(x, 0.f, z, 0.5f);
		REQUIRE(body.sector >= 0);
		body.feet = map.sectors[static_cast<size_t>(body.sector)].floorAt(x, z);
		yaw = yawDeg;
	}
	FightParty who() { return {&shipped().tables, &shipped().party, &party, &body, yaw}; }
	// Darius, a Fighter without magic, reads `item`; true when it was cast. The missile flies to its end.
	bool read(const char* item) {
		const ItemRow* scroll = shipped().tables.item(item);
		REQUIRE(scroll != nullptr);
		Character& reader = party.members[0];
		fight.readyAll();
		reader.inventory = {};
		REQUIRE(reader.inventory.place(Item{item}, 0, 0, {1, 2}));
		const bool cast = fight.cast(who(), 0, *shipped().tables.spell(scroll->casts), -1, -1, 0, scroll);
		for (int i = 0; i < 120 && !fight.missiles().empty(); i++)
			fight.flyMissiles(who(), 1.f / 60.f);
		return cast;
	}
	bool says(const std::string& text) {
		return std::ranges::any_of(fight.takeEvents(), [&](const FightEvent& e) { return e.text == text; });
	}
};

} // namespace

TEST_CASE("fire-proving-grounds: a mark line is read, its words to the line's end") {
	MapErrors errors("m");
	const IndoorMap map = rooms(ROOTS + BOWLS + GATE, errors);
	CHECK(errors.empty());
	REQUIRE(map.marks.size() == 3);
	const IndoorMark& m = map.marks[0];
	CHECK(m.id == "roots");
	CHECK(m.decor == "dry_roots");
	CHECK(m.becomes == "dry_roots_burnt");
	CHECK(m.spell == "fire_bolt");
	CHECK(m.yawDeg == 90.f);
	CHECK(m.hint == "Dry roots");
	CHECK(m.says == "They burn");
	CHECK(m.moves.empty());
	CHECK(map.marks[1].moves == std::vector<std::string>{"gate"});
}

TEST_CASE("fire-proving-grounds: a mark that could not be struck, or could shut the party in, is an error") {
	const auto mark = [](const std::string& decor, const std::string& spell, const std::string& rest = "") {
		return "mark m " + decor + " 2 0 2 spell " + spell + " becomes none" + rest + "\n";
	};
	CHECK(errorOf(mark("no_such", "fire_bolt")).contains("unknown decor 'no_such'"));
	CHECK(errorOf(mark("dry_roots_burnt", "fire_bolt")).contains("nothing to hit"));
	CHECK(errorOf(mark("fire_bowl", "no_such")).contains("unknown spell 'no_such'"));
	CHECK(errorOf(mark("fire_bowl", "bless")).contains("no missile"));
	CHECK(errorOf(mark("fire_bowl", "fire_bolt", " moves end")).contains("'end' has no mover"));
	const std::string moves = mark("fire_bowl", "fire_bolt", " moves gate");
	CHECK(errorOf(moves + "mover gate ceil 3 0 speed 1 trigger switch\n").contains("stays open"));
	CHECK(errorOf(moves + "mover gate ceil 0 3 speed 1 trigger use\n").contains("stays open"));
	CHECK(errorOf(moves + "switch room wall 3 moves gate\n" + GATE).contains("could shut behind the party"));
	CHECK(errorOf(ROOTS + ROOTS).contains("roots"));
}

TEST_CASE("fire-proving-grounds: a Fire Bolt burns the roots away; another spell's bolt changes nothing") {
	MapErrors errors("m");
	Hall hall(rooms(ROOTS, errors));
	REQUIRE(errors.empty());
	hall.stand(1.f, 2.f, 270.f);
	const auto blocks = [&] {
		std::vector<Obstacle> out;
		hall.marks.addObstacles(out);
		return !out.empty();
	};
	const auto seen = [&] { return MonsterGround(hall.map, &hall.marks).clear(1.f, 1.6f, 2.f, 11.f, 1.6f, 2.f); };
	CHECK(blocks());
	CHECK_FALSE(seen());

	// Aimed at (a click): the water flies there and stops.
	const SpellRow& jet = *shipped().tables.spell("water_jet");
	hall.party.members[3].spells.emplace_back("water_jet");
	hall.party.members[3].mana = 50;
	const int aimed = hall.fight.pickMark(hall.who(), {1.f, 1.6f, 2.f, 1.f, 0.f, 0.f});
	CHECK(aimed == 0);
	REQUIRE(hall.fight.cast(hall.who(), 3, jet, -1, -1, 0, nullptr, aimed));
	for (int i = 0; i < 120 && !hall.fight.missiles().empty(); i++)
		hall.fight.flyMissiles(hall.who(), 1.f / 60.f);
	CHECK(hall.fight.missiles().empty());
	CHECK_FALSE(hall.marks.all()[0].struck);
	CHECK(blocks());
	// At nothing: no mark is a water jet's to choose.
	CHECK_FALSE(hall.read("rune_stick_water_jet"));

	CHECK_FALSE(hall.fight.takeEvents().empty());
	const auto hinted = [&] { return hall.fight.markInView(hall.who(), nullptr, 5.f); }; // whose hint shows
	CHECK(hinted() == -1); // too far
	hall.stand(3.f, 2.f, 270.f);
	CHECK(hinted() == 0);
	hall.stand(3.f, 2.f, 90.f);
	CHECK(hinted() == -1);
	hall.stand(1.f, 2.f, 90.f); // its back to them
	CHECK_FALSE(hall.read("rune_stick_fire_bolt"));
	hall.stand(1.f, 2.f, 270.f);
	CHECK(hall.read("rune_stick_fire_bolt"));
	CHECK(hall.says("They burn"));
	CHECK(hall.marks.all()[0].struck);
	CHECK(hall.marks.takeStruck() == std::vector<size_t>{0});
	CHECK(hall.marks.takeStruck().empty());
	CHECK_FALSE(blocks());
	CHECK(seen());
	hall.stand(3.f, 2.f, 270.f);
	CHECK(hinted() == -1); // burnt
	hall.stand(1.f, 2.f, 270.f);
	CHECK_FALSE(hall.read("rune_stick_fire_bolt")); // nothing left to burn: the scroll is kept
	CHECK(hall.party.members[0].inventory.items().size() == 1);
}

TEST_CASE("fire-proving-grounds: the door opens with the last of its bowls, and stays open") {
	MapErrors errors("m");
	IndoorMap map = rooms(BOWLS + GATE, errors);
	REQUIRE(errors.empty());
	SpellMarks marks(map, shipped().tables);
	MapMovers movers(map);
	const float shut = map.sectors[2].ceilingAt(8.2f, 2.f);
	CHECK(marks.strike(0));
	CHECK_FALSE(marks.strike(0));
	CHECK(marks.open().empty());
	CHECK(marks.strike(1));
	CHECK(marks.open() == std::vector<std::string>{"gate"});
	movers.open(marks.open());
	Body body;
	body.x = 1.f;
	body.z = 2.f;
	body.sector = 0;
	const auto run = [&](int seconds) {
		bool arrived = false;
		for (int i = 0; i < seconds * 60; i++)
			arrived = movers.update(body, 1.f / 60.f, NO_KEYS).arrived || arrived;
		return arrived;
	};
	CHECK(run(5));
	CHECK(shut == doctest::Approx(0.f));
	CHECK(map.sectors[2].ceilingAt(8.2f, 2.f) == doctest::Approx(3.f));
	movers.open(marks.open()); // again, as on coming back: nothing for one that is open
	CHECK_FALSE(run(20));
	CHECK(map.sectors[2].ceilingAt(8.2f, 2.f) == doctest::Approx(3.f));

	SpellMarks back(map, shipped().tables);
	back.restore(marks.store());
	CHECK(back.open() == marks.open());
	CHECK(back.takeStruck().empty()); // they were so before the party came
	back.restore({"gone_from_the_map"});
}

TEST_CASE("fire-proving-grounds: the struck marks are saved; a save before them has none") {
	const PartyTables& party = shipped().party;
	GameState g = newGameState(party, defaultParty(party), {.mapDir = "pagirys"});
	g.maps["fire-proving-grounds"].marks = {"bowl_east", "roots_north"};
	const SaveTables tables{shipped().tables, party, MEDIA_DIR};
	SaveHead head;
	head.map = g.mapDir;
	std::string text = writeSave(g, head), error;
	std::vector<std::string> warnings;
	auto back = readSave(text, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(back->maps.at("fire-proving-grounds").marks == g.maps.at("fire-proving-grounds").marks);
	for (size_t at = 0; (at = text.find("\nmark\t")) != std::string::npos;)
		text.erase(at + 1, text.find('\n', at + 1) - at);
	back = readSave(text, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK((!back->maps.contains("fire-proving-grounds") || back->maps.at("fire-proving-grounds").marks.empty()));
}

TEST_CASE("fire-proving-grounds: the map checker walks through the marks, and names one no place has in line") {
	const auto check = [](const std::string& lines) {
		MapErrors errors("m");
		CheckedMap map;
		map.dir = "maps/rooms";
		map.tables = &shipped().tables;
		map.indoor = rooms(lines, errors);
		REQUIRE(errors.empty());
		return checkMap(map, [](const std::string&) { return nullptr; });
	};
	const auto has = [](const std::vector<std::string>& lines, const std::string& part) {
		return std::ranges::any_of(lines, [&](const std::string& l) { return l.contains(part); });
	};
	const std::string inn = "door end 1 screen smithy_test\n";
	const MapReport good = check(ROOTS + BOWLS + GATE + inn);
	CHECK(good.errors.empty());
	CHECK(has(good.notes, "needs the spell fire_bolt"));
	// The second bowl behind the door it opens.
	const MapReport bad = check(
		"mark one fire_bowl 2 0 1 spell fire_bolt becomes fire_bowl_lit moves gate\n"
		"mark two fire_bowl 10 0 1 spell fire_bolt becomes fire_bowl_lit moves gate\n" +
		GATE + inn
	);
	CHECK(has(bad.errors, "mark two is out of reach"));
	CHECK(has(bad.errors, "the door is out of reach"));
}

TEST_CASE("fire-proving-grounds: the shipped dungeon: its door in Pagirys, the Proof once, dead that fire burns") {
	const Tables& tables = shipped().tables;
	const IndoorMap map = dungeon();
	REQUIRE(map.doors.size() == 1);
	CHECK(map.doors[0].exit);
	CHECK(map.doors[0].map == "pagirys");
	std::vector<std::string> errors;
	const std::optional<Region> pagirys = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), tables, errors);
	REQUIRE(pagirys.has_value());
	const auto door = std::ranges::find(pagirys->text.doors, "fire-proving-grounds", &RegionDoor::map);
	REQUIRE(door != pagirys->text.doors.end());
	CHECK(map.entrance(door->entrance) != nullptr);

	REQUIRE(map.items.size() == 1);
	CHECK(map.items[0].item == "proof_of_fire");

	const Monsters monsters(MonsterGround(map), tables, {}, 1);
	std::map<std::string, int> count;
	for (const Monster& m : monsters.all) {
		count[m.row->id]++;
		CHECK(map.sectorHolding(m.x, m.y, m.z) >= 0);
		CHECK(m.row->resist[static_cast<size_t>(DamageType::Fire)] == 0);
		CHECK(m.row->resist[static_cast<size_t>(DamageType::Physical)] > 0);
		for (const DamageType type : {DamageType::Air, DamageType::Water, DamageType::Earth})
			CHECK(m.row->resist[static_cast<size_t>(type)] >= 50);
	}
	CHECK(count["withered"] == 12);
	CHECK(count["withered_keeper"] == 4);
	CHECK(tables.monster("withered")->hp > tables.monster("bat_giant")->hp); // a tier above the bat cave
}

TEST_CASE("fire-proving-grounds: a Fighter with four Fire Bolt scrolls opens the way to the Proof") {
	Hall hall(dungeon());
	hall.stand(44.f, 30.f, 0.f);
	CHECK(hall.read("rune_stick_fire_bolt"));
	CHECK(hall.says("The dry roots flare up and fall to ash"));
	CHECK(hall.marks.open().empty());
	hall.stand(14.f, 12.f, 0.f); // the middle of the bowls' hall
	CHECK(hall.read("rune_stick_fire_bolt"));
	hall.stand(14.f, 12.f, 90.f);
	CHECK(hall.read("rune_stick_fire_bolt"));
	CHECK(hall.marks.open().empty());
	hall.stand(14.f, 12.f, 228.f);
	CHECK(hall.read("rune_stick_fire_bolt"));
	CHECK(hall.marks.open() == std::vector<std::string>{"stone_door"});
}

TEST_CASE("fire-proving-grounds: saved while the door rises, it goes on rising after the load") {
	MapErrors errors("m");
	IndoorMap map = rooms(BOWLS + GATE, errors), fresh = rooms(BOWLS + GATE, errors);
	REQUIRE(errors.empty());
	Body body;
	body.x = 1.f;
	body.z = 2.f;
	body.sector = 0;
	MapMovers movers(map);
	movers.open({"gate"});
	for (int i = 0; i < 60; i++) // half way up at most: 3 m at 1 m a second
		movers.update(body, 1.f / 60.f, NO_KEYS);
	const float half = map.sectors[2].ceilingAt(8.2f, 2.f);
	CHECK(half > 0.5f);
	CHECK(half < 2.f);

	MapMovers loaded(fresh);
	loaded.restore(movers.store());
	CHECK(fresh.sectors[2].ceilingAt(8.2f, 2.f) == doctest::Approx(half));
	loaded.open({"gate"}); // the lit bowls, as on every coming in
	for (int i = 0; i < 5 * 60; i++)
		loaded.update(body, 1.f / 60.f, NO_KEYS);
	CHECK(fresh.sectors[2].ceilingAt(8.2f, 2.f) == doctest::Approx(3.f));
}
