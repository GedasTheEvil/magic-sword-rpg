// The month's bounties (plan monthly-bounties): what is drawn and for how much, how long it lasts, where it stands on
// every shipped region, the kill and the gold, what the map's reset and the quests make of it.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/bounties.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/body.h"
#include "../../src/world/bounty_place.h"
#include "../../src/world/calendar.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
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

constexpr const char* REGIONS[] = {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk"};

int dayOf(int day, int month, int year = 1250) { return gameDayOf({.day = day, .month = month, .year = year}); }

Party partyOf(int level) {
	Party party = defaultParty(shipped().party);
	for (Character& c : party.members)
		c.level = level;
	return party;
}

const Talk& vaidotas() { return shipped().talk.at("vaidotas"); }

FindBountyPlace at(float x, float z) {
	return [x, z](Rng&) { return std::optional(BountyPlace{x, z, "Pagirys", "in the woods"}); };
}

BountyTalk ask(Party& party, int today, const FindBountyPlace& find = at(64.f, 90.f)) {
	offerBounty(shipped().party, party, "pagirys", today);
	return talkBounty(shipped().tables, party, vaidotas(), today, find);
}

// A flat region "pagirys" of 512 m a side with one rat on a map line, the party at (64, 64) with its bounty taken 26 m
// to the south.
struct Land {
	GameState g;
	Region region;
	std::vector<Obstacle> decor;
	ModelInfo info;
	std::vector<std::string> errors;

	Land() {
		region.width = region.depth = 256;
		region.heights.assign(256 * 256, 0.f);
		region.surfaces.assign(256 * 256, SurfaceKind::Grass);
		region.text.monsters = {{.id = "rat", .x = 300.f, .z = 300.f, .key = "granary"}};
		g.party = partyOf(1);
		g.mapDir = CONTENT_DIR "maps/regions/pagirys/";
		g.cam.body.x = g.cam.body.z = 64.f;
		ask(g.party, g.time.day());
	}
	Bounty& bounty() { return g.party.bounties.regions.at("pagirys"); }
	FightState::ShapeOf shapes() {
		return [this](const MonsterRow&, std::vector<std::string>&) { return &info; };
	}
	void place() {
		if (const Bounty* b = bountyToPlace(g))
			g.fight.addBounty(shipped().tables, b->monster, bountyKey(*b), b->x, b->z, shapes());
	}
	void enter() {
		MapState& state = g.maps["pagirys"];
		clearOldBounties(g.party, "pagirys", state);
		g.fight.enter(MonsterGround(region), shipped().tables, decor, state, shapes(), errors);
		place();
	}
	void leave() { g.fight.store(g.maps["pagirys"]); }
	void kill() { // the living one nearest the party: the bounty
		const FightParty who{&shipped().tables, &shipped().party, &g.party, &g.cam.body, 0.f};
		g.fight.killNearest(who);
	}
};

} // namespace

TEST_CASE(
	"monthly-bounties: the shipped table: regions, hunters, two for beginners, a giver each; none of the desert"
) {
	const Shipped& s = shipped();
	std::vector<std::string> errors;
	checkBounties(s.party, s.tables, s.talk, TABLES_DIR, TALK_DIR, CONTENT_DIR "maps", errors);
	CAPTURE(errors.empty() ? "" : errors.front());
	CHECK(errors.empty());
	std::set<std::string> regions;
	for (const BountyRow& row : s.party.bounties) {
		regions.insert(row.region);
		const std::string& family = s.tables.monster(row.monster)->family;
		for (const char* desert : {"scorpion", "cobra", "sandworm", "camel_spider", "baboon", "withered"})
			CHECK(family.find(desert) == std::string::npos);
	}
	CHECK(regions.size() == std::size(REGIONS));
	for (const char* region : REGIONS)
		CHECK(regions.contains(region));
}

