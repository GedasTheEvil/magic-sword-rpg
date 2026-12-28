// The steward, the folded tent and the first camp (plan fort-steward) on the shipped tables and maps: the steward in
// the duke's hall wants a tent and keeps it in the party's packs, he follows; the road is passed with both, for good
// once the tent stands; no tent before the way up is clear, the village's quest after it; the keys count, not the
// kinds; what was cleared before is paid at once; an old save finds him in the hall.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/camp.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/shop_row.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/links.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/people_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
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
	Region pagirys, land;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		const auto map = [&](const char* name) {
			return loadRegion(Paths::findDir(CONTENT_DIR "maps", name), *tables, errors);
		};
		std::optional<Region> pagirys = map("pagirys"), land = map("vilkakalnis");
		REQUIRE(errors.empty());
		REQUIRE(pagirys);
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(talk), std::move(*pagirys), std::move(*land)};
	}();
	return s;
}

constexpr const char* STEWARD = "mantrimas";
constexpr const char* TENT = "folded_tent";
constexpr const char* LAND = "vilkakalnis";
constexpr float TOP_X = 356.f, TOP_Z = 163.f; // the plot `dwelling`
constexpr float FIRE_X = 352.8f, FIRE_Z = 170.8f; // the old fire pit before it

const QuestRow& quest(const std::string& id) {
	const QuestRow* q = shipped().party.quest(id);
	REQUIRE(q != nullptr);
	return *q;
}

ItemCells cells(const ItemRow& /*item*/) { return {.w = 6, .h = 3}; }

void done(Party& p, const std::string& id) { p.quests[id] = {.given = true, .met = false, .done = true}; }

// The errand done, the grids empty: the party before the steward.
Party landed() {
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		c.inventory = {};
	done(p, "answer_call");
	done(p, "dukes_errand");
	return p;
}

void giveTent(Party& p) {
	const ItemRow* tent = shipped().tables.item(TENT);
	REQUIRE(tent != nullptr);
	REQUIRE(putInGrids(shipped().tables, p, 0, *tent, cells(*tent)) >= 0);
}

QuestTalk talk(Party& p, const std::string& id) {
	return talkQuest(shipped().tables, shipped().party, p, 0, quest(id), cells);
}

// The steward along with his tent.
Party onTheWay() {
	Party p = landed();
	talk(p, "steward_roof");
	giveTent(p);
	talk(p, "steward_roof");
	return p;
}

std::vector<std::string> offered(const Party& p) {
	std::vector<std::string> out;
	for (const QuestRow* q : questsOf(shipped().party, p, STEWARD))
		if (!questDone(p, q->id))
			out.push_back(q->id);
	return out;
}

const RegionEdge& road() {
	const auto& edges = shipped().pagirys.text.edges;
	const auto it = std::ranges::find(edges, LAND, &RegionEdge::region);
	REQUIRE(it != edges.end());
	return *it;
}

QuestDone asks(const Party& p) {
	return [&p](const std::string& id) { return questDone(p, id); };
}

StageTime timeOf(const Party& p) { return {.day = 9, .done = asks(p)}; }

// The land's monsters, those whose key begins with one of `dead` killed.
Cleared landWith(const std::vector<std::string>& dead) {
	return [dead](const std::vector<std::string>& ids, const std::string& keys) {
		bool any = false;
		for (const PlacedMonster& m : shipped().land.text.monsters) {
			if (!m.key.starts_with(keys) || (!ids.empty() && !std::ranges::contains(ids, m.id)))
				continue;
			if (std::ranges::none_of(dead, [&](const std::string& d) { return m.key.starts_with(d); }))
				return false;
			any = true;
		}
		return any;
	};
}

std::vector<std::string> met(Party& p, const std::vector<std::string>& dead) {
	std::vector<std::string> out;
	for (const QuestRow* q : markKills(shipped().party, p, LAND, landWith(dead)))
		out.push_back(q->id);
	return out;
}

const QuestRow* raisable(const Party& p, float x, float z) {
	return campToRaise(shipped().party, p, shipped().land.text, {}, LAND, x, z);
}

} // namespace

