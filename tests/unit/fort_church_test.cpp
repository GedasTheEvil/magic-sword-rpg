// The church of Vilkakalnis (plan fort-church) on the shipped tables and maps: Father Dietmar asks once the bell is
// brought and the village cleared, his 1000 gold once; Eckart and one of two carpenters are hired for gold while the
// quest wants them; the work begins with both at the plot and not with one; 20 days, 10 with the master; they stay by
// it, then go home; the promotion only once it stands; stone never burns; saved, loaded, and old saves without it.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/award_row.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/builders.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/people_row.h"
#include "../../src/world/plot_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/walkers.h"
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
	Region land;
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
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", "vilkakalnis"), *tables, errors);
		REQUIRE(errors.empty());
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(talk), std::move(*land)};
	}();
	return s;
}

constexpr const char* CHURCH = "fort_church"; // the quest, the building
constexpr const char* LAND = "vilkakalnis";
constexpr const char* PLOT = "church";
constexpr const char* MASON = "eckart";
constexpr const char* PLAIN = "domazhir";
constexpr const char* MASTER = "dailius";
constexpr int TODAY = 30;

const QuestRow& church() {
	const QuestRow* q = shipped().party.quest(CHURCH);
	REQUIRE(q != nullptr);
	return *q;
}

const PlacedPlot& plot() {
	const auto it = std::ranges::find(shipped().land.text.plots, PLOT, &PlacedPlot::id);
	REQUIRE(it != shipped().land.text.plots.end());
	return *it;
}

void done(Party& p, const std::string& id) { p.quests[id] = {.given = true, .met = false, .done = true}; }

QuestTalk askDietmar(Party& p) {
	return talkQuest(shipped().tables, shipped().party, p, 0, church(), [](const ItemRow&) { return ItemCells{}; });
}

bool offered(const Party& p) {
	const std::vector<const QuestRow*> quests = questsOf(shipped().party, p, "dietmar");
	return std::ranges::contains(quests, &church());
}

// The bell brought, the village cleared, an empty purse.
Party ready() {
	Party p = defaultParty(shipped().party);
	p.gold = 0;
	done(p, "broken_bell");
	done(p, "fort_village");
	return p;
}

// The quest taken, those people following.
Party withCraftsmen(const std::vector<std::string>& who) {
	Party p = ready();
	askDietmar(p);
	for (const std::string& npc : who)
		follow(p, npc);
	return p;
}

// The tile that hires the person, in their own talk; none: not shown.
std::optional<TalkOption> hireTile(const Party& p, const std::string& npc) {
	const Shipped& s = shipped();
	const Talker who{s.tables.npc(npc), &s.talk.at(npc), nullptr};
	const std::vector<TalkOption> options = talkOptions(who, p, s.tables, s.party);
	const auto it = std::ranges::find(options, std::string("join"), &TalkOption::id);
	return it == options.end() ? std::nullopt : std::optional(*it);
}

TalkAct hireBy(Party& p, const std::string& npc) {
	const Shipped& s = shipped();
	const std::optional<TalkOption> tile = hireTile(p, npc);
	REQUIRE(tile);
	return act(*tile, {s.tables.npc(npc), &s.talk.at(npc), nullptr}, p, s.tables, s.party, 0, nullptr);
}

// A point on the way to the door, 9 m before the plot's middle.
PlanPoint before() { return plotFront(plot(), 9.f); }

const QuestRow* site(const Party& p, const PlotWorks& works, PlanPoint at) {
	return siteHere(shipped().tables, shipped().party, p, shipped().land.text, works, at.x, at.z, TODAY);
}

SiteWork begin(Party& p, PlotWorks& works, PlanPoint at) {
	return startBuilding(shipped().tables, p, shipped().land.text, works, church(), at.x, at.z, TODAY);
}

std::vector<std::string> dayComes(Party& p, const MapStates& maps, int day) {
	return buildingsDone(shipped().tables, shipped().party, p, maps, day);
}

bool allHave(const Party& p, const char* award) {
	for (int m = 0; m < PARTY_SIZE; m++)
		if (!has(shipped().party, p, m, award))
			return false;
	return true;
}

// The rows of a quests.tsv with that goal alone; how many errors in `errors`.
std::vector<QuestRow> goalOf(const std::string& goal, int& errors) {
	MapErrors e("q");
	std::vector<QuestRow> rows = parseQuests(
		"id\tgiver\ttitle\taward\tgoal\tgold\texperience\titem\toffer\twaiting\tdone\tlog\nq\tdietmar\tT\t"
		"quest_fort_church\t" +
			goal + "\t1\t1\t\to\tw\td\tl\n",
		e
	);
	errors = static_cast<int>(e.all().size());
	return rows;
}

} // namespace