TEST_CASE("monthly-bounties: the table's faults are told") {
	const Shipped& s = shipped();
	MapErrors parse("t.tsv");
	const std::vector<BountyRow> rows = parseBounties(
		"region\tmonster\tlevel\npagirys\twolf\t1\npagirys\twolf\t2\npagirys\trat\t0\n",
		parse
	);
	CHECK(rows.size() == 1);
	CHECK(parse.all().size() == 2);

	PartyTables wrong = s.party;
	wrong.bounties = {{"nowhere", "wolf", 1, 2}, {"pagirys", "deer", 1, 3}, {"pagirys", "nobody", 1, 4}};
	std::vector<std::string> errors;
	checkBounties(wrong, s.tables, s.talk, TABLES_DIR, TALK_DIR, CONTENT_DIR "maps", errors);
	const auto told = [&](const char* part) {
		return std::ranges::any_of(errors, [&](const std::string& e) { return e.find(part) != std::string::npos; });
	};
	CHECK(told("no region 'nowhere'"));
	CHECK(told("'deer' does not go for anyone"));
	CHECK(told("no 'nobody'"));
	CHECK(told("nowhere has no giver"));
	CHECK(told("nowhere needs two monsters of level 1"));
	CHECK(told("no monsters for 'kernave'"));
}

TEST_CASE("monthly-bounties: twice the experience, to the nearest 50, 200 to 2000") {
	MonsterRow row;
	for (const auto& [xp, gold] :
		 {std::pair{0, 200}, {99, 200}, {112, 200}, {113, 250}, {200, 400}, {990, 2000}, {5000, 2000}}) {
		CAPTURE(xp);
		row.xp = xp;
		CHECK(bountyGold(row) == gold);
	}
	CHECK(bountyGold(*shipped().tables.monster("wolf_leader")) == 400);
	CHECK(bountyGold(*shipped().tables.monster("drowned_ghost")) == 650);
	CHECK(bountyGold(*shipped().tables.monster("bear_old")) == 2000);
}

TEST_CASE("monthly-bounties: drawn once a month by the lowest level, never the same twice running, repeatable") {
	for (const int level : {1, 4, 13}) {
		CAPTURE(level);
		Party party = partyOf(level + 3);
		party.members[2].level = level; // the lowest counts
		Party twin = party;
		std::string last;
		std::set<std::string> seen;
		for (int month = 0; month < 200; month++) {
			const int today = dayOf(3, month % 12 + 1, 1251 + month / 12);
			offerBounty(shipped().party, party, "pagirys", today);
			offerBounty(shipped().party, twin, "pagirys", today);
			const std::string monster = bountyOf(party, "pagirys")->monster;
			CHECK(monster != last);
			CHECK(monster == bountyOf(twin, "pagirys")->monster);
			const auto row = std::ranges::find_if(shipped().party.bounties, [&](const BountyRow& r) {
				return r.region == "pagirys" && r.monster == monster;
			});
			REQUIRE(row != shipped().party.bounties.end());
			CHECK(row->level <= level);
			offerBounty(shipped().party, party, "pagirys", today + 20); // the same month: the same one
			CHECK(bountyOf(party, "pagirys")->monster == monster);
			seen.insert(last = monster);
		}
		CHECK(
			seen.size() == static_cast<size_t>(std::ranges::count_if(shipped().party.bounties, [&](const BountyRow& r) {
				return r.region == "pagirys" && r.level <= level;
			}))
		);
	}
	Party party = partyOf(1);
	offerBounty(shipped().party, party, "vilkakalnis", 1); // nobody pays there
	CHECK(bountyOf(party, "vilkakalnis") == nullptr);
}

