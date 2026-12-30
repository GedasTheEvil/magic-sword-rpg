// The party's fort (plan fort-buildings, docs/design/fort.md) on the shipped tables and maps: prices and days, the
// workshop's haste, nothing without the engineers, the magic shop after the path; prosperity and taxes, their cap,
// burnt and pulled down; the keepers won by gold or a gift, the steward's own way into the dwelling; his page; the tent
// aside; saved and loaded, and an old save without any of it.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/fort.h"
#include "../../src/rules/fort_page.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/people_row.h"
#include "../../src/world/plot_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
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
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", FORT_MAP), *tables, errors);
		checkFort(*party, *tables, talk, TABLES_DIR, TALK_DIR, errors);
		REQUIRE(errors.empty());
		REQUIRE(land);
		return Shipped{std::move(*tables), std::move(*party), std::move(talk), std::move(*land)};
	}();
	return s;
}

constexpr const char* STEWARD = "mantrimas";
constexpr const char* TAVERN = "fort_tavern";
constexpr const char* STORE = "fort_store";
constexpr const char* TRAINING = "fort_training";
constexpr const char* CHARMS = "fort_magic_shop";
constexpr const char* TOP = "dwelling"; // the plot on the hilltop
constexpr const char* WEST = "village_west";
constexpr const char* ROAD = "village_road";
constexpr int TODAY = 30;
constexpr int FIRST_DAY = 6; // the first First Day after the game's start

const RegionText& land() { return shipped().land.text; }

void done(Party& p, const std::string& id) { p.quests[id] = {.given = true, .met = false, .done = true}; }

// The village cleared, the tent up, gold; `engineers`: won.
Party settled(int gold, bool engineers = true) {
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		c.inventory = {};
	p.gold = gold;
	for (const char* id : {"answer_call", "dukes_errand", "steward_roof", "fort_way", "fort_tent", "fort_village"})
		done(p, id);
	if (engineers) {
		p.fort.keepers[FORT_WORKSHOP] = {"fort_engineer", "burkhard"};
		done(p, "fort_engineers");
	}
	return p;
}

PlotWork stood(const std::string& building, int since = 1, bool burnt = false) {
	return {.building = building, .craftsman = {}, .readyDay = since, .burnt = burnt};
}

FortOrder orders(Party& p, PlotWorks& works, const std::string& plot, const std::string& building, int day = TODAY) {
	return orderFort(shipped().party, shipped().tables, p, land(), works, plot, building, day);
}

std::vector<std::string> choices(const Party& p, const PlotWorks& works, const std::string& plot) {
	std::vector<std::string> out;
	for (const FortRow* row : buildable(shipped().party, shipped().tables, p, land(), works, plot, TODAY))
		out.push_back(row->building);
	return out;
}

const Topic& keepsTopic(const std::string& npc) {
	const std::vector<Topic>& topics = shipped().talk.at(shipped().tables.npc(npc)->talk).topics;
	const auto it = std::ranges::find_if(topics, [](const Topic& t) { return !t.keeps.empty(); });
	REQUIRE(it != topics.end());
	return *it;
}

Talker speaker(const std::string& npc) {
	const Shipped& s = shipped();
	return {s.tables.npc(npc), &s.talk.at(s.tables.npc(npc)->talk), nullptr};
}

std::optional<TalkOption>
tileOf(const Talker& who, const Party& p, const std::string& id, TalkMenu menu = TalkMenu::Main) {
	const std::vector<TalkOption> options = talkOptions(who, p, shipped().tables, shipped().party, 0, menu);
	const auto it = std::ranges::find(options, id, &TalkOption::id);
	return it == options.end() ? std::nullopt : std::optional(*it);
}

std::optional<TalkOption>
tileOf(const Talker& who, const Party& p, TalkOption::Kind kind, TalkMenu menu = TalkMenu::Main) {
	const std::vector<TalkOption> options = talkOptions(who, p, shipped().tables, shipped().party, 0, menu);
	const auto it = std::ranges::find(options, kind, &TalkOption::kind);
	return it == options.end() ? std::nullopt : std::optional(*it);
}