TEST_CASE("fort-church: the goal `build`: a building, its plot, the trades and their choice; its errors") {
	int errors = 0;
	const std::vector<QuestRow> plain = goalOf("build smith vilkakalnis village_west", errors);
	CHECK(errors == 0);
	REQUIRE(plain.size() == 1);
	CHECK(plain[0].goal.kind == QuestGoal::Kind::Build);
	CHECK(plain[0].goal.by.empty()); // ordered elsewhere: plan fort-buildings
	const QuestGoal& goal = church().goal;
	CHECK(goal.building == CHURCH);
	CHECK(goal.map == LAND);
	CHECK(goal.plot == PLOT);
	REQUIRE(goal.by.size() == 2);
	CHECK(goal.by[0].front().npc == MASON);
	REQUIRE(goal.by[1].size() == 2);
	CHECK(goal.by[1][0].haste == 1);
	CHECK(goal.by[1][1].npc == MASTER);
	CHECK(goal.by[1][1].haste == 2);
	for (const char* bad :
		 {"build smith vilkakalnis",
		  "build smith vilkakalnis village_west by",
		  "build smith vilkakalnis village_west with eckart",
		  "build smith vilkakalnis village_west by eckart:0",
		  "build smith vilkakalnis village_west by eckart|"
		  "|dailius"}) {
		CAPTURE(bad);
		goalOf(bad, errors);
		CHECK(errors == 1);
	}
}

TEST_CASE("fort-church: Dietmar asks once the bell is brought and the village cleared, and pays 1000 gold once") {
	Party p = defaultParty(shipped().party);
	CHECK_FALSE(offered(p));
	done(p, "broken_bell");
	CHECK_FALSE(offered(p));
	Party other = defaultParty(shipped().party);
	done(other, "fort_village");
	CHECK_FALSE(offered(other));
	p = ready();
	CHECK(offered(p));
	CHECK(askDietmar(p).said == church().offer);
	CHECK(p.gold == 1000);
	CHECK(askDietmar(p).said == church().waiting);
	CHECK(p.gold == 1000);
}

TEST_CASE("fort-church: the mason and the plain carpenter cost the allowance, each hired while he is wanted") {
	Party p = ready();
	p.gold = 5000;
	for (const char* npc : {MASON, PLAIN, MASTER})
		CHECK_FALSE(hireTile(p, npc)); // no quest, no work
	p.gold = 0;
	askDietmar(p);
	const std::optional<TalkOption> mason = hireTile(p, MASON);
	REQUIRE(mason);
	CHECK(mason->title == "Hire Eckart for 800");
	CHECK(hireBy(p, MASON).message == "Eckart joins the party for 800 gold");
	CHECK(p.gold == 200);
	CHECK(follows(p, MASON));
	CHECK_FALSE(hireTile(p, MASON)); // not twice
	hireBy(p, PLAIN);
	CHECK(p.gold == 0);
	CHECK(follows(p, PLAIN));
	CHECK_FALSE(hireTile(p, MASTER)); // one carpenter is enough
	CHECK(p.hirelings.empty()); // no slot, no share of the loot
}

TEST_CASE("fort-church: a short purse hires nobody; the master costs the party's own gold") {
	Party p = withCraftsmen({MASON});
	p.gold = 999;
	const std::optional<TalkOption> tile = hireTile(p, MASTER);
	REQUIRE(tile);
	CHECK_FALSE(tile->enabled);
	p.gold = 1000;
	hireBy(p, MASTER);
	CHECK(p.gold == 0);
	CHECK(follows(p, MASTER));
	CHECK_FALSE(hireTile(p, PLAIN));
}

TEST_CASE("fort-church: the master and the mason live in houses, where nobody can kill them; the plain one walks") {
	const Shipped& s = shipped();
	CHECK(s.tables.npc(MASTER)->building == "carpenter_house");
	CHECK(s.tables.npc(MASON)->building == "mason_house");
	CHECK(s.tables.npc(PLAIN)->building.empty());
	CHECK(s.tables.npc(PLAIN)->role == "a carpenter");
	std::vector<std::string> errors;
	const auto walks = [&](const char* map, const char* npc) {
		const std::optional<Region> r = loadRegion(Paths::findDir(CONTENT_DIR "maps", map), s.tables, errors);
		REQUIRE(r);
		return std::ranges::contains(r->text.walkers, std::string(npc), &PlacedWalker::id);
	};
	CHECK(walks("kernave", PLAIN));
	CHECK_FALSE(walks("ritterburg", MASON));
	CHECK_FALSE(walks("medvegalis", MASTER));
	// The plain one dead in his street: the master is there all the same.
	Party p = withCraftsmen({MASON});
	p.gold = 1000;
	hireBy(p, MASTER);
	PlotWorks works;
	CHECK(begin(p, works, before()).begun);
}

