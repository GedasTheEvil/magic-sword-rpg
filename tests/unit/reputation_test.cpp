// The reputation with the factions (plan reputation, src/rules/reputation.h): bands, donations, prices, quests,
// attacks, the path choice, sacred forests, the maps' `faction` and `sacred` lines, the save. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/skill_teachers.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/game_time.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors), {}};
		out.talk = loadTalk(TALK_DIR, out.tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

Party party(int gold = 1000) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	return p;
}

ItemCells oneCell(const ItemRow&) { return {}; }

Region region(const char* name) {
	std::vector<std::string> errors;
	std::optional<Region> r = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), shipped().tables, errors);
	REQUIRE(errors.empty());
	REQUIRE(r.has_value());
	return *std::move(r);
}

// Žieda's quest done where `faction` rules: its last message.
std::string questDoneIn(Party& p, const QuestRow& quest, std::string_view faction) {
	talkQuest(shipped().tables, shipped().party, p, 0, quest, oneCell, faction);
	p.quests[quest.id].met = true;
	return talkQuest(shipped().tables, shipped().party, p, 0, quest, oneCell, faction).message;
}

} // namespace

TEST_CASE("reputation: the bands' ends") {
	const std::vector<std::pair<int, Band>> ends = {
		{-50, Band::Hated},
		{-25, Band::Hated},
		{-24, Band::Unfriendly},
		{-6, Band::Unfriendly},
		{-5, Band::Neutral},
		{0, Band::Neutral},
		{5, Band::Neutral},
		{6, Band::Friendly},
		{24, Band::Friendly},
		{25, Band::Liked}
	};
	for (const auto& [points, band] : ends) {
		CAPTURE(points);
		CHECK(bandOf(points) == band);
	}
}

TEST_CASE("reputation: one number a faction, 0 at the start, its change told; nobody's land has none") {
	Party p = party();
	CHECK(reputation(p, "baltic") == 0);
	CHECK(changeReputation(shipped().tables, p, "baltic", 7) == "Reputation with the Balts rises: Friendly");
	CHECK(changeReputation(shipped().tables, p, "baltic", -20) == "Reputation with the Balts falls: Unfriendly");
	CHECK(reputation(p, "baltic") == -13);
	CHECK(reputation(p, "duke") == 0);
	CHECK(reputationText(shipped().tables, p, "baltic") == "Unfriendly (the Balts)");
	CHECK(reputationText(shipped().tables, p, "") == "None here");
	CHECK(changeReputation(shipped().tables, p, "", -20).empty());
	CHECK(changeReputation(shipped().tables, p, "devils", -20).empty());
	CHECK(p.standing.size() == 1);
	changeReputation(shipped().tables, p, "duke", -500);
	CHECK(reputation(p, "duke") == -REPUTATION_MAX);
	CHECK(changeReputation(shipped().tables, p, "duke", -1).empty()); // at its limit: nothing to tell
}

TEST_CASE("reputation: donations double for each point, 10 at most in three months, then anew") {
	CHECK(donationPoints(1) == 0);
	CHECK(donationPoints(2) == 1);
	CHECK(donationPoints(5) == 1);
	CHECK(donationPoints(6) == 2);
	CHECK(donationPoints(14) == 3);
	CHECK(donationPoints(30) == 4);
	CHECK(donationPoints(2045) == 9);
	CHECK(donationPoints(2046) == 10);
	CHECK(donationPoints(1'000'000) == 10);

	Party p = party();
	const auto give = [&](double now, int times) {
		for (int i = 0; i < times; i++)
			donated(shipped().tables, p, "baltic", now);
	};
	const double window = static_cast<double>(DONATION_DAYS) * MINUTES_PER_DAY;
	give(100.0, 1);
	CHECK(reputation(p, "baltic") == 0);
	give(100.0 + window - 1.0, 5); // still the first one's window
	CHECK(reputation(p, "baltic") == 2);
	give(100.0 + window, 1); // a new one: counted from 1 again
	CHECK(reputation(p, "baltic") == 2);
	give(100.0 + window, 1);
	CHECK(reputation(p, "baltic") == 3);
	donated(shipped().tables, p, "duke", 100.0 + window); // each faction its own count
	CHECK(reputation(p, "duke") == 0);
}

