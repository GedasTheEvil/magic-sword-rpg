// Talk tile icons (plan talk-tile-icons): the scroll on a quest's tile at every step, the coin on a tile that takes
// gold, and the paid tiles' price and state for the selected character: payable, short of gold (greyed, the price red),
// refused for another reason (greyed, no coin, the title says why). On the shipped tables and talk files.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

using Icon = TalkOption::Icon;
using Kind = TalkOption::Kind;

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

// Darius the Fighter, Rūta the Herbalist, Bruno the Missionary, Eglė the Sorcerer.
Party party(int gold) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	return p;
}

Talker talker(const char* id) {
	const NpcRow* row = shipped().tables.npc(id);
	REQUIRE(row != nullptr);
	return {row, &shipped().talk.at(row->talk), shopOf(shipped().party, id)};
}

// Both their menus' tiles.
std::vector<TalkOption> allTiles(const char* who, const Party& p, int selected) {
	std::vector<TalkOption> all = talkOptions(talker(who), p, shipped().tables, shipped().party, selected);
	std::ranges::copy(
		talkOptions(talker(who), p, shipped().tables, shipped().party, selected, TalkMenu::Learn),
		std::back_inserter(all)
	);
	return all;
}

// Whether they offer a lesson of `id` to member `selected` (plan building-screen: not one who has it).
bool offers(const char* who, const Party& p, int selected, const std::string& id) {
	return std::ranges::contains(allTiles(who, p, selected), id, &TalkOption::id);
}

// The one tile of `kind` (and `id`, if given) that member `selected` sees at `who`'s.
TalkOption tile(const char* who, const Party& p, int selected, Kind kind, const std::string& id = {}) {
	std::vector<TalkOption> all = allTiles(who, p, selected);
	const auto it = std::ranges::find_if(all, [&](const TalkOption& o) {
		return o.kind == kind && (id.empty() || o.id == id);
	});
	REQUIRE(it != all.end());
	return *it;
}

void knockOut(Character& c) { c.conditions.set(static_cast<size_t>(Condition::Unconscious)); }

void checkPayable(const TalkOption& o, const std::string& title) {
	CHECK(o.title == title);
	CHECK(o.icon == Icon::Coin);
	CHECK(o.enabled);
	CHECK(o.redFrom == std::string::npos);
}

void checkGoldShort(const TalkOption& o, const std::string& title, const std::string& price) {
	CHECK(o.title == title);
	CHECK(o.icon == Icon::Coin);
	CHECK_FALSE(o.enabled);
	REQUIRE(o.redFrom < o.title.size());
	CHECK(o.title.substr(o.redFrom) == price);
}

void checkRefused(const TalkOption& o, const std::string& title) {
	CHECK(o.title == title);
	CHECK(o.icon == Icon::None);
	CHECK_FALSE(o.enabled);
	CHECK(o.redFrom == std::string::npos);
}

} // namespace

TEST_CASE("talk-tile-icons: a quest's tile has the scroll at every step; topics, Trade and Leave no icon") {
	Party p = party(0);
	const auto check = [&] {
		for (const TalkOption& o : talkOptions(talker("zieda"), p, shipped().tables, shipped().party)) {
			CAPTURE(o.title);
			if (o.kind == Kind::Quest)
				CHECK(o.icon == Icon::Quest);
			if (o.kind == Kind::Topic || o.kind == Kind::Trade || o.kind == Kind::Leave)
				CHECK(o.icon == Icon::None);
			if (o.kind != Kind::Learn && o.kind != Kind::Skill)
				CHECK(o.enabled);
		}
		CHECK(tile("zieda", p, 0, Kind::Quest).id == "herb_woman");
	};
	check();
	p.quests["herb_woman"].given = true;
	check();
	p.quests["herb_woman"].done = true;
	check();
}

TEST_CASE("talk-tile-icons: Train says the next level's price, the experience missing, the cap, who cannot") {
	Party p = party(100);
	Character& c = p.members[0];
	c.experience = experienceFor(2);
	checkPayable(tile("gedgaudas", p, 0, Kind::Train), "Train to level 2 for 50");
	c.level = 2;
	c.experience = experienceFor(3);
	checkPayable(tile("gedgaudas", p, 0, Kind::Train), "Train to level 3 for 100");
	p.gold = 99;
	checkGoldShort(tile("gedgaudas", p, 0, Kind::Train), "Train to level 3 for 100", "100");
	c.level = 3;
	c.experience = experienceFor(4) - 1855; // short of both: the experience is said
	checkRefused(tile("gedgaudas", p, 0, Kind::Train), "1855 XP needed for level 4");
	c.level = 10;
	checkRefused(tile("gedgaudas", p, 0, Kind::Train), "Can't train above level 10");
	knockOut(c);
	checkRefused(tile("gedgaudas", p, 0, Kind::Train), c.name + " cannot train now");
}