TEST_CASE("fort-church: Veit says where his father is while he is away, and Eckart's cottage is empty") {
	const Shipped& s = shipped();
	const auto veitTells = [&](const Party& p) {
		const Talker veit{s.tables.npc("veit"), &s.talk.at("veit"), nullptr};
		return std::ranges::contains(talkOptions(veit, p, s.tables, s.party), std::string("gone"), &TalkOption::id);
	};
	CHECK_FALSE(veitTells(ready()));
	const Party p = withCraftsmen({MASON});
	CHECK(veitTells(p));
	CHECK(peopleAt(s.tables, p, "mason_house").empty());
	CHECK(peopleAt(s.tables, ready(), "mason_house").size() == 1);
}

TEST_CASE("fort-church: no work with a craftsman missing, off the knoll, or with the party where it goes") {
	const Shipped& s = shipped();
	PlotWorks works;
	Party p = ready();
	CHECK(site(p, works, before()) == nullptr); // not asked for
	for (const auto& [who, wanted] : std::map<std::string, std::string>{{PLAIN, "a mason"}, {MASON, "a carpenter"}}) {
		CAPTURE(who);
		p = withCraftsmen({who});
		REQUIRE(site(p, works, before()) == &church());
		CHECK(siteHint(s.tables, p, church()) == "The place for the church: bring " + wanted);
		CHECK_FALSE(begin(p, works, before()).begun);
		CHECK(works.empty());
		CHECK(follows(p, who));
	}
	p = withCraftsmen({MASON, PLAIN});
	CHECK(siteHint(s.tables, p, church()) == "The place for the church: Space to begin the work");
	CHECK(site(p, works, {226.f, 308.f}) == nullptr); // the village's green
	const SiteWork inside = begin(p, works, {plot().x, plot().z});
	CHECK_FALSE(inside.begun);
	CHECK(inside.message.find("step aside") != std::string::npos);
	CHECK(works.empty());
}

TEST_CASE("fort-church: 20 days with the plain carpenter, 10 with the master; they stay beside it, then go home") {
	const Shipped& s = shipped();
	for (const auto& [carpenter, days] : std::map<std::string, int>{{PLAIN, 20}, {MASTER, 10}}) {
		CAPTURE(carpenter);
		Party p = withCraftsmen({MASON, carpenter});
		MapStates maps;
		PlotWorks& works = maps[LAND].plots;
		const PlanPoint at = before();
		const SiteWork work = begin(p, works, at);
		CHECK(work.begun);
		CHECK(work.message.find("in " + std::to_string(days) + " days") != std::string::npos);
		CHECK(p.followers.empty());
		CHECK(site(p, works, at) == nullptr); // not ordered twice
		CHECK(questLogLine(p, church()).ends_with("(they are at work)"));
		for (const std::string& npc : {std::string(MASON), carpenter}) {
			REQUIRE(p.settled.contains(npc));
			const SettledAt& stand = p.settled.at(npc);
			CHECK(stand.map == LAND);
			CHECK(std::hypot(stand.x - at.x, stand.z - at.z) >= 2.f);
			CHECK(plotAt(s.land.text, stand.x, stand.z, 0.f) == nullptr); // not under the stones
			CHECK_FALSE(hireTile(p, npc));
		}
		CHECK(plotState(works.at(PLOT), TODAY + days - 1) == PlotState::Scaffold);
		CHECK(dayComes(p, maps, TODAY + days - 1).empty());
		CHECK(askDietmar(p).said == church().waiting); // no promotion yet
		CHECK(p.members[2].classId == "missionary");

		CHECK(dayComes(p, maps, TODAY + days) == std::vector<std::string>{"The church stands: back to Father Dietmar"});
		CHECK(plotState(works.at(PLOT), TODAY + days) == PlotState::Built);
		CHECK(p.settled.empty()); // at home
		CHECK(dayComes(p, maps, TODAY + days + 1).empty()); // said once
		CHECK(questLogLine(p, church()).ends_with("(it stands)"));
		CHECK_FALSE(hireTile(p, MASON)); // no more work
	}
}