TEST_CASE("reputation: a Hated party still heals and donates in the temple, and climbs back by it") {
	Party p = party(5000);
	p.standing["baltic"].points = -25;
	const BuildingRow* temple = shipped().tables.building("town_temple");
	const std::vector<const NpcRow*> inside = shipped().tables.peopleIn("town_temple");
	REQUIRE(temple != nullptr);
	REQUIRE_FALSE(inside.empty());
	const Talker who{inside[0], &shipped().talk.at(inside[0]->talk), nullptr, temple, "baltic", 0.0};
	p.members[0].health = 1;
	std::string last;
	for (int i = 0; i < 2; i++) {
		const std::vector<TalkOption> tiles = talkOptions(who, p, shipped().tables, shipped().party);
		REQUIRE(tiles.size() > 2);
		CHECK(tiles[0].kind == TalkOption::Kind::Heal);
		CHECK(tiles[0].enabled);
		REQUIRE(tiles[1].kind == TalkOption::Kind::Donate);
		CHECK(tiles[1].title == "Donate " + std::to_string(temple->donate)); // its fixed price
		last = act(tiles[1], who, p, shipped().tables, shipped().party, 0, oneCell).message;
	}
	CHECK(last == "Reputation with the Balts rises: Unfriendly");
	CHECK_FALSE(hated(p, "baltic"));
	CHECK(p.gold == 5000 - 2 * temple->donate);
}

TEST_CASE("reputation: the prices, 1 % a point up to 25, on top of the haggle and the tongue") {
	Party p = party();
	p.standing["baltic"].points = 40;
	CHECK(reputationPrice(p, "baltic") == 25);
	p.standing["baltic"].points = -40;
	CHECK(reputationPrice(p, "baltic") == -25);
	p.standing["baltic"].points = -3;
	CHECK(reputationPrice(p, "baltic") == -3); // from any negative value
	CHECK(reputationPrice(p, "") == 0);

	CHECK(askingPrice(1000, {0, Tongue::Shared, 10}) == 900);
	CHECK(askingPrice(1000, {0, Tongue::Shared, -10}) == 1100);
	CHECK(askingPrice(1000, {10, Tongue::Foreign, -10}) == 1287); // 1000 x 0.9 x 1.3 x 1.1
	CHECK(askingPrice(1, {30, Tongue::Shared, 25}) == 1);

	const auto smith = std::ranges::find_if(shipped().party.shops, [](const ShopRow& s) { return s.buys[0]; });
	REQUIRE(smith != shipped().party.shops.end());
	const auto item = std::ranges::find_if(shipped().tables.items, [&](const ItemRow& i) {
		return smith->buys[static_cast<size_t>(i.kind)] && i.value >= 50;
	});
	REQUIRE(item != shipped().tables.items.end());
	const Item sold = knownItem(*item);
	const auto sale = [&](const PriceTerms& t) { return *salePrice(shipped().tables, *smith, sold, t); };
	CHECK(sale({0, Tongue::Shared, 10}) == item->value * 30 / 100 * 110 / 100);
	CHECK(sale({0, Tongue::Shared, -10}) == item->value * 30 / 100 * 90 / 100);
	CHECK(sale({0, Tongue::Foreign, -10}) == item->value * 30 / 100 * 70 / 100 * 90 / 100);
	// No gold from buying a thing and selling it again, whatever the haggle and the name.
	for (const ItemRow& row : shipped().tables.items) {
		if (row.value < 1 || !smith->buys[static_cast<size_t>(row.kind)])
			continue;
		CAPTURE(row.id);
		for (int haggled = 0; haggled <= MAX_HAGGLE; haggled += 10)
			for (int name = -25; name <= 25; name += 5) {
				const PriceTerms t{haggled, Tongue::Shared, name};
				CHECK(*salePrice(shipped().tables, *smith, knownItem(row), t) <= buyPrice(*smith, row, t));
			}
	}
}

TEST_CASE("reputation: every lesson's price follows it (plan lesson-prices), a rank trainer's does not") {
	const PartyTables& t = shipped().party;
	Party p = party();
	// Every tile of every teacher, Neutral and Hated: the skills, the knowledge, the guilds dearer, all other prices
	// not.
	int ranks = 0, skills = 0, knowledge = 0;
	for (const auto& [id, talk] : shipped().talk) {
		const auto npc = std::ranges::find(shipped().tables.npcs, id, &NpcRow::talk);
		if (npc == shipped().tables.npcs.end())
			continue;
		CAPTURE(id);
		p = party();
		for (Character& m : p.members)
			for (const char* know : {"baltic", "slavic", "germanic"})
				m.awards.emplace_back(know);
		for (int member = 0; member < PARTY_SIZE; member++) {
			const Talker who{&*npc, &talk, nullptr, nullptr, "baltic"};
			for (const TalkMenu menu : {TalkMenu::Main, TalkMenu::Learn}) {
				p.standing.clear();
				const std::vector<TalkOption> neutral = talkOptions(who, p, shipped().tables, t, member, menu);
				p.standing["baltic"].points = -30;
				const std::vector<TalkOption> hatedBy = talkOptions(who, p, shipped().tables, t, member, menu);
				REQUIRE(neutral.size() == hatedBy.size());
				for (size_t i = 0; i < neutral.size(); i++)
					if ((neutral[i].kind == TalkOption::Kind::Skill || neutral[i].kind == TalkOption::Kind::Learn) &&
						(neutral[i].title.starts_with("Learn") || neutral[i].title.starts_with("Join"))) {
						CHECK(neutral[i].title != hatedBy[i].title);
						(neutral[i].kind == TalkOption::Kind::Skill ? skills : knowledge)++;
					} else {
						CHECK(neutral[i].title == hatedBy[i].title);
						ranks += neutral[i].kind == TalkOption::Kind::Rank ? 1 : 0;
					}
			}
		}
	}
	CHECK(skills > 0);
	CHECK(knowledge > 0);
	CHECK(ranks > 0);
}