TEST_CASE("travel-training-heal: Train party says the level and its price, red when the purse is short") {
	Party p = party(5000);
	for (Character& c : p.members)
		c.experience = experienceFor(3);
	checkPayable(tile("gedgaudas", p, 0, Kind::TrainParty), "Train party up to level 3 for 570");
	p.gold = 569;
	checkGoldShort(tile("gedgaudas", p, 0, Kind::TrainParty), "Train party up to level 3 for 570", "570");
}

TEST_CASE("talk-tile-icons: Learn a knowledge says its price, who cannot; not to who knows it") {
	Party p = party(300);
	const auto cartography = [&](int member) { return tile("eitvilas", p, member, Kind::Learn, "cartography"); };
	checkPayable(cartography(3), "Learn Cartography for 120");
	p.gold = 119;
	checkGoldShort(cartography(3), "Learn Cartography for 120", "120");
	p.members[3].awards.emplace_back("cartography");
	CHECK_FALSE(offers("eitvilas", p, 3, "cartography"));
	checkGoldShort(cartography(0), "Learn Cartography for 120", "120"); // each character's own
	knockOut(p.members[0]);
	checkRefused(cartography(0), p.members[0].name + " cannot learn now");
	p.gold = 300;
	checkPayable(tile("anselm", p, 1, Kind::Learn, "germanic"), "Learn Germanic for 300");
}

TEST_CASE("talk-tile-icons: Join a guild says its price, who is a member, who cannot") {
	Party p = party(60);
	const auto join = [&](int member) { return tile("vaidotas", p, member, Kind::Learn, "guild_fire"); };
	checkPayable(join(3), "Join the Guild of Fire for 60");
	p.gold = 59;
	checkGoldShort(join(3), "Join the Guild of Fire for 60", "60");
	p.members[3].awards.emplace_back("guild_fire");
	checkRefused(join(3), p.members[3].name + " is a member");
	knockOut(p.members[0]);
	checkRefused(join(0), p.members[0].name + " cannot join now");
}

TEST_CASE("talk-tile-icons: a skill teacher's tile (plan skill-teachers) as a knowledge's, a guild's to members only") {
	Party p = party(500);
	for (Character& c : p.members)
		c.skills[static_cast<size_t>(Skill::Mace)] = {};
	const auto mace = [&](int member) { return tile("tautvydas", p, member, Kind::Skill, "mace"); };
	checkPayable(mace(0), "Learn Mace for 500");
	p.gold = 450;
	checkGoldShort(mace(0), "Learn Mace for 500", "500");
	p.members[0].skills[static_cast<size_t>(Skill::Merchant)] = {6, Rank::Normal}; // haggles (plan lesson-prices)
	checkPayable(mace(0), "Learn Mace for 450");
	p.members[0].skills[static_cast<size_t>(Skill::Mace)] = {1, Rank::Normal};
	CHECK_FALSE(offers("tautvydas", p, 0, "mace"));
	p.members[0].skills[static_cast<size_t>(Skill::Mace)] = {};
	knockOut(p.members[0]);
	checkRefused(mace(0), p.members[0].name + " cannot learn now");

	p.members[3].awards.emplace_back("guild_fire"); // lets the party in
	p.members[2].skills[static_cast<size_t>(Skill::Meditation)] = {};
	checkRefused(tile("ugne", p, 2, Kind::Skill, "meditation"), p.members[2].name + " is not a member");
}

TEST_CASE("talk-tile-icons: Buy food says its price, in red when the purse is short; enough: greyed, no coin") {
	Party p = party(28);
	p.food = 0;
	p.gold = 5;
	checkPayable(tile("rimgaile", p, 0, Kind::Food), "Buy 7 days of food for 5 coins");
	p.gold = 4;
	checkGoldShort(tile("rimgaile", p, 0, Kind::Food), "Buy 7 days of food for 5 coins", "5 coins");
	p.food = 6; // plan food-as-days: one coin, singular
	p.gold = 0;
	checkGoldShort(tile("rimgaile", p, 0, Kind::Food), "Buy 1 day of food for 1 coin", "1 coin");
	p.food = 7; // plan tavern-food-days
	checkRefused(tile("rimgaile", p, 0, Kind::Food), "You have food enough");
	p.gold = 0; // the purse does not matter then
	checkRefused(tile("rimgaile", p, 0, Kind::Food), "You have food enough");
}

TEST_CASE("talk-tile-icons: a tile that cannot be taken now does nothing") {
	Party p = party(10);
	p.members[0].experience = experienceFor(2);
	const Talker who = talker("gedgaudas");
	const auto cells = [](const ItemRow&) { return ItemCells{}; };
	const TalkAct done = act(tile("gedgaudas", p, 0, Kind::Train), who, p, shipped().tables, shipped().party, 0, cells);
	CHECK(done.then == TalkAct::Then::Stay);
	CHECK(done.message.empty());
	CHECK(p.members[0].level == 1);
	CHECK(p.gold == 10);
}
