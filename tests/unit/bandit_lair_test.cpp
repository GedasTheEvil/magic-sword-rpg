// The bandit lair near Medvėgalis (plan bandit-lair) on the shipped tables and maps: its door and the region's lead to
// each other, who holds it, what it pays; Rimtautas' sealed chest and its two ends, paid or fought for, both the same
// for the party's name and experience, never both; the ransom in the captain's room once it is paid; Jogailė along and
// at home.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/builders.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr const char* LAIR = "bandit-lair";
constexpr const char* CHEST = "sealed_chest";
constexpr const char* DAUGHTER = "jogaile";
constexpr const char* FATHER = "rimtautas";
constexpr const char* BETWEEN = "kiaune";
constexpr int FEE = 2000, FATHERS = 4000, EXPERIENCE = 4000, NAME = 5;

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
	IndoorMap lair;
	Region land;
};

const Shipped& shipped() {
	static const Shipped SHIPPED = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		std::optional<IndoorMap> lair = loadIndoor(Paths::findDir(CONTENT_DIR "maps", LAIR), *tables, errors);
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", "medvegalis"), *tables, errors);
		CHECK(errors.empty());
		REQUIRE(lair);
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(talk), std::move(*lair), std::move(*land)};
	}();
	return SHIPPED;
}

const QuestRow& quest(const char* id) {
	const QuestRow* q = shipped().party.quest(id);
	REQUIRE(q != nullptr);
	return *q;
}

int count(std::string_view id) {
	int n = 0;
	for (const PlacedMonster& m : shipped().lair.monsters)
		n += m.id == id ? m.count : 0;
	return n;
}

int average(const Dice& d) { return d.count * (d.sides + 1) / 2 + d.bonus; }

QuestTalk talkTo(Party& p, const char* id) {
	return talkQuest(
		shipped().tables,
		shipped().party,
		p,
		0,
		quest(id),
		[](const ItemRow&) { return ItemCells{}; },
		"baltic"
	);
}

bool shows(const Party& p, const char* npc, const char* id) {
	return std::ranges::contains(questsOf(shipped().party, p, npc), &quest(id));
}

bool inLog(const Party& p, const char* id) {
	return std::ranges::contains(currentQuests(shipped().party, p), &quest(id));
}

// Rimtautas asked: his chest in the pack, `gold` in the purse.
Party sent(int gold) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	CHECK(shows(p, FATHER, "ransom"));
	CHECK_FALSE(shows(p, BETWEEN, "ransom_paid")); // nobody sent the party yet
	CHECK(talkTo(p, "ransom").said == quest("ransom").offer);
	CHECK(countInGrids(p, CHEST) == 1);
	return p;
}

// Her tile "Take her home"; none: not shown.
std::optional<TalkOption> herTile(const Party& p) {
	const Shipped& s = shipped();
	const Talker her{s.tables.npc(DAUGHTER), &s.talk.at(DAUGHTER), nullptr};
	const std::vector<TalkOption> options = talkOptions(her, p, s.tables, s.party);
	const auto it = std::ranges::find(options, std::string("follow"), &TalkOption::id);
	return it == options.end() ? std::nullopt : std::optional(*it);
}

bool livesIn(const Party& p, const char* building) {
	return std::ranges::contains(peopleAt(shipped().tables, p, building), shipped().tables.npc(DAUGHTER));
}

StageTime after(const Party& p) {
	return {1, [&p](const std::string& id) { return questDone(p, id); }};
}

const PlacedChest* chest(const IndoorMap& map, std::string_view id) {
	const auto it = std::ranges::find(map.chests, id, &PlacedChest::id);
	return it == map.chests.end() ? nullptr : &*it;
}

} // namespace

TEST_CASE("bandit-lair: the plank door in the knoll and the lair's way out lead to each other") {
	const Shipped& s = shipped();
	const auto door = std::ranges::find(s.land.text.doors, LAIR, &RegionDoor::map);
	REQUIRE(door != s.land.text.doors.end());
	CHECK(s.lair.entrance(door->entrance) != nullptr);
	const auto out = std::ranges::find(s.lair.doors, true, &IndoorDoor::exit);
	REQUIRE(out != s.lair.doors.end());
	CHECK(out->map == "medvegalis");
	CHECK(std::ranges::contains(s.lair.doors, "lair_cell", &IndoorDoor::screen));
}

TEST_CASE(
	"bandit-lair: some fourteen bandits, archers, one captain, two of the thieves; nobody hostile before the door"
) {
	CHECK(count("bandit") >= 14);
	CHECK(count("bandit") <= 16);
	CHECK(count("bandit_archer") >= 5);
	CHECK(count("bandit_captain") == 1);
	CHECK(count("thief_cutthroat") == 2);
	for (const PlacedMonster& m : shipped().land.text.monsters)
		CHECK_FALSE(shipped().tables.monster(m.id)->family == "bandit");
}

TEST_CASE("bandit-lair: 5000 to 7000 gold in coins, on the corpses and in the chests, the ransom not counted") {
	const Shipped& s = shipped();
	int gold = 0, chests = 0;
	for (const PlacedChest& c : s.lair.chests)
		if (c.from.empty()) {
			const std::optional<Dice> dice = parseDice(c.gold);
			REQUIRE(dice);
			gold += average(dice.value_or(Dice{}));
			chests++;
			CHECK(c.level >= 3);
			CHECK(c.level <= 4);
		}
	for (const PlacedMonster& m : s.lair.monsters)
		gold += m.count * average(s.tables.monster(m.id)->gold);
	CAPTURE(gold);
	CHECK(gold >= 5000);
	CHECK(gold <= 7000);
	CHECK(chests == 4);
}