TalkAct take(const TalkOption& tile, const Talker& who, Party& p) {
	return act(tile, who, p, shipped().tables, shipped().party, 0, nullptr);
}

Talker steward(PlotWorks& works, const std::string& house, int day = TODAY, const std::string& plot = {}) {
	Talker t = speaker(STEWARD);
	t.house = house;
	t.map = FORT_MAP;
	t.fort = {&land(), &works, day, plot};
	return t;
}

bool inside(const Party& p, const std::string& house, const std::string& npc) {
	return std::ranges::contains(peopleAt(shipped().tables, p, house), npc, &NpcRow::id);
}

std::vector<std::string> settle(Party& p, const MapStates& maps, int day) {
	return settleFort(shipped().tables, shipped().party, p, maps, day);
}

} // namespace

TEST_CASE("fort-buildings: the plan's prices and days") {
	const std::map<std::string, std::pair<int, int>> plan{
		{FORT_DWELLING, {10000, 20}},
		{TAVERN, {6000, 15}},
		{"fort_guardhouse", {8000, 10}},
		{"fort_herbalist", {8000, 5}},
		{STORE, {10000, 10}},
		{"fort_stable", {10000, 10}},
		{FORT_WORKSHOP, {12000, 10}},
		{"fort_smithy", {15000, 15}},
		{TRAINING, {25000, 20}},
		{CHARMS, {40000, 20}}
	};
	CHECK(shipped().party.fort.size() == plan.size());
	for (const auto& [id, want] : plan) {
		CAPTURE(id);
		const FortRow* row = shipped().party.fortRow(id);
		REQUIRE(row != nullptr);
		CHECK(row->gold == want.first);
		CHECK(shipped().tables.plotBuilding(id)->days == want.second);
	}
	// Seven free plots for the nine that go anywhere.
	CHECK(std::ranges::count_if(land().plots, [](const PlacedPlot& p) { return p.fixed.empty(); }) == 7);
}

TEST_CASE("fort-buildings: fort.tsv's errors") {
	const auto errorsOf = [](const std::string& row) {
		MapErrors e("f");
		parseFort("building\tgold\ttax\tpath\tquest\tkeeper\tgives\twants\n" + row, e);
		return e.all().size();
	};
	CHECK(errorsOf("a\t10\t\t\t\t\tgood\n") == 0);
	CHECK(errorsOf("a\t10\t\tchosen\t\tb c\tgood\n") == 0);
	CHECK(errorsOf("a\t10\t\t\tq\t\tgood\ta cook\n") == 0);
	CHECK(errorsOf("a\t10\t\t\tq\t\tgood\n") == 1); // whom the quest looks for
	CHECK(errorsOf("a\t0\t\t\t\t\tgood\n") == 1);
	CHECK(errorsOf("a\t10\t\tmaybe\t\t\tgood\n") == 1);
	CHECK(errorsOf("a\t10\t\t\t\tb c\tgood\n") == 1); // two keepers, no path
	CHECK(errorsOf("a\t10\t\t\t\t\tgood\na\t10\t\t\t\t\tgood\n") == 1);
}

TEST_CASE("fort-buildings: nothing goes up without the engineers; the magic shop only after the path") {
	const PlotWorks none;
	CHECK(choices(settled(100000, false), none, WEST).empty());
	Party p = settled(100000);
	CHECK(choices(p, none, TOP) == std::vector<std::string>{FORT_DWELLING});
	const std::vector<std::string> free = choices(p, none, WEST);
	CHECK(free.size() == 8);
	CHECK_FALSE(std::ranges::contains(free, std::string(CHARMS)));
	CHECK_FALSE(std::ranges::contains(free, std::string(FORT_DWELLING)));
	p.path = Path::Light;
	CHECK(std::ranges::contains(choices(p, none, WEST), std::string(CHARMS)));
	CHECK(choices(p, none, "church").empty()); // the mason's, plan fort-church
}

