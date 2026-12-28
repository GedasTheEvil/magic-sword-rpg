// A church's and a temple's services (plan church-temple): healing the whole party for the building's price, a
// donation; refused to a short purse; their tiles, also without a shared tongue; Kernavė's church and temple, the
// temple in Laumkiemis' grove (plan grove-temple).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/render/flame_light.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/temple.h"
#include "../../src/world/region.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

using Kind = TalkOption::Kind;

void set(Character& c, Condition condition) { c.conditions.set(static_cast<size_t>(condition)); }

// Four healthy members, 20 health and 5 of 10 mana each.
Party party(int gold) {
	Party p;
	p.gold = gold;
	for (Character& c : p.members) {
		c.health = c.healthMax = 20;
		c.mana = 5;
		c.manaMax = 10;
	}
	return p;
}

struct World {
	Tables tables;
	PartyTables partyTables;
	std::map<std::string, Talk> talk;
};

const World& world() {
	static const World w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables.has_value());
		REQUIRE(partyTables.has_value());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return World{*tables, *partyTables, talk};
	}();
	return w;
}

// The first one inside the building, on its screen.
Talker keeper(const char* building) {
	const std::vector<const NpcRow*> inside = world().tables.peopleIn(building);
	REQUIRE_FALSE(inside.empty());
	return {
		inside[0],
		&world().talk.at(inside[0]->talk),
		nullptr,
		servicesOf(world().tables, world().tables.building(building), *inside[0])
	};
}

std::vector<TalkOption> options(const Talker& who, const Party& p) {
	return talkOptions(who, p, world().tables, world().partyTables);
}

TalkAct take(const TalkOption& option, const Talker& who, Party& p) {
	return act(option, who, p, world().tables, world().partyTables, 0, [](const ItemRow&) { return ItemCells{}; });
}

} // namespace

TEST_CASE("church-temple: healing takes the price and gives everyone full health and no condition, the dead too") {
	Party p = party(60);
	p.members[0].health = 3;
	set(p.members[1], Condition::Diseased);
	set(p.members[1], Condition::Cursed);
	p.members[2].health = -30;
	set(p.members[2], Condition::Dead);
	set(p.members[3], Condition::Stoned);
	CHECK(canHeal(p, 50) == HealCheck::Ok);
	CHECK(healParty(p, 50) == HealCheck::Ok);
	CHECK(p.gold == 10);
	for (const Character& c : p.members) {
		CHECK(c.health == 20);
		CHECK(c.conditions.none());
		CHECK(c.mana == 5); // mana is rest's
	}
}

TEST_CASE("church-temple: no healing for a short purse or a healthy party") {
	Party poor = party(49);
	poor.members[0].health = 3;
	CHECK(healParty(poor, 50) == HealCheck::Gold);
	CHECK(poor.gold == 49);
	CHECK(poor.members[0].health == 3);

	Party healthy = party(100);
	CHECK(healParty(healthy, 50) == HealCheck::Healthy);
	CHECK(healthy.gold == 100);
}

TEST_CASE("church-temple: a donation takes its price, not from a short purse") {
	Party p = party(70);
	CHECK(donate(p, 50));
	CHECK(p.gold == 20);
	CHECK_FALSE(donate(p, 50));
	CHECK(p.gold == 20);
}

TEST_CASE("church-temple: the heal and donate cells of buildings.tsv") {
	MapErrors errors("b");
	const std::vector<BuildingRow> rows = parseBuildings(
		"id\tname\tpicture\theal\tdonate\nchurch\tC\tt\t40\t20\nhouse\tH\tt\t\t\n",
		errors
	);
	REQUIRE(errors.all().empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].heal == 40);
	CHECK(rows[0].donate == 20);
	CHECK(rows[1].heal == 0);
	CHECK(rows[1].donate == 0);
	(void)parseBuildings("id\tname\tpicture\theal\nchurch\tC\tt\t-1\n", errors);
	CHECK(errors.all().size() == 1);
}