TEST_CASE("fort-steward: he waits in the duke's hall, wants a tent, and comes along with it in the packs") {
	const Shipped& s = shipped();
	Party p = defaultParty(s.party);
	const Talk& words = s.talk.at(STEWARD);
	CHECK(s.tables.npc(STEWARD)->building == "duke_hall");
	CHECK_FALSE(admitted(&words, p));
	CHECK(offered(p).empty());

	p = landed();
	CHECK(admitted(&words, p));
	CHECK(offered(p) == std::vector<std::string>{"steward_roof"});
	const QuestTalk asked = talk(p, "steward_roof");
	CHECK(asked.said.find("I need one to sleep. I'm not a wildling.") != std::string::npos);
	CHECK(talk(p, "steward_roof").said == quest("steward_roof").waiting);
	CHECK_FALSE(follows(p, STEWARD));

	giveTent(p);
	const std::int64_t before = p.members[0].experience;
	const QuestTalk said = talk(p, "steward_roof");
	CHECK(said.said == quest("steward_roof").done);
	CHECK(said.message.ends_with("Mantrimas joins"));
	CHECK(p.members[0].experience == before + quest("steward_roof").experience);
	CHECK(countInGrids(p, TENT) == 1); // the party keeps it
	CHECK(follows(p, STEWARD));
	CHECK(p.hirelings.empty()); // no slot, no share
	CHECK(hirelingsCut(s.party, p, 100) == 0);

	// What he asks for on the land he asks there, not in the hall.
	Talker he{s.tables.npc(STEWARD), &words, nullptr};
	const auto asksWay = [&](const char* map) {
		he.map = map;
		return std::ranges::contains(talkOptions(he, p, s.tables, s.party), std::string("fort_way"), &TalkOption::id);
	};
	CHECK_FALSE(asksWay("kernave"));
	CHECK(asksWay(LAND));
}

TEST_CASE("fort-steward: Saulius sells the tent each week, one at a time, and nobody buys it back") {
	const Shipped& s = shipped();
	const ItemRow& tent = *s.tables.item(TENT);
	CHECK(tent.value == 200);
	const ShopRow* saulius = shopOf(s.party, "saulius");
	REQUIRE(saulius != nullptr);
	Party p = landed();
	CHECK(stockLeft(p, *saulius, TENT) > 0);
	CHECK_FALSE(questItemSpare(s.party, p, tent));
	giveTent(p);
	CHECK(questItemSpare(s.party, p, tent)); // off the shelf while one is in the packs
	for (const ShopRow& shop : s.party.shops)
		CHECK_FALSE(salePrice(s.tables, shop, knownItem(tent), {}).has_value());
	for (Character& c : p.members)
		c.inventory = {};
	done(p, "steward_roof");
	CHECK_FALSE(questItemSpare(s.party, p, tent)); // lost: another one can be had
	done(p, "fort_tent");
	CHECK(questItemSpare(s.party, p, tent));
	CHECK_FALSE(questItemSpare(s.party, p, *s.tables.item("wool_cloak")));
}

TEST_CASE("fort-steward: no road before his tent is bought, none without him or it, open once it stands") {
	const Shipped& s = shipped();
	Party p = landed();
	const RegionEdge& edge = road();
	const auto open = [&] { return wayOpen(edge.needs, asks(p)) && escortMissing(edge, s.tables, p).empty(); };
	CHECK_FALSE(wayOpen(edge.needs, asks(p))); // the errand alone: no prompt, no name on the map
	p = onTheWay();
	CHECK(open());

	Party alone = p;
	alone.followers.clear();
	CHECK(escortMissing(edge, s.tables, alone).starts_with("Mantrimas"));
	Party bare = p;
	for (Character& c : bare.members)
		c.inventory = {};
	CHECK(escortMissing(edge, s.tables, bare) == "Mantrimas: \"Not without the folded tent. I need one to sleep.\"");

	done(alone, "fort_tent");
	CHECK(escortMissing(edge, s.tables, alone).empty());
	CHECK(escortMissing(RegionEdge{}, s.tables, alone).empty()); // any other edge
}

TEST_CASE("fort-steward: on the land he speaks up: the way first, the tent once it is clear, then no more") {
	const Shipped& s = shipped();
	Party p = onTheWay();
	CHECK(followerQuest(s.party, p, "pagirys") == nullptr);
	const QuestRow* way = followerQuest(s.party, p, LAND);
	REQUIRE(way != nullptr);
	CHECK(way->id == "fort_way");
	talk(p, "fort_way");
	CHECK(followerQuest(s.party, p, LAND) == nullptr); // given, not done
	CHECK(raisable(p, FIRE_X, FIRE_Z) == nullptr); // no tent before the way is clear

	CHECK(met(p, {"village_rats", "mine_", "fort_gate", "fort_hall"}).empty()); // the headman lives
	CHECK(met(p, {"fort_"}) == std::vector<std::string>{"fort_way"}); // the same kinds alive in the village
	REQUIRE(followerQuest(s.party, p, LAND) == way);
	const int gold = p.gold;
	CHECK(talk(p, "fort_way").said == way->done);
	CHECK(p.gold == gold + way->gold);
	REQUIRE(followerQuest(s.party, p, LAND) != nullptr);
	CHECK(followerQuest(s.party, p, LAND)->id == "fort_tent");
	CHECK(raisable(p, FIRE_X, FIRE_Z) == nullptr);
	talk(p, "fort_tent");
	CHECK(followerQuest(s.party, p, LAND) == nullptr);
}