TEST_CASE("fort-buildings: an order takes the gold once, opens the keeper's quest, and stands after its days") {
	Party p = settled(6500);
	PlotWorks works;
	const FortOrder order = orders(p, works, WEST, TAVERN);
	CHECK(order.done);
	CHECK(order.said == shipped().party.quest(TAVERN)->offer);
	CHECK(p.gold == 500);
	CHECK(p.quests.at(TAVERN).given);
	CHECK(plotState(works.at(WEST), TODAY + 14) == PlotState::Scaffold);
	CHECK(plotState(works.at(WEST), TODAY + 15) == PlotState::Built);
	CHECK_FALSE(standsOn(works, TAVERN, TODAY + 14));
	CHECK(standsOn(works, TAVERN, TODAY + 15));
	p.gold = 100000;
	CHECK_FALSE(orders(p, works, WEST, STORE).done); // taken
	CHECK_FALSE(orders(p, works, ROAD, TAVERN).done); // one is enough
	CHECK(p.gold == 100000);
	p.gold = 9999;
	const FortOrder poor = orders(p, works, ROAD, STORE);
	CHECK_FALSE(poor.done);
	CHECK(poor.message == "Not enough gold: the store costs 10000");
	CHECK(p.gold == 9999);
	CHECK(works.size() == 1);
}

TEST_CASE("fort-buildings: the workshop saves a fourth of the days, only while it stands") {
	const Shipped& s = shipped();
	const PlotWorks up{{ROAD, stood(FORT_WORKSHOP)}}, later{{ROAD, stood(FORT_WORKSHOP, TODAY + 1)}},
		burnt{{ROAD, stood(FORT_WORKSHOP, 1, true)}};
	CHECK(fortDays(s.tables, {}, FORT_DWELLING, TODAY) == 20);
	CHECK(fortDays(s.tables, up, FORT_DWELLING, TODAY) == 15);
	CHECK(fortDays(s.tables, up, "fort_herbalist", TODAY) == 4); // 3.75, up
	CHECK(fortDays(s.tables, later, FORT_DWELLING, TODAY) == 20);
	CHECK(fortDays(s.tables, burnt, FORT_DWELLING, TODAY) == 20);
	Party p = settled(20000);
	PlotWorks works = up;
	orders(p, works, TOP, FORT_DWELLING);
	CHECK(works.at(TOP).readyDay == TODAY + 15);
}

TEST_CASE("fort-buildings: prosperity and taxes count what stands, not a scaffold and not a burnt one") {
	const PartyTables& t = shipped().party;
	const PlotWorks works{
		{TOP, stood(FORT_DWELLING)},
		{WEST, stood(TAVERN)},
		{ROAD, stood(STORE)},
		{"village_north", stood("fort_smithy", TODAY + 3)},
		{"village_east", stood("fort_stable", 1, true)},
		{"church", stood("fort_church")}
	};
	CHECK(prosperity(works, TODAY) == 4);
	CHECK(weeklyTaxes(t, works, TODAY) == 100 + 60 + 200); // the store 2 %, the church none
	CHECK(prosperity(works, TODAY + 3) == 5);
	CHECK(weeklyTaxes(t, works, TODAY + 3) == 510);
	CHECK(prosperity({}, TODAY) == 0);
}

TEST_CASE("fort-buildings: the taxes come each First Day, four weeks' worth at most, and are taken in person") {
	const PartyTables& t = shipped().party;
	Party p = settled(0);
	const PlotWorks works{{TOP, stood(FORT_DWELLING)}, {WEST, stood(TAVERN)}};
	gatherTaxes(t, p, works, FIRST_DAY - 1);
	CHECK(p.fort.chest == 0);
	gatherTaxes(t, p, works, FIRST_DAY);
	CHECK(p.fort.chest == 160);
	gatherTaxes(t, p, works, FIRST_DAY); // the same day again
	gatherTaxes(t, p, works, FIRST_DAY + 6);
	CHECK(p.fort.chest == 160);
	gatherTaxes(t, p, works, FIRST_DAY + 7);
	CHECK(p.fort.chest == 320);
	CHECK(p.gold == 0);
	gatherTaxes(t, p, works, FIRST_DAY + 70);
	CHECK(p.fort.chest == 640);
	CHECK(takeTaxes(p) == 640);
	CHECK(p.gold == 640);
	CHECK(p.fort.chest == 0);
	gatherTaxes(t, p, works, FIRST_DAY + 77);
	CHECK(p.fort.chest == 160);
}