TEST_CASE("church-temple: Kernavė's church and temple and the grove's temple heal, take donations and teach merchant") {
	for (const char* building : {"town_church", "town_temple", "grove_temple"}) {
		CAPTURE(building);
		const Talker who = keeper(building);
		const int price = who.building->heal;
		REQUIRE(price > 0);
		CHECK(who.building->donate >= 20); // the user's range
		CHECK(who.building->donate <= 100);
		CHECK(std::ranges::contains(who.talk->skills, Skill::Merchant, &SkillTeaching::skill));

		Party p = party(price + who.building->donate);
		std::vector<TalkOption> tiles = options(who, p);
		REQUIRE(tiles.size() > 2);
		CHECK(tiles[0].kind == Kind::Heal);
		CHECK_FALSE(tiles[0].enabled); // nobody hurt
		CHECK(tiles[0].title == "Nobody needs healing");
		CHECK(tiles[0].icon == TalkOption::Icon::None);
		CHECK(tiles[1].kind == Kind::Donate);
		CHECK(tiles[1].enabled);

		set(p.members[0], Condition::Poisoned);
		tiles = options(who, p);
		CHECK(tiles[0].enabled);
		CHECK_FALSE(take(tiles[0], who, p).message.empty());
		CHECK(p.members[0].conditions.none());
		CHECK_FALSE(take(options(who, p)[1], who, p).message.empty());
		CHECK(p.gold == 0);

		set(p.members[0], Condition::Poisoned); // the purse empty: greyed, the price red
		tiles = options(who, p);
		CHECK_FALSE(tiles[0].enabled);
		CHECK(tiles[0].title.substr(tiles[0].redFrom) == std::to_string(price));
		CHECK_FALSE(tiles[1].enabled);
		CHECK(take(tiles[0], who, p).message.empty());
	}
}

TEST_CASE("church-temple: healing needs no shared tongue, and no one is healed outside a church") {
	Talker who = keeper("town_temple");
	NpcRow stranger = *who.person;
	stranger.speaks = {"latin"};
	who.person = &stranger;
	Party p = party(100);
	p.members[0].health = 1;
	REQUIRE(talkAccess(who, p) == TalkAccess::Foreign);
	const std::vector<TalkOption> tiles = options(who, p);
	REQUIRE(tiles.size() == 3); // Heal, Donate, Leave
	CHECK(tiles[0].enabled);
	who.building = nullptr;
	CHECK(options(who, p).size() == 1);
}

TEST_CASE("proofs-giver: Girstautas sits in the temple beside Skirgaudas and neither heals nor takes donations") {
	const Tables& t = world().tables;
	const BuildingRow* temple = t.building("town_temple");
	const std::vector<const NpcRow*> inside = t.peopleIn("town_temple");
	REQUIRE(inside.size() == 2);
	CHECK(inside[0]->id == "skirgaudas"); // the screen opens on him
	REQUIRE(inside[1]->id == "girstautas");
	CHECK(servicesOf(t, temple, *inside[0]) == temple);
	CHECK(servicesOf(t, temple, *inside[1]) == nullptr);
	CHECK(servicesOf(t, nullptr, *inside[0]) == nullptr); // met in the street

	const Talker who{inside[1], &world().talk.at(inside[1]->talk), nullptr, servicesOf(t, temple, *inside[1])};
	Party p = defaultParty(world().partyTables);
	p.gold = 1000;
	p.members[0].health = 1;
	REQUIRE(talkAccess(who, p) == TalkAccess::Open);
	std::vector<std::string> ids;
	for (const TalkOption& o : options(who, p)) {
		CHECK((o.kind == Kind::Quest || o.kind == Kind::Topic || o.kind == Kind::Leave));
		ids.push_back(o.id);
	}
	// A hint for the proof the game has, none for the three to come.
	CHECK(ids == std::vector<std::string>{"four_proofs", "proofs", "proof_fire", ""});
}

TEST_CASE("church-temple: the temple stands by Kernavė's oak, its door and the church's open their screens") {
	std::vector<std::string> errors;
	const std::optional<Region> kernave = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "kernave"),
		world().tables,
		errors
	);
	REQUIRE(kernave.has_value());
	for (const char* screen : {"town_church", "town_temple"})
		CHECK(std::ranges::count(kernave->text.doors, screen, &RegionDoor::screen) == 1);
}

TEST_CASE("grove-temple: it stands north of the grove's oak, smoking without a light, its door on its screen") {
	const DecorRow* model = world().tables.decorRow("grove_temple");
	REQUIRE(model != nullptr);
	CHECK(model->fire == FlameKind::Smoke);
	std::vector<std::string> errors;
	const std::optional<Region> pagirys = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "pagirys"),
		world().tables,
		errors
	);
	REQUIRE(pagirys.has_value());
	CHECK(std::ranges::count(pagirys->text.decor, "grove_temple", &PlacedDecor::id) == 1);
	CHECK(std::ranges::count(pagirys->text.doors, "grove_temple", &RegionDoor::screen) == 1);
}

TEST_CASE("grove-temple: no membership, and cheaper than the town's temple") {
	const Talker village = keeper("grove_temple"), town = keeper("town_temple");
	CHECK(village.building->heal < town.building->heal);
	CHECK(village.building->donate < town.building->donate);
	Party p = party(village.building->heal);
	p.members[2].health = 1;
	const std::vector<TalkOption> tiles = options(village, p);
	CHECK(tiles[0].kind == Kind::Heal);
	CHECK(tiles[0].enabled); // nobody in this party belongs to any guild
	(void)take(tiles[0], village, p);
	CHECK(p.members[2].health == 20);
	CHECK(p.gold == 0);
}