TEST_CASE("fort-steward: the way cleared before he asks is paid at once") {
	const Shipped& s = shipped();
	Party p = landed(); // an old save: the land was open to it
	CHECK(met(p, {"fort_", "village_"}).size() == 2);
	talk(p, "steward_roof");
	giveTent(p);
	talk(p, "steward_roof");
	REQUIRE(followerQuest(s.party, p, LAND) == &quest("fort_way"));
	talk(p, "fort_way");
	CHECK(followerQuest(s.party, p, LAND) == &quest("fort_way")); // again, to pay
	CHECK(talk(p, "fort_way").said == quest("fort_way").done);
	done(p, "fort_tent");
	talk(p, "fort_village");
	CHECK(talk(p, "fort_village").said == quest("fort_village").done);
}

TEST_CASE("fort-steward: the tent goes up on the hilltop alone, he stays by it, and the village comes next") {
	const Shipped& s = shipped();
	const RegionText& text = s.land.text;
	Party p = onTheWay();
	done(p, "fort_way");
	talk(p, "fort_tent");
	CHECK(offered(p) == std::vector<std::string>{"fort_tent"}); // the village not before the tent stands
	CHECK(raisable(p, 226.f, 308.f) == nullptr); // the village's green
	CHECK(raisable(p, 326.f, 186.f) == nullptr); // another plot of the fort
	const QuestRow* q = raisable(p, FIRE_X + 1.f, FIRE_Z + 1.f);
	REQUIRE(q != nullptr);
	CHECK(raisable(p, TOP_X, TOP_Z) == nullptr); // by the old fire pit, not on the ruin
	const PlotWorks built{{"dwelling", {.building = "tavern", .craftsman = {}, .readyDay = 1, .burnt = false}}};
	CHECK(campToRaise(s.party, p, text, built, LAND, FIRE_X, FIRE_Z) == nullptr);
	CHECK_FALSE(byCamp(text, {}, timeOf(p), TOP_X, TOP_Z));

	CHECK(raiseCamp(s.tables, s.party, p, 0, *q, cells).said == q->done);
	CHECK(countInGrids(p, TENT) == 0);
	CHECK_FALSE(follows(p, STEWARD));
	CHECK(p.settled.empty()); // no walker: he is inside, not to be met or killed outside
	const auto inside = [&](const Party& who, const char* building) {
		const std::vector<const NpcRow*> people = peopleAt(s.tables, who, building);
		return std::ranges::contains(people, std::string(STEWARD), &NpcRow::id);
	};
	CHECK(inside(p, "steward_tent"));
	CHECK_FALSE(inside(p, "duke_hall"));
	CHECK(company(p).empty());
	CHECK_FALSE(inside(onTheWay(), "steward_tent"));
	CHECK_FALSE(inside(onTheWay(), "duke_hall")); // with the party: in the bar
	CHECK(company(onTheWay()) == std::vector<std::string>{STEWARD});
	CHECK(raisable(p, FIRE_X, FIRE_Z) == nullptr);
	CHECK(offered(p) == std::vector<std::string>{"fort_village"});
	CHECK(escortMissing(road(), s.tables, p).empty());

	// It stands in the ruin's place, and the plot is free for the dwelling, which takes its place.
	const auto onTop = [&](const PlotWorks& works) {
		RegionText now = text;
		stageRegion(now, s.tables, works, timeOf(p));
		const auto it = std::ranges::find_if(now.decor, [](const PlacedDecor& d) {
			return d.x == TOP_X && d.z == TOP_Z;
		});
		REQUIRE(it != now.decor.end());
		return it->id;
	};
	CHECK(onTop({}) == "steward_tent");
	CHECK(onTop(built) != "steward_tent");
	// The way into it, before and after, and once something is built; the fire pit before it.
	const auto staged = [&](const Party& who, const PlotWorks& works) {
		RegionText now = text;
		stageRegion(now, s.tables, works, timeOf(who));
		return std::pair{
			std::ranges::count(now.doors, "steward_tent", &RegionDoor::screen),
			std::ranges::count(now.decor, CAMP_FIRE, &PlacedDecor::id)
		};
	};
	const auto fires = std::ranges::count(text.decor, CAMP_FIRE, &PlacedDecor::id);
	CHECK(staged(landed(), {}) == std::pair{0L, fires + 1});
	CHECK(staged(p, {}) == std::pair{1L, fires + 1});
	CHECK(staged(p, built) == std::pair{0L, fires});
	CHECK(stageMark(text, {}, timeOf(p)) != stageMark(text, {}, timeOf(landed())));
	CHECK(byCamp(text, {}, timeOf(p), TOP_X + 4.f, TOP_Z));
	CHECK_FALSE(byCamp(text, {}, timeOf(p), TOP_X + 20.f, TOP_Z));
	CHECK_FALSE(byCamp(text, built, timeOf(p), TOP_X, TOP_Z));
}