TEST_CASE("fort-buildings: a building pays from its first First Day standing; what is in the chest stays") {
	const PartyTables& t = shipped().party;
	Party p = settled(0);
	PlotWorks works{{WEST, stood(STORE, FIRST_DAY + 1)}};
	gatherTaxes(t, p, works, FIRST_DAY + 6);
	CHECK(p.fort.chest == 0);
	gatherTaxes(t, p, works, FIRST_DAY + 14); // two First Days at once
	CHECK(p.fort.chest == 400);
	REQUIRE(pullDown(land(), works, WEST, FIRST_DAY + 14));
	gatherTaxes(t, p, works, FIRST_DAY + 28);
	CHECK(p.fort.chest == 400);
}

TEST_CASE("fort-buildings: pulled down, a plot is free and no gold comes back; not a scaffold, not the dwelling") {
	Party p = settled(100000);
	PlotWorks works{
		{WEST, stood(TAVERN)},
		{ROAD, stood(STORE, 1, true)},
		{"village_north", stood("fort_smithy", TODAY + 1)},
		{TOP, stood(FORT_DWELLING)},
		{"church", stood("fort_church")}
	};
	CHECK(pullDown(land(), works, WEST, TODAY));
	CHECK(pullDown(land(), works, ROAD, TODAY)); // a burnt one too
	CHECK_FALSE(pullDown(land(), works, "village_north", TODAY));
	CHECK_FALSE(pullDown(land(), works, TOP, TODAY));
	CHECK_FALSE(pullDown(land(), works, "church", TODAY));
	CHECK_FALSE(pullDown(land(), works, WEST, TODAY)); // a ruin already
	CHECK(p.gold == 100000);
	CHECK(orders(p, works, WEST, TAVERN).done);
	CHECK(p.gold == 94000);
}

TEST_CASE("fort-buildings: every quest's keeper can be won by somebody, once, and is gone from their old place") {
	const Shipped& s = shipped();
	for (const auto& [npc, building] : std::map<std::string, std::string>{
			 {"burkhard", FORT_WORKSHOP},
			 {"mingaile", TAVERN},
			 {"skomantas", "fort_guardhouse"},
			 {"nomeda", "fort_herbalist"},
			 {"gleb", STORE},
			 {"frowin", "fort_stable"},
			 {"lutz", "fort_smithy"},
			 {"sirvydas", TRAINING}
		 }) {
		CAPTURE(npc);
		const Topic& topic = keepsTopic(npc);
		CHECK(topic.keeps == building);
		Party p = settled(5000, false);
		CHECK_FALSE(tileOf(speaker(npc), p, topic.id)); // nobody asked for them yet
		p.quests[building == FORT_WORKSHOP ? "fort_engineers" : building].given = true;
		if (!topic.takes.empty()) {
			const ItemRow* gift = s.tables.item(topic.takes);
			REQUIRE(putInGrids(s.tables, p, 0, *gift, {.w = 2, .h = 2}) >= 0);
		}
		const std::optional<TalkOption> tile = tileOf(speaker(npc), p, topic.id);
		REQUIRE(tile);
		CHECK(tile->enabled);
		take(*tile, speaker(npc), p);
		CHECK(p.gold == 5000 - topic.price);
		CHECK((topic.price > 0) != !topic.takes.empty()); // gold or a gift
		CHECK((topic.takes.empty() || countInGrids(p, topic.takes) == 0));
		CHECK(p.fort.keepers.at(building) == FortKeeper{topic.keeper, npc});
		CHECK(away(p, npc));
		CHECK_FALSE(tileOf(speaker(npc), p, topic.id)); // not twice
		CHECK_FALSE(tileOf(speaker(npc), p, TalkOption::Kind::Hire)); // the fort's now
		CHECK(inside(p, building, topic.keeper));
	}
}