TEST_CASE("reputation: a quest raises the faction of the land it was given in, or what its row says") {
	const QuestRow& rats = *shipped().party.quest("granary_rats");
	Party p = party();
	const std::string said = questDoneIn(p, rats, "baltic");
	CHECK(said.ends_with(". Reputation with the Balts rises: Neutral"));
	CHECK(reputation(p, "baltic") == REPUTATION_QUEST);

	Party carried = party(); // given in one land, rewarded in another: the giver's
	talkQuest(shipped().tables, shipped().party, carried, 0, rats, oneCell, "slavic");
	carried.quests[rats.id].met = true;
	talkQuest(shipped().tables, shipped().party, carried, 0, rats, oneCell, "duke");
	CHECK(reputation(carried, "slavic") == REPUTATION_QUEST);
	CHECK(reputation(carried, "duke") == 0);

	QuestRow sides = rats;
	sides.reputation = {{"germanic", 8}, {"baltic", -5}};
	Party q = party();
	questDoneIn(q, sides, "slavic");
	CHECK(reputation(q, "germanic") == 8);
	CHECK(reputation(q, "baltic") == -5);
	CHECK(reputation(q, "slavic") == 0);
}

TEST_CASE("reputation: the quests.tsv cell") {
	const std::string head = "id\ttitle\taward\tgoal\toffer\twaiting\tdone\tlog\treputation\n";
	const std::string row = "q\tT\ta\tbring x 1\to\tw\td\tl\t";
	MapErrors errors("q");
	const std::vector<QuestRow> rows = parseQuests(head + row + "baltic:+3,germanic:-5\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].reputation == std::vector<std::pair<std::string, int>>{{"baltic", 3}, {"germanic", -5}});
	for (const char* bad : {"baltic:3", "baltic", "baltic:+", "baltic:+x", "baltic:+-3"}) {
		CAPTURE(bad);
		MapErrors e("q");
		(void)parseQuests(head + row + bad + "\n", e);
		CHECK(e.all().size() == 1);
	}
	PartyTables tables = shipped().party;
	tables.quests[0].reputation = {{"devils", 1}};
	std::vector<std::string> found;
	checkQuests(tables, shipped().tables, "tables", CONTENT_DIR "maps", found);
	REQUIRE(found.size() == 1);
	CHECK(found[0].ends_with("reputation: no faction 'devils' in factions.tsv"));
}

TEST_CASE("reputation: the path choice lifts one side and drops the other") {
	Party p = party();
	CHECK(pathChosen(shipped().tables, p, Path::Light).size() == 2);
	CHECK(reputation(p, "germanic") == REPUTATION_PATH);
	CHECK(reputation(p, "baltic") == -REPUTATION_PATH);
	Party q = party();
	pathChosen(shipped().tables, q, Path::Dark);
	CHECK(reputation(q, "germanic") == -REPUTATION_PATH);
	CHECK(reputation(q, "baltic") == REPUTATION_PATH);
	CHECK(reputation(q, "slavic") == 0);
	CHECK(reputation(q, "duke") == 0);
	CHECK(pathChosen(shipped().tables, q, Path::None).empty());
}

TEST_CASE("reputation: the regions' factions; an unknown one is an error; a cave has its region's") {
	CHECK(region("pagirys").text.header.faction.value == "baltic");
	CHECK(region("medvegalis").text.header.faction.value == "baltic");
	CHECK(region("kernave").text.header.faction.value == "duke");
	CHECK(region("belozersk").text.header.faction.value == "slavic");
	MapErrors errors("m");
	const RegionText text = parseRegionText(
		"region r\nfaction devils\nheights h.png scale 1 base 0\nsurfaces s.png\n",
		errors
	);
	REQUIRE(errors.empty());
	checkRegionIds(text, shipped().tables, errors);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0] == "m:2: unknown faction 'devils' (not in factions.tsv)");
	std::vector<std::string> found;
	const std::optional<IndoorMap> cave = loadIndoor(
		Paths::findDir(CONTENT_DIR "maps", "bat-cave"),
		shipped().tables,
		found
	);
	REQUIRE(cave.has_value());
	CHECK(cave->header.faction.value == "baltic");
}