TEST_CASE("fort-steward: the village is clear of nykštukai with its rats and bats alive; a rest there eats 1 again") {
	const Shipped& s = shipped();
	Party p = onTheWay();
	done(p, "fort_way");
	done(p, "fort_tent");
	talk(p, "fort_village");
	CHECK(
		met(p, {"village_road", "village_ramp", "mine_"}).empty()
	); // the green, the lane, the church yet (plan village-horde)
	const auto place = [&] { return restPlace(s.land.text.header, false, asks(p)); };
	CHECK(place() == RestPlace::Hostile);
	const std::vector<std::string> all{
		"village_road",
		"village_ramp",
		"village_track",
		"village_west",
		"village_green",
		"village_lane",
		"village_east",
		"village_church"
	};
	CHECK(met(p, all) == std::vector<std::string>{"fort_village"});
	CHECK(talk(p, "fort_village").said == quest("fort_village").done);
	CHECK(place() == RestPlace::Normal);
}

TEST_CASE("fort-steward: an old save with the errand done finds him in the hall; his way with the party is saved") {
	const Shipped& s = shipped();
	std::vector<std::string> warnings;
	std::string error, old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const SaveTables tables{s.tables, s.party};
	SaveHead head;
	const std::unique_ptr<GameState> v1 = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	done(v1->party, "dukes_errand");
	CHECK(admitted(&s.talk.at(STEWARD), v1->party));
	CHECK_FALSE(withParty(v1->party, STEWARD));
	CHECK(offered(v1->party) == std::vector<std::string>{"steward_roof"});

	v1->party = onTheWay();
	warnings.clear();
	const std::unique_ptr<GameState> along = readSave(writeSave(*v1, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(along, error);
	CHECK(warnings.empty());
	CHECK(follows(along->party, STEWARD));
	CHECK(escortMissing(road(), s.tables, along->party).empty());
}

TEST_CASE("fort-steward: the quests' new goals and a road's and a plot's new words, right and wrong") {
	const auto faults = [](const std::string& goal) {
		MapErrors errors("q");
		const std::string header = "id\ttitle\taward\tgoal\toffer\twaiting\tdone\tlog\n";
		parseQuests(header + "a\tA\tquest_a\t" + goal + "\to\tw\td\tl\n", errors);
		return errors.all().size();
	};
	CHECK(faults("show folded_tent 1") == 0);
	CHECK(faults("clear vilkakalnis fort_*") == 0);
	CHECK(faults("clear vilkakalnis village_* nykstukas") == 0);
	CHECK(faults("raise folded_tent vilkakalnis dwelling") == 0);
	CHECK(faults("show folded_tent") == 1);
	CHECK(faults("clear vilkakalnis") == 1);
	CHECK(faults("clear vilkakalnis fort_gate") == 1);
	CHECK(faults("clear vilkakalnis *") == 1);
	CHECK(faults("raise folded_tent vilkakalnis") == 1);

	const auto mapFaults = [](const std::string& line) {
		MapErrors good("m"), bad("m");
		const std::string rest = "region a\nheights h.png scale 0.01 base 0\nsurfaces s.png\nsurface 0 grass\n";
		parseRegionText(rest, good);
		parseRegionText(rest + line + "\n", bad);
		return bad.all().size() - good.all().size();
	};
	CHECK(mapFaults("edge east b 5 needs q with n carrying i until r") == 0);
	CHECK(mapFaults("edge east b 5 with n") == 1);
	CHECK(mapFaults("edge east b 5 with n carrying i") == 1);
	CHECK(mapFaults("plot p 10 10 yaw 0 camp tent screen hut from q") == 0);
	CHECK(mapFaults("plot p 10 10 yaw 0 camp tent from q") == 1);
	CHECK(mapFaults("plot p 10 10 yaw 0 camp tent") == 1);
}