TEST_CASE("fort-buildings: a gift must be in a pack, gold in the purse") {
	Party p = settled(100);
	p.quests[TRAINING].given = true;
	p.quests[TAVERN].given = true;
	const std::optional<TalkOption> gift = tileOf(speaker("sirvydas"), p, keepsTopic("sirvydas").id);
	CHECK((!gift || !gift->enabled));
	const std::optional<TalkOption> cook = tileOf(speaker("mingaile"), p, keepsTopic("mingaile").id);
	REQUIRE(cook);
	CHECK_FALSE(cook->enabled);
}

TEST_CASE("fort-buildings: a keeper's quest is met once the building stands and has them, in either order") {
	for (const bool keeperFirst : {true, false}) {
		CAPTURE(keeperFirst);
		Party p = settled(10000);
		MapStates maps;
		orders(p, maps[FORT_MAP].plots, WEST, TAVERN);
		if (keeperFirst)
			winKeeper(shipped().party, p, keepsTopic("mingaile"), "mingaile");
		CHECK(settle(p, maps, TODAY + 14).empty());
		CHECK_FALSE(p.quests.at(TAVERN).met);
		if (!keeperFirst) {
			CHECK(settle(p, maps, TODAY + 15).empty()); // it stands empty
			winKeeper(shipped().party, p, keepsTopic("mingaile"), "mingaile");
		}
		CHECK(
			settle(p, maps, TODAY + 15) ==
			std::vector<std::string>{"The tavern stands and has its keeper: back to Mantrimas"}
		);
		CHECK(p.quests.at(TAVERN).met);
		CHECK(settle(p, maps, TODAY + 16).empty()); // said once
	}
}

TEST_CASE(
	"fort-buildings: the engineers' quest needs no building; a new game's steward asks for them after the village"
) {
	Party p = settled(0, false);
	const auto asks = [](const Party& who) {
		return std::ranges::contains(
			questsOf(shipped().party, who, STEWARD),
			std::string("fort_engineers"),
			&QuestRow::id
		);
	};
	CHECK(asks(p));
	p.quests["fort_engineers"].given = true;
	winKeeper(shipped().party, p, keepsTopic("burkhard"), "burkhard");
	CHECK(p.quests.at("fort_engineers").met);
	p.quests.erase("fort_village");
	p.quests.erase("fort_engineers");
	CHECK_FALSE(asks(p));
}

TEST_CASE("fort-buildings: the steward moves into the dwelling by himself, and back to the tent if it burns") {
	Party p = settled(10000);
	MapStates maps;
	PlotWorks& works = maps[FORT_MAP].plots;
	CHECK(inside(p, "steward_tent", STEWARD));
	orders(p, works, TOP, FORT_DWELLING);
	settle(p, maps, TODAY + 19);
	CHECK(inside(p, "steward_tent", STEWARD));
	CHECK_FALSE(inside(p, FORT_DWELLING, STEWARD));
	settle(p, maps, TODAY + 20);
	CHECK(inside(p, FORT_DWELLING, STEWARD));
	CHECK_FALSE(inside(p, "steward_tent", STEWARD));
	works.at(TOP).burnt = true;
	settle(p, maps, TODAY + 21);
	CHECK(inside(p, "steward_tent", STEWARD));
	CHECK_FALSE(inside(p, FORT_DWELLING, STEWARD));
}

TEST_CASE("fort-buildings: the path's ally keeps the magic shop") {
	for (const auto& [path, keeper] :
		 std::map<Path, std::string>{{Path::Light, "fort_charms_order"}, {Path::Dark, "fort_charms_grove"}}) {
		CAPTURE(keeper);
		Party p = settled(0);
		p.path = path;
		MapStates maps;
		maps[FORT_MAP].plots[WEST] = stood(CHARMS);
		settle(p, maps, TODAY);
		REQUIRE(p.fort.keepers.contains(CHARMS));
		CHECK(p.fort.keepers.at(CHARMS).npc == keeper);
		CHECK(inside(p, CHARMS, keeper));
	}
}