TEST_CASE("bandit-lair: pay: the chest and 2000 gold for her, not with 1999; home, 4000 experience, +5") {
	Party p = sent(FEE - 1);
	const auto experience = p.members[0].experience;
	CHECK(talkTo(p, "ransom_paid").said == quest("ransom_paid").offer);
	CHECK(talkTo(p, "ransom_paid").said == quest("ransom_paid").waiting); // one short
	CHECK(p.gold == FEE - 1);
	CHECK(countInGrids(p, CHEST) == 1);
	CHECK_FALSE(follows(p, DAUGHTER));

	p.gold = FEE + 7;
	CHECK(talkTo(p, "ransom_paid").said == quest("ransom_paid").done);
	CHECK(p.gold == 7);
	CHECK(countInGrids(p, CHEST) == 0);
	CHECK(follows(p, DAUGHTER));
	CHECK(p.hirelings.empty()); // no slot, no share
	CHECK(p.members[0].experience == experience);
	CHECK(reputation(p, "baltic") == 0); // the bandits' thanks are worth nothing
	CHECK_FALSE(livesIn(p, "lair_cell"));

	CHECK(talkTo(p, "ransom").said == quest("ransom").done);
	CHECK_FALSE(follows(p, DAUGHTER));
	CHECK(livesIn(p, "trader_house"));
	CHECK_FALSE(livesIn(p, "lair_cell"));
	CHECK(p.gold == 7);
	CHECK(p.members[0].experience == experience + EXPERIENCE);
	CHECK(reputation(p, "baltic") == NAME);
}

TEST_CASE(
	"bandit-lair: fight: she follows from the cell, no ransom any more; his 4000 for the chest; the same thanks"
) {
	Party p = sent(100);
	const auto experience = p.members[0].experience;
	CHECK(livesIn(p, "lair_cell"));
	const Shipped& s = shipped();
	const std::optional<TalkOption> tile = herTile(p);
	REQUIRE(tile);
	act(tile.value_or(TalkOption{}),
		{s.tables.npc(DAUGHTER), &s.talk.at(DAUGHTER), nullptr},
		p,
		s.tables,
		s.party,
		0,
		nullptr);
	CHECK(follows(p, DAUGHTER));
	CHECK_FALSE(shows(p, BETWEEN, "ransom_paid"));

	talkTo(p, "ransom");
	CHECK(livesIn(p, "trader_house"));
	CHECK(p.members[0].experience == experience + EXPERIENCE);
	CHECK(reputation(p, "baltic") == NAME);
	CHECK_FALSE(shows(p, BETWEEN, "ransom_paid"));
	CHECK_FALSE(questDone(p, "ransom_paid"));

	CHECK(shows(p, FATHER, "ransom_chest"));
	talkTo(p, "ransom_chest");
	CHECK(talkTo(p, "ransom_chest").said == quest("ransom_chest").done);
	CHECK(p.gold == 100 + FATHERS);
	CHECK(countInGrids(p, CHEST) == 0);
	CHECK(p.members[0].experience == experience + EXPERIENCE); // paid once
	CHECK(reputation(p, "baltic") == NAME);
}

TEST_CASE("bandit-lair: the payment taken on and then fought for after all: it leaves the log with her") {
	Party p = sent(100);
	talkTo(p, "ransom_paid");
	CHECK(inLog(p, "ransom_paid"));
	follow(p, DAUGHTER);
	CHECK_FALSE(inLog(p, "ransom_paid"));
	CHECK(inLog(p, "ransom"));
	talkTo(p, "ransom");
	CHECK_FALSE(inLog(p, "ransom_paid"));
}

TEST_CASE("bandit-lair: she goes with nobody her father did not send, and once") {
	const Party stranger = defaultParty(shipped().party);
	CHECK_FALSE(herTile(stranger));
	CHECK_FALSE(mayJoin(shipped().party, stranger, DAUGHTER));
	Party p = sent(0);
	CHECK(herTile(p));
	follow(p, DAUGHTER);
	talkTo(p, "ransom");
	CHECK_FALSE(herTile(p));
	CHECK_FALSE(mayJoin(shipped().party, p, DAUGHTER));
}

TEST_CASE("bandit-lair: the ransom lies in the captain's room once it is paid: the chest and the party's 2000") {
	Party p = sent(FEE);
	IndoorMap before = shipped().lair;
	stageIndoor(before, after(p));
	CHECK(chest(before, "ransom") == nullptr);
	CHECK(before.chests.size() == 4);

	talkTo(p, "ransom_paid");
	talkTo(p, "ransom_paid");
	IndoorMap now = shipped().lair;
	stageIndoor(now, after(p));
	const PlacedChest* ransom = chest(now, "ransom");
	REQUIRE(ransom != nullptr);
	CHECK(ransom->gold == "2000");
	CHECK(ransom->holds == std::vector<std::string>{CHEST});
	CHECK(now.chests.size() == 5);
}

TEST_CASE("bandit-lair: no shop buys the sealed chest") {
	const Shipped& s = shipped();
	const ItemRow* row = s.tables.item(CHEST);
	REQUIRE(row != nullptr);
	CHECK(row->kind == ItemKind::Quest);
	CHECK(row->value == 0);
}

TEST_CASE("bandit-lair: the captain's note tells of two carts that were not his, and names nobody") {
	const Shipped& s = shipped();
	REQUIRE(chest(s.lair, "captain") != nullptr);
	CHECK(std::ranges::contains(chest(s.lair, "captain")->holds, "captain_note"));
	const std::string words = s.tables.texts.at(s.tables.item("captain_note")->text);
	CHECK(words.find("eastern road") != std::string::npos);
	for (const char* secret : {"devil", "Devil", "Saturn", "worship"})
		CHECK(words.find(secret) == std::string::npos);
}