TEST_CASE("monthly-bounties: it lasts to the month's end, 14 days at the least") {
	CHECK(bountyLastDay(dayOf(1, 6)) == dayOf(30, 6));
	CHECK(bountyLastDay(dayOf(16, 6)) == dayOf(30, 6));
	CHECK(bountyLastDay(dayOf(17, 6)) == dayOf(1, 7));
	CHECK(bountyLastDay(dayOf(25, 5)) == dayOf(8, 6));
	CHECK(bountyLastDay(dayOf(25, 12)) == dayOf(8, 1, 1251));

	Party party = partyOf(1);
	const int taken = dayOf(25, 5);
	ask(party, taken);
	CHECK(bountyOf(party, "pagirys")->step == BountyStep::Taken);
	offerBounty(shipped().party, party, "pagirys", dayOf(5, 6)); // June, but May's still walks
	CHECK(bountyOf(party, "pagirys")->month == bountyMonth(taken));
	CHECK(lapseBounties(party, dayOf(8, 6)).empty());
	CHECK(lapseBounties(party, dayOf(9, 6), "pagirys").empty()); // the party has it in sight
	CHECK(lapseBounties(party, dayOf(9, 6)) == std::vector<std::string>{"pagirys"});
	CHECK(bountyOf(party, "pagirys")->step == BountyStep::Lapsed);
	CHECK(bountyLog(shipped().tables, party).empty());
	offerBounty(shipped().party, party, "pagirys", dayOf(9, 6)); // June's
	CHECK(bountyOf(party, "pagirys")->step == BountyStep::Offered);
	CHECK(party.bounties.collected == 0);
}

TEST_CASE("monthly-bounties: one that moved on within its own month: none till the next") {
	Party party = partyOf(1);
	ask(party, dayOf(1, 6));
	party.bounties.regions.at("pagirys").lastDay = dayOf(20, 6);
	lapseBounties(party, dayOf(21, 6));
	offerBounty(shipped().party, party, "pagirys", dayOf(21, 6));
	CHECK(bountyTitle(shipped().tables, *bountyOf(party, "pagirys")).empty());
}

TEST_CASE("monthly-bounties: taken, asked again, killed, paid once however late, next month another") {
	Party party = partyOf(1);
	party.gold = 10;
	const int today = dayOf(2, 6);
	CHECK(ask(party, today, {}).message.empty()); // no place found: still offered
	CHECK(bountyOf(party, "pagirys")->step == BountyStep::Offered);
	const MonsterRow& monster = *shipped().tables.monster(bountyOf(party, "pagirys")->monster);
	const int gold = bountyGold(monster);
	CHECK(
		bountyTitle(shipped().tables, *bountyOf(party, "pagirys")) ==
		"Bounty of " + std::to_string(gold) + " gold: " + monster.name
	);
	const BountyTalk taken = ask(party, today);
	CHECK(taken.message.starts_with("New bounty: "));
	CHECK(taken.said.find("in the woods") != std::string::npos);
	CHECK(taken.said.find(std::to_string(gold) + " gold") != std::string::npos);
	CHECK(taken.said.find("before the month is out") != std::string::npos);
	CHECK(bountyOf(party, "pagirys")->x == 64.f);
	CHECK(ask(party, today).message.empty());
	CHECK(bountyLog(shipped().tables, party).size() == 1);

	party.bounties.regions.at("pagirys").step = BountyStep::Killed;
	CHECK(lapseBounties(party, dayOf(1, 12)).empty()); // the gold waits
	const BountyTalk paid = ask(party, dayOf(1, 12));
	CHECK(paid.message == "Bounty: " + std::to_string(gold) + " gold");
	CHECK(party.gold == 10 + gold);
	CHECK(party.members[0].experience == 0);
	CHECK(bountiesCollected(party) == "Bounties collected: 1, " + std::to_string(gold) + " gold");
	// June's was paid in December: December's own is there at once, and that one only.
	ask(party, dayOf(1, 12));
	CHECK(bountyOf(party, "pagirys")->month == bountyMonth(dayOf(1, 12)));
	party.bounties.regions.at("pagirys").step = BountyStep::Paid;
	CHECK(ask(party, dayOf(30, 12)).said == BOUNTY_PAID);
	CHECK(party.gold == 10 + gold);
}