TEST_CASE("fort-buildings: the tent stands beside its plot from the scaffold's first day until the dwelling stands") {
	const Shipped& s = shipped();
	const Party p = settled(0);
	const auto tentAt = [&](const PlotWorks& works) -> std::optional<std::pair<float, float>> {
		RegionText now = land();
		stageRegion(now, s.tables, works, {.day = TODAY, .done = [&](const std::string& q) {
											   return questDone(p, q);
										   }});
		CHECK(
			std::ranges::count(now.doors, "steward_tent", &RegionDoor::screen) ==
			std::ranges::count(now.decor, "steward_tent", &PlacedDecor::id)
		);
		const auto it = std::ranges::find(now.decor, "steward_tent", &PlacedDecor::id);
		return it == now.decor.end() ? std::nullopt : std::optional(std::pair{it->x, it->z});
	};
	const PlacedPlot& top = *std::ranges::find(land().plots, TOP, &PlacedPlot::id);
	REQUIRE(top.aside);
	CHECK(tentAt({}) == std::pair{top.x, top.z});
	CHECK(tentAt({{TOP, stood(FORT_DWELLING, TODAY + 20)}}) == *top.aside);
	CHECK(tentAt({{TOP, stood(FORT_DWELLING, 1, true)}}) == *top.aside);
	CHECK_FALSE(tentAt({{TOP, stood(FORT_DWELLING)}}));
	CHECK(plotAt(land(), top.aside->first, top.aside->second, 0.f) == nullptr); // off every plot
}

TEST_CASE("fort-buildings: the steward's page: the plots, an order, pulling down after a question, the taxes") {
	using Kind = TalkOption::Kind;
	Party p = settled(6000);
	PlotWorks works;
	CHECK_FALSE(tileOf(steward(works, "steward_tent"), settled(0, false), Kind::Fort)); // no engineers
	CHECK_FALSE(tileOf(speaker(STEWARD), p, Kind::Fort)); // not on the fort's land
	CHECK_FALSE(tileOf(steward(works, "steward_tent"), p, Kind::Storage)); // the dwelling's
	Talker who = steward(works, "steward_tent");
	const std::optional<TalkOption> page = tileOf(who, p, Kind::Fort);
	REQUIRE(page);
	CHECK(take(*page, who, p).menu == TalkMenu::Fort);
	const std::optional<TalkOption> plot = tileOf(who, p, WEST, TalkMenu::Fort);
	REQUIRE(plot);
	CHECK(plot->title == "Village west: a ruin");
	CHECK(take(*plot, who, p).plot == WEST);

	who = steward(works, "steward_tent", TODAY, WEST);
	CHECK_FALSE(tileOf(who, p, STORE, TalkMenu::Plot)->enabled); // too dear
	const std::optional<TalkOption> tavern = tileOf(who, p, TAVERN, TalkMenu::Plot);
	REQUIRE(tavern);
	CHECK(tavern->title == "The tavern for 6000");
	const TalkAct ordered = take(*tavern, who, p);
	CHECK(ordered.built == WEST);
	CHECK(ordered.menu == TalkMenu::Fort);
	CHECK(p.gold == 0);
	CHECK(tileOf(who, p, WEST, TalkMenu::Fort)->title == "Village west: The tavern, 15 days");
	CHECK_FALSE(tileOf(who, p, Kind::AskPullDown, TalkMenu::Plot)); // going up

	who = steward(works, FORT_DWELLING, TODAY + 15, WEST);
	CHECK(tileOf(who, p, Kind::Storage));
	CHECK(tileOf(who, p, Kind::Rest));
	CHECK_FALSE(tileOf(who, p, Kind::Taxes)->enabled); // none yet
	p.fort.chest = 120;
	take(*tileOf(who, p, Kind::Taxes), who, p);
	CHECK(p.gold == 120);
	const auto wantsCook = [&] {
		return fortText(who, p, shipped().tables, shipped().party, TalkMenu::Plot).find("It wants a cook.") !=
			   std::string::npos;
	};
	CHECK(wantsCook());
	p.fort.keepers[TAVERN] = {"fort_cook", "mingaile"};
	CHECK_FALSE(wantsCook());
	const std::optional<TalkOption> ask = tileOf(who, p, Kind::AskPullDown, TalkMenu::Plot);
	REQUIRE(ask);
	CHECK(take(*ask, who, p).menu == TalkMenu::PullDown);
	CHECK(works.contains(WEST));
	CHECK(take(*tileOf(who, p, Kind::PullDown, TalkMenu::PullDown), who, p).built == WEST);
	CHECK_FALSE(works.contains(WEST));
	CHECK(menuBefore(TalkMenu::PullDown) == TalkMenu::Plot);
	CHECK(menuBefore(TalkMenu::Plot) == TalkMenu::Fort);
	CHECK(menuBefore(TalkMenu::Fort) == TalkMenu::Main);
}