TEST_CASE("fort-church: Dietmar makes the Missionaries Clerics; the master's name is in the award") {
	const Shipped& s = shipped();
	for (const char* carpenter : {PLAIN, MASTER}) {
		CAPTURE(carpenter);
		Party p = withCraftsmen({MASON, carpenter});
		MapStates maps;
		begin(p, maps[LAND].plots, before());
		dayComes(p, maps, TODAY + 20);
		const int gold = p.gold;
		const std::int64_t before = p.members[0].experience;
		CHECK(askDietmar(p).said == church().done);
		CHECK(p.gold == gold); // the allowance was the gold
		CHECK(p.members[0].experience == before + 6000);
		CHECK(p.members[2].classId == "missionary_cleric");
		CHECK(has(s.party, p, 2, "promotion_missionary_cleric"));
		CHECK_FALSE(has(s.party, p, 0, "promotion_missionary_cleric"));
		CHECK(allHave(p, "quest_fort_church") == (std::string(carpenter) == PLAIN));
		CHECK(allHave(p, "quest_fort_church_dailius") == (std::string(carpenter) == MASTER));
	}
	CHECK(s.party.award("quest_fort_church_dailius")->info.find("Dailius") != std::string::npos);
}

TEST_CASE("fort-church: a party without a Missionary gets Honorary Cleric") {
	Party p = withCraftsmen({});
	p.members[2].classId = "fighter";
	p.quests[CHURCH].met = true;
	askDietmar(p);
	CHECK(allHave(p, "honorary_missionary_cleric"));
	CHECK(p.members[2].classId == "fighter");
}

TEST_CASE("fort-church: the church is of stone and cannot burn; it stands bare, with its own scaffold") {
	const Shipped& s = shipped();
	const PlotBuildingRow* row = s.tables.plotBuilding(CHURCH);
	REQUIRE(row != nullptr);
	CHECK(row->days == 20);
	PlotWorks works{{PLOT, {.building = CHURCH, .craftsman = {}, .readyDay = TODAY, .burnt = false}}};
	CHECK_FALSE(burnPlot(s.tables, works, PLOT, TODAY));
	CHECK(plotState(works.at(PLOT), TODAY) == PlotState::Built);
	const auto stands = [&](int day) {
		RegionText now = s.land.text;
		stageRegion(now, s.tables, works, {.day = day, .done = {}});
		const auto it = std::ranges::find_if(now.decor, [](const PlacedDecor& d) {
			return d.x == plot().x && d.z == plot().z;
		});
		REQUIRE(it != now.decor.end());
		return it->id;
	};
	CHECK(stands(TODAY) == "fort_church");
	CHECK(stands(TODAY - 1) == "fort_church_scaffold");
	CHECK(plot().fixed == CHURCH); // nothing else goes there, and it goes nowhere else
	CHECK(canOrder(s.land.text, s.tables, {}, PLOT, "smith", TODAY) == PlotCheck::Fixed);
	CHECK(canOrder(s.land.text, s.tables, {}, "village_west", CHURCH, TODAY) != PlotCheck::Ok);
	CHECK(std::ranges::none_of(s.tables.npcs, [](const NpcRow& n) { return n.building == CHURCH; }));
	CHECK(s.tables.building(CHURCH)->heal == 0);
}

TEST_CASE("fort-church: a craftsman killed at the site stays there; the church stands all the same") {
	Party p = withCraftsmen({MASON, PLAIN});
	MapStates maps;
	begin(p, maps[LAND].plots, before());
	maps[LAND].kills[std::string(FightState::VILLAGER_KEY) + settledKey(PLAIN)] = {};
	CHECK(dayComes(p, maps, TODAY + 20).size() == 1);
	CHECK_FALSE(p.settled.contains(MASON));
	CHECK(p.settled.contains(PLAIN)); // not alive in his street again
	CHECK(askDietmar(p).said == church().done);
}

TEST_CASE("fort-church: the work and who does it are saved; a save before the church has none") {
	const Shipped& s = shipped();
	std::vector<std::string> warnings;
	std::string error, old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const SaveTables tables{s.tables, s.party};
	SaveHead head;
	const std::unique_ptr<GameState> v1 = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	CHECK_FALSE(v1->party.quests.contains(CHURCH));
	CHECK(dayComes(v1->party, v1->maps, TODAY).empty());

	v1->party = withCraftsmen({MASON, MASTER});
	begin(v1->party, v1->maps[LAND].plots, before());
	const std::unique_ptr<GameState> back = readSave(writeSave(*v1, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->party.quests.at(CHURCH).pieces == v1->party.quests.at(CHURCH).pieces);
	CHECK(back->party.settled.contains(MASTER));
	CHECK(dayComes(back->party, back->maps, TODAY + 9).empty());
	CHECK(dayComes(back->party, back->maps, TODAY + 10).size() == 1);
	askDietmar(back->party);
	CHECK(allHave(back->party, "quest_fort_church_dailius"));
}