TEST_CASE("reputation: a sacred forest's line; a prey killed in it costs the Balts' good name, outside nothing") {
	const std::string head = "region r\nheights h.png scale 1 base 0\nsurfaces s.png\n";
	MapErrors errors("m");
	const RegionText text = parseRegionText(head + "sacred 60 40 5 The old grove\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(sacredForestAt(text, 63.f, 40.f) != nullptr);
	CHECK(sacredForestAt(text, 63.f, 40.f)->name == "The old grove");
	CHECK(sacredForestAt(text, 66.f, 40.f) == nullptr);
	for (const char* bad : {"sacred 60 40 5\n", "sacred 60 40 0 Grove\n", "sacred a 40 5 Grove\n"}) {
		CAPTURE(bad);
		MapErrors e("m");
		CHECK(parseRegionText(head + bad, e).sacred.empty());
		CHECK(e.all().size() == 1);
	}
	CHECK_FALSE(region("medvegalis").text.sacred.empty());
}

TEST_CASE("reputation: it saves and loads with its donations; an old save is Neutral with everyone") {
	GameState g;
	g.party = party();
	g.party.standing["baltic"] = {.points = -12, .donations = 5, .donatedFrom = 1234.5};
	g.party.quests["granary_rats"] = {true, false, false, "baltic"};
	SaveHead head;
	head.map = "pagirys";
	const SaveTables tables{shipped().tables, shipped().party, MEDIA_DIR};
	std::vector<std::string> warnings;
	std::string error;
	std::string text = writeSave(g, head);
	std::unique_ptr<GameState> back = readSave(text, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->party.standing.at("baltic").points == -12);
	CHECK(back->party.standing.at("baltic").donations == 5);
	CHECK(back->party.standing.at("baltic").donatedFrom == 1234.5);
	CHECK(back->party.quests.at("granary_rats").faction == "baltic");

	const std::string line = "reputation\tbaltic\t"; // a faction the tables no longer have: dropped
	text.replace(text.find(line), line.size(), "reputation\tgone\t");
	back = readSave(text, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.size() == 1);
	CHECK(back->party.standing.empty());

	warnings.clear();
	std::string old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	back = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->party.standing.empty());
	for (const auto& [id, q] : back->party.quests)
		CHECK(q.faction.empty());
}

TEST_CASE("guards-fight-alone: of all the people only the bandits' go-between fights alone when attacked") {
	const Tables& t = shipped().tables;
	for (const NpcRow& npc : t.npcs)
		CHECK_MESSAGE(isOutlaw(t, npc) == (npc.id == "kiaune"), npc.id);
	// The guards and the plain villager are hostile once they fight, as an outlaw is: the temper does not tell.
	for (const char* id : {"villager", "baltic_guard", "leitis_guard", "order_guard", "slav_guard"}) {
		const MonsterRow* row = t.monster(id);
		REQUIRE_MESSAGE(row != nullptr, id);
		CHECK_MESSAGE(row->temper == Temper::Hostile, id);
		CHECK_MESSAGE(!row->outlaw, id);
	}
	for (const MonsterRow& row : t.monsters)
		CHECK_MESSAGE(
			row.outlaw == (row.family == "bandit" || row.family == "bandit_leader" || row.family == "thief"),
			row.id
		);
}

TEST_CASE("guards-fight-alone: a villager attacked turns everybody and costs 20; an outlaw fights alone, at no cost") {
	const Tables& t = shipped().tables;
	Party p = defaultParty(shipped().party);
	const WalkerAttacked guard = walkerAttacked(t, p, "baltic", *t.npc("norbutas"));
	CHECK_FALSE(guard.alone);
	CHECK(guard.message.find("falls") != std::string::npos);
	CHECK(reputation(p, "baltic") == -20);
	p.standing.clear();
	const WalkerAttacked between = walkerAttacked(t, p, "baltic", *t.npc("kiaune"));
	CHECK(between.alone);
	CHECK(between.message.empty());
	CHECK(reputation(p, "baltic") == 0);
}