TEST_CASE("fort-buildings: the dwelling ordered in the tent ends the talk: its plot is taken") {
	Party p = settled(10000);
	PlotWorks works;
	const Talker who = steward(works, "steward_tent", TODAY, TOP);
	const std::optional<TalkOption> tile = tileOf(who, p, FORT_DWELLING, TalkMenu::Plot);
	REQUIRE(tile);
	const TalkAct act = take(*tile, who, p);
	CHECK(act.then == TalkAct::Then::Leave);
	CHECK(act.built == TOP);
}

TEST_CASE("fort-buildings: the chest, the keepers and the stored things are saved; an old save has none") {
	const Shipped& s = shipped();
	std::vector<std::string> warnings;
	std::string error, old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const SaveTables tables{s.tables, s.party, MEDIA_DIR};
	SaveHead head;
	const std::unique_ptr<GameState> game = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(game, error);
	CHECK(game->party.fort.keepers.empty());
	CHECK(game->party.fort.chest == 0);
	CHECK(game->party.fort.week == 0);
	CHECK(game->party.fort.storage.items().empty());

	warnings.clear();
	FortBook& fort = game->party.fort;
	fort.chest = 320;
	fort.week = 4;
	fort.keepers[TAVERN] = {"fort_cook", "mingaile"};
	const ItemRow* sword = s.tables.item("sword");
	REQUIRE(sword != nullptr);
	Item kept{.id = "sword"};
	kept.coat = {.type = DamageType::Fire, .damage = 3, .until = 900.0, .drain = 0};
	kept.hardened = true;
	REQUIRE(fort.storage.place(kept, 3, 2, itemCellsOf(*sword, MEDIA_DIR)));
	const std::unique_ptr<GameState> back = readSave(writeSave(*game, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->party.fort.chest == 320);
	CHECK(back->party.fort.week == 4);
	CHECK(back->party.fort.keepers == fort.keepers);
	REQUIRE(back->party.fort.storage.items().size() == 1);
	const PlacedItem& there = back->party.fort.storage.items().front();
	CHECK(there.x == 3);
	CHECK(there.y == 2);
	CHECK(there.item.hardened);
	CHECK(there.item.coat.damage == 3);
}

TEST_CASE("fort-buildings: a night under the own roof: everyone healed, the clock on to the morning, no gold") {
	Party p = settled(50);
	PlotWorks works;
	Talker who = steward(works, FORT_DWELLING);
	who.now = (TODAY * 24. + 20.) * 60.;
	for (Character& c : p.members)
		c.health = 1;
	const std::optional<TalkOption> bed = tileOf(who, p, TalkOption::Kind::Rest);
	REQUIRE(bed);
	const TalkAct slept = take(*bed, who, p);
	CHECK(slept.minutes == doctest::Approx(bedMinutes(who.now)));
	CHECK(slept.minutes > 0.);
	CHECK(p.gold == 50);
	for (const Character& c : p.members)
		CHECK(c.health == c.healthMax);
}