TEST_CASE("monthly-bounties: every giver's words are filled in, no mark left") {
	for (const auto& [id, talk] : shipped().talk) {
		if (talk.bounty.region.empty())
			continue;
		CAPTURE(id);
		Party party = partyOf(1);
		offerBounty(shipped().party, party, talk.bounty.region, 1);
		for (int step = 0; step < 3; step++) {
			if (step == 2)
				party.bounties.regions.at(talk.bounty.region).step = BountyStep::Killed;
			const std::string said = talkBounty(shipped().tables, party, talk, 1, at(1.f, 1.f)).said;
			CHECK_FALSE(said.empty());
			CHECK(said.find('{') == std::string::npos);
		}
	}
}

TEST_CASE("monthly-bounties: a place in every region, 1000 draws: far from people, doors, roads' ends and the party") {
	const Shipped& s = shipped();
	for (const char* name : REGIONS) {
		CAPTURE(name);
		std::vector<std::string> errors;
		const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), s.tables, errors);
		REQUIRE(region);
		std::vector<Obstacle> walls = plotBlocks(*region);
		for (const PlacedDecor& d : region->text.decor)
			if (const DecorRow* row = s.tables.decorRow(d.id); row->box.solid)
				for (const CollisionBox& b : row->box.boxes)
					walls.push_back({b, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
		const BountyGround ground(*region, walls);
		const WalkGrid grid(*region, walls);
		CHECK(ground.places().size() >= 100);
		const PlanPoint start{region->text.start->x, region->text.start->z};
		Rng rng(7), again(7);
		std::set<std::pair<float, float>> drawn;
		int bad = 0;
		for (int n = 0; n < 1000; n++) {
			const PlanPoint party{start.x + static_cast<float>(n % 40), start.z};
			const std::optional<PlanPoint> p = ground.draw(party, rng);
			REQUIRE(p);
			const std::optional<PlanPoint> twin = ground.draw(party, again);
			const auto near = [&](float x, float z, float metres) { return std::hypot(p->x - x, p->z - z) < metres; };
			bool wrong = twin->x != p->x || twin->z != p->z || near(party.x, party.z, 60.f) ||
						 !grid.connected(start, *p);
			for (const PlacedWalker& w : region->text.walkers)
				wrong |= near(w.x, w.z, 80.f);
			for (const RegionDoor& d : region->text.doors)
				wrong |= near(d.x, d.z, 80.f);
			for (const SacredForest& f : region->text.sacred)
				wrong |= near(f.x, f.z, f.radius);
			for (int i = 0; i < region->width; i++)
				for (const int j : {0, region->depth - 1})
					wrong |= region->surface(i, j) == SurfaceKind::Road &&
							 near(static_cast<float>(i) * CELL_METRES, static_cast<float>(j) * CELL_METRES, 80.f);
			for (int j = 0; j < region->depth; j++)
				for (const int i : {0, region->width - 1})
					wrong |= region->surface(i, j) == SurfaceKind::Road &&
							 near(static_cast<float>(i) * CELL_METRES, static_cast<float>(j) * CELL_METRES, 80.f);
			if (region->text.water)
				wrong |= region->heightAt(p->x, p->z) <= *region->text.water;
			bad += wrong ? 1 : 0;
			drawn.insert({p->x, p->z});
		}
		CHECK(bad == 0);
		CHECK(drawn.size() > 50);
	}
}

TEST_CASE("monthly-bounties: the way there in the giver's words") {
	Region region;
	region.width = region.depth = 256;
	region.heights.assign(256 * 256, 0.f);
	region.surfaces.assign(256 * 256, SurfaceKind::Forest);
	const PlanPoint from{250.f, 250.f};
	CHECK(bountyPlaceText(region, {430.f, 70.f}, from) == "in the woods, some 250 paces to the north-east");
	CHECK(bountyPlaceText(region, {250.f, 350.f}, from) == "in the woods, some 100 paces to the south");
	CHECK(bountyPlaceText(region, {150.f, 250.f}, from) == "in the woods, some 100 paces to the west");
	CHECK(bountyPlaceText(region, {249.f, 150.f}, from) == "in the woods, some 100 paces to the north");
}

TEST_CASE("monthly-bounties: it stands on the map from the taking, calm; the region's reset leaves it alone") {
	Land land;
	GameState& g = land.g;
	land.g.fight
		.enter(MonsterGround(land.region), shipped().tables, land.decor, g.maps["pagirys"], land.shapes(), land.errors);
	const std::string key = bountyKey(land.bounty());
	CHECK(g.fight.bounty(key) == nullptr);
	land.place(); // just taken
	REQUIRE(g.fight.bounty(key) != nullptr);
	CHECK(g.fight.bounty(key)->x == 64.f);
	CHECK(g.fight.bounty(key)->z == 90.f);
	CHECK(bountyToPlace(g) == nullptr); // once
	CHECK(followBounties(shipped().tables, g).empty());

	for (const int days : {1, 40}) { // away and back, past the reset of the map's own monsters too
		land.leave();
		CHECK_FALSE(g.maps["pagirys"].kills.contains(key));
		land.bounty().lastDay = g.time.day() + days + 1;
		g.time.passDays(days);
		arrive(g.maps["pagirys"], &land.region.text, g.time.day());
		land.enter();
		REQUIRE(g.fight.bounty(key) != nullptr);
		CHECK(g.fight.bounty(key)->alive());
		CHECK(std::ranges::count_if(g.fight.monsters(), &Monster::bounty) == 1);
	}
}

TEST_CASE("monthly-bounties: killed it is earned, the corpse stays, no quest counts it") {
	Land land;
	GameState& g = land.g;
	const std::string monster = land.bounty().monster;
	land.region.text.monsters[0].id = monster; // one of its own kind lives here too
	land.enter();
	const std::string key = bountyKey(land.bounty());
	land.kill();
	CHECK_FALSE(g.fight.bounty(key)->alive());
	CHECK_FALSE(g.fight.cleared({monster}, "")); // the map's own lives: its death stands for none of them
	const std::vector<std::string> said = followBounties(shipped().tables, g);
	REQUIRE(said.size() == 1);
	CHECK(
		said[0] ==
		"The bounty is earned: " + std::to_string(bountyGold(*shipped().tables.monster(monster))) + " gold to fetch"
	);
	CHECK(land.bounty().step == BountyStep::Killed);
	CHECK(followBounties(shipped().tables, g).empty());

	land.leave();
	CHECK(g.maps["pagirys"].kills.contains(key));
	g.time.passDays(60); // late: still to fetch, nothing alive again
	CHECK(lapseBounties(g.party, g.time.day()).empty());
	land.enter();
	REQUIRE(g.fight.bounty(key) != nullptr);
	CHECK_FALSE(g.fight.bounty(key)->alive());
	CHECK(followBounties(shipped().tables, g).empty());
	CHECK(land.bounty().step == BountyStep::Killed);

	// Paid, and the next month's taken: the old corpse is forgotten on the next visit.
	ask(g.party, g.time.day());
	CHECK(g.party.bounties.collected == 1);
	land.leave();
	ask(g.party, g.time.day());
	CHECK(land.bounty().step == BountyStep::Taken);
	CHECK(bountyKey(land.bounty()) != key);
	land.enter();
	CHECK(g.fight.bounty(key) == nullptr);
	CHECK_FALSE(g.maps["pagirys"].kills.contains(key));
	REQUIRE(g.fight.bounty(bountyKey(land.bounty())) != nullptr);
	CHECK(g.fight.bounty(bountyKey(land.bounty()))->alive());
}

TEST_CASE("monthly-bounties: alive it holds up no quest to kill every one of its kind") {
	Land land;
	const std::string monster = land.bounty().monster;
	land.region.text.monsters[0].id = monster;
	land.g.maps["pagirys"].kills[groupKey("granary", 0)] = {.x = 300.f, .z = 300.f};
	land.enter();
	CHECK(land.g.fight.bounty(bountyKey(land.bounty()))->alive());
	CHECK(land.g.fight.cleared({monster}, ""));
	CHECK(land.g.fight.cleared({}, ""));
}

TEST_CASE("monthly-bounties: its time up it moves on, but not before the party's eyes") {
	Land land;
	GameState& g = land.g;
	land.enter();
	const std::string key = bountyKey(land.bounty());
	g.time.passDays(land.bounty().lastDay - g.time.day() + 1);
	CHECK(followBounties(shipped().tables, g).empty()); // 26 m away
	CHECK(land.bounty().step == BountyStep::Taken);
	g.cam.body.x = 200.f;
	const std::vector<std::string> said = followBounties(shipped().tables, g);
	REQUIRE(said.size() == 1);
	CHECK(said[0].ends_with("the bounty has moved on"));
	CHECK(land.bounty().step == BountyStep::Lapsed);
	CHECK(followBounties(shipped().tables, g).empty()); // no kill of its going
	land.leave();
	CHECK_FALSE(g.maps["pagirys"].kills.contains(key));
	land.enter();
	CHECK(g.fight.bounty(key) == nullptr);
}

TEST_CASE("monthly-bounties: a chase lost, it goes back to its place, however far it came") {
	Region region;
	region.width = region.depth = 256;
	region.heights.assign(256 * 256, 0.f);
	region.surfaces.assign(256 * 256, SurfaceKind::Grass);
	const MonsterGround ground(region);
	for (const char* id : {"wolf", "drowned_walker"}) {
		CAPTURE(id);
		Monsters monsters(ground, shipped().tables, {}, 3);
		const int i = monsters.add(ground, *shipped().tables.monster(id), "bounty:1", 200.f, 200.f);
		Monster& m = monsters.all[static_cast<size_t>(i)];
		CHECK(m.state == MonsterState::Idle); // the drowned one stands
		m.x = 260.f; // the party lost it far from home
		m.state = MonsterState::Home;
		PartySpot away;
		away.x = away.z = 20.f;
		Rng rng(5);
		const OutdoorGround floor{region};
		for (int n = 0; n < 60 * 120; n++)
			monsters.update(ground, floor, away, 1.f / 60.f, rng);
		CHECK(std::hypot(m.x - 200.f, m.z - 200.f) <= m.wander + 2.f);
		CHECK(m.homeX == 200.f);
		CHECK(m.state != MonsterState::Lie);
	}
}

TEST_CASE("monthly-bounties: the Awards page: the taken one in the log, the sum last under Quests on every page") {
	Party party = partyOf(1);
	for (Character& c : party.members)
		c.awards.clear();
	const CharacterScreenLayout l = characterScreen(CharacterPage::Awards);
	const auto page = [&](int member) {
		return awardsPage(l, shipped().party, party, member, 0, {}, bountyLog(shipped().tables, party));
	};
	CHECK(page(0).lines.empty());
	ask(party, dayOf(2, 6));
	REQUIRE(page(0).lines.size() == 2);
	CHECK(page(0).lines[1].text.starts_with("Bounty in Pagirys: "));
	CHECK(page(0).lines[1].bounty);
	party.bounties.regions.clear();
	party.bounties.collected = 7;
	party.bounties.gold = 3450;
	for (int member = 0; member < 4; member++) {
		const AwardsPageLayout p = page(member);
		REQUIRE(p.lines.size() == 2);
		CHECK(p.lines[0].award == nullptr);
		CHECK(p.lines[0].kind == AwardKind::Quest);
		CHECK_FALSE(p.lines[0].current);
		CHECK_FALSE(p.lines[1].isRow());
		CHECK_FALSE(p.empty);
		CHECK(p.lines[1].text == "Bounties collected: 7, 3450 gold");
	}
}
