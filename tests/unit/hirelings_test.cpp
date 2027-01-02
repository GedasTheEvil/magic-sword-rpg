// Hired help and quest followers (plan hirelings): the fee, the cut of a loot, the two slots, what a profession does
// and that it ends with the dismissal, the healer's spell once a day, who stands in the streets, a follower who stays
// where a topic leaves them, the talk lines and their checks, a save and an old save. On the shipped tables and talk
// files; the cut of a real corpse's gold: fight_state_test.cpp; the portraits' places: ui_layout_test.cpp.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/notes_screen.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/travel.h"
#include "../../src/world/region.h"
#include "../../src/world/walkers.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <array>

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
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{std::move(*tables), std::move(*party), std::move(talk)};
	}();
	return s;
}

const HirelingRow& profession(const char* id) {
	const HirelingRow* row = shipped().party.hireling(id);
	REQUIRE(row != nullptr);
	return *row;
}

Party partyWith(int gold) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	return p;
}

Talker talker(const char* id) {
	const NpcRow* row = shipped().tables.npc(id);
	REQUIRE(row != nullptr);
	Talker t{row, &shipped().talk.at(row->talk), nullptr};
	t.map = "pagirys";
	return t;
}

const TalkOption* hireTile(const std::vector<TalkOption>& options) {
	const auto it = std::ranges::find(options, TalkOption::Kind::Hire, &TalkOption::kind);
	return it != options.end() ? &*it : nullptr;
}

TalkAct take(const TalkOption& option, const Talker& who, Party& p) {
	return act(option, who, p, shipped().tables, shipped().party, 0, [](const ItemRow& /*item*/) {
		return ItemCells{};
	});
}

Talk parsed(const std::string& text, std::vector<std::string>& errors) {
	MapErrors e("t.txt");
	Talk t = parseTalk(text, e);
	errors = e.all();
	return t;
}

} // namespace

TEST_CASE("hirelings: the talk's tile hires for the fee; gold short and two hired are refused") {
	const Shipped& s = shipped();
	const Talker cook = talker("mingaile");
	Party p = partyWith(149);
	std::vector<TalkOption> options = talkOptions(cook, p, s.tables, s.party);
	REQUIRE(hireTile(options) != nullptr);
	CHECK(hireTile(options)->title == "Hire for 150");
	take(*hireTile(options), cook, p);
	CHECK(p.gold == 149);
	CHECK(p.hirelings.empty());

	p.gold = 1000;
	options = talkOptions(cook, p, s.tables, s.party);
	CHECK(take(*hireTile(options), cook, p).then == TalkAct::Then::Leave);
	CHECK(p.gold == 850);
	REQUIRE(p.hirelings.size() == 1);
	CHECK(p.hirelings[0].npc == "mingaile");
	CHECK(withParty(p, "mingaile"));

	CHECK(hire(s.party, p, "tauras", profession("guide")) == HireCheck::Ok);
	CHECK(hire(s.party, p, "daumantas", profession("healer")) == HireCheck::Slots);
	CHECK(p.gold == 600);
	CHECK(p.hirelings.size() == 2);
	CHECK(hireTile(talkOptions(talker("daumantas"), p, s.tables, s.party))->title == "Two are hired already");
}

TEST_CASE("hirelings: the cut of the gold found, shares added, rounded up, at most half") {
	const Shipped& s = shipped();
	Party p = partyWith(1000);
	CHECK(hirelingsCut(s.party, p, 100) == 0);
	hire(s.party, p, "mingaile", profession("cook"));
	CHECK(hirelingsCut(s.party, p, 100) == 2);
	CHECK(hirelingsCut(s.party, p, 7) == 1);
	CHECK(hirelingsCut(s.party, p, 1) == 0);
	CHECK(hirelingsCut(s.party, p, 0) == 0);
	hire(s.party, p, "tauras", profession("guide"));
	CHECK(hirelingsCut(s.party, p, 100) == 5);
	dismiss(s.party, p, 0);
	CHECK(hirelingsCut(s.party, p, 100) == 3);
}

TEST_CASE("hirelings: a skill's bonus is every member's while hired, gone on the dismissal") {
	const Shipped& s = shipped();
	Party p = partyWith(1000);
	std::vector<int> before;
	for (const Character& c : p.members)
		before.push_back(c.skill(Skill::Merchant).level);
	hire(s.party, p, "volkmar", profession("trader"));
	for (size_t i = 0; i < before.size(); i++)
		CHECK(p.members[i].skill(Skill::Merchant).level == before[i] + 5);
	CHECK(p.members[0].baseSkill(Skill::Merchant).level == before[0]); // no points to spend on it
	CHECK(dismiss(s.party, p, 0));
	for (size_t i = 0; i < before.size(); i++)
		CHECK(p.members[i].skill(Skill::Merchant).level == before[i]);
	CHECK_FALSE(withParty(p, "volkmar"));
	CHECK_FALSE(dismiss(s.party, p, 0));
}

TEST_CASE("hirelings: the cook saves food, the guide days, never below one") {
	const Shipped& s = shipped();
	Party p = partyWith(1000);
	hire(s.party, p, "mingaile", profession("cook"));
	CHECK(restFood(p, RestPlace::Indoor) == 2);
	CHECK(restFood(p, RestPlace::Hostile) == 1);
	CHECK(restFood(p, RestPlace::Normal) == 1); // never below 1
	CHECK(roadDays(p, 7) == 7);
	hire(s.party, p, "tauras", profession("guide"));
	CHECK(roadDays(p, 7) == 5);
	CHECK(roadDays(p, 2) == 1);
	CHECK(roadDays(p, 1) == 1);
}

TEST_CASE("hirelings: the healer heals the one worst hurt, once a day; a refusal costs no day") {
	const Shipped& s = shipped();
	Party p = partyWith(1000);
	Rng rng{5};
	hire(s.party, p, "daumantas", profession("healer"));
	for (Character& c : p.members)
		c.health = c.healthMax = 100;
	const auto ask = [&](int day) { return askHireling(s.tables, s.party, p, 0, day, 0.0, rng); };
	CHECK(ask(3) == "Nobody needs Daumantas's help");
	p.members[1].health = 60;
	p.members[2].health = 20;
	CHECK(ask(3).starts_with("Daumantas heals " + p.members[2].name + " for "));
	CHECK(p.members[2].health > 20);
	CHECK(p.members[1].health == 60);
	const int after = p.members[2].health;
	CHECK(ask(3) == "Daumantas has healed today and needs a night's rest");
	CHECK(p.members[2].health == after);
	ask(4);
	CHECK(p.members[2].health + p.members[1].health > after + 60);
	CHECK(askHireling(s.tables, s.party, p, 1, 4, 0.0, rng).empty()); // nobody there
}

TEST_CASE("hirelings: the hired leave the street, the dismissed are back, a follower stays where left") {
	Region region;
	region.width = region.depth = 64;
	region.heights.assign(64 * 64, 0.f);
	region.surfaces.assign(64 * 64, SurfaceKind::Grass);
	Tables tables;
	for (const char* id : {"cook", "monk"}) {
		NpcRow row;
		row.id = row.name = row.model = row.texture = id;
		tables.npcs.push_back(row);
	}
	region.text.walkers = {{.id = "cook", .x = 10.f, .z = 12.f}, {.id = "monk", .x = 20.f, .z = 20.f}};
	Walkers walkers(region, tables, {}, 3);
	REQUIRE(walkers.all.size() == 2);
	Party p;
	const auto arrange = [&](const char* map) {
		std::vector<Walkers::Settled> settled;
		for (const auto& [npc, at] : p.settled)
			if (at.map == map)
				settled.push_back({tables.npc(npc), at.x, at.z});
		return walkers.arrange(
			region,
			[&](const std::string& id) { return withParty(p, id) || p.settled.contains(id); },
			settled
		);
	};
	const auto standing = [&](const char* id) -> const Walker* {
		const auto it = std::ranges::find_if(walkers.all, [&](const Walker& w) { return w.row->id == id; });
		return it != walkers.all.end() ? &*it : nullptr;
	};
	CHECK_FALSE(arrange("here"));
	p.hirelings.push_back({"cook", "cook"});
	CHECK(arrange("here"));
	CHECK(standing("cook") == nullptr);
	CHECK_FALSE(arrange("here"));
	p.hirelings.clear();
	CHECK(arrange("here"));
	REQUIRE(standing("cook") != nullptr);
	CHECK(standing("cook")->x == doctest::Approx(10.f));
	CHECK(standing("cook")->z == doctest::Approx(12.f));

	follow(p, "monk");
	CHECK(arrange("here"));
	CHECK(standing("monk") == nullptr);
	stay(p, "monk", "here", 50.f, 60.f);
	CHECK(arrange("here"));
	REQUIRE(standing("monk") != nullptr);
	CHECK(standing("monk")->x == doctest::Approx(50.f));
	CHECK(walkers.all.size() == 2);
	CHECK(arrange("elsewhere")); // left on another map: not at home either
	CHECK(standing("monk") == nullptr);
	walkers.clear(); // a fight: nobody comes back
	p.settled.clear();
	CHECK_FALSE(arrange("here"));
	CHECK(walkers.all.empty());
}

TEST_CASE("hirelings: a topic makes a person follow, another leaves them; `follower:ID` gates it; no limit, no cut") {
	const Shipped& s = shipped();
	std::vector<std::string> errors;
	const Talk talk = parsed(
		"greeting\nHello.\n\ntopic come Come along\nfollow linas\nGladly.\n\ntopic here Stay here\nneeds "
		"follower:linas\nstays linas 12.5 40\nA good place.\n",
		errors
	);
	REQUIRE(errors.empty());
	const NpcRow* row = s.tables.npc("mingaile");
	Talker who{row, &talk, nullptr};
	who.map = "pagirys";
	Party p = partyWith(0);
	std::vector<TalkOption> options = talkOptions(who, p, s.tables, s.party);
	REQUIRE(options.size() == 2); // come, Leave
	take(options[0], who, p);
	CHECK(p.followers == std::vector<std::string>{"linas"});
	CHECK(hirelingsCut(s.party, p, 100) == 0);
	CHECK(followersText(s.tables, p) == "Following: " + s.tables.npc("linas")->name);
	const std::vector<NotesLine> notes = notesLines(s.tables, s.party, {}, p, NotesTab::Quests);
	CHECK(std::ranges::contains(notes, followersText(s.tables, p), &NotesLine::text));

	options = talkOptions(who, p, s.tables, s.party);
	const auto stays = std::ranges::find(options, "here", &TalkOption::id);
	REQUIRE(stays != options.end());
	take(*stays, who, p);
	CHECK(p.followers.empty());
	CHECK(followersText(s.tables, p).empty());
	REQUIRE(p.settled.contains("linas"));
	CHECK(p.settled.at("linas").map == "pagirys");
	CHECK(p.settled.at("linas").x == doctest::Approx(12.5f));
	CHECK(p.settled.at("linas").z == doctest::Approx(40.f));
}

TEST_CASE("hirelings: the talk lines' faults are said, the shipped files have none") {
	const Shipped& s = shipped();
	std::vector<std::string> errors;
	checkHires(s.party, s.tables, s.talk, TALK_DIR, errors);
	CHECK(errors.empty());
	const auto faulty = [&](const char* npc, const std::string& text) {
		std::vector<std::string> parse;
		std::map<std::string, Talk> talk{{s.tables.npc(npc)->talk, parsed(text, parse)}};
		REQUIRE(parse.empty());
		std::vector<std::string> out;
		checkHires(s.party, s.tables, talk, TALK_DIR, out);
		return out.size();
	};
	CHECK(faulty("mingaile", "greeting\nHello.\nhire cook\n") == 0);
	CHECK(faulty("mingaile", "greeting\nHello.\nhire juggler\n") == 1);
	CHECK(faulty("zieda", "greeting\nHello.\nhire cook\n") == 1); // a quest and a shop
	CHECK(faulty("mingaile", "greeting\nHello.\ntopic a A\nfollow nobody_here\nYes.\n") == 1);
	for (const char* bad :
		 {"greeting\nHello.\nhire\n",
		  "greeting\nHello.\nhire cook\nhire cook\n",
		  "greeting\nHello.\nfollow linas\n",
		  "greeting\nHello.\nprice 5\n",
		  "greeting\nHello.\ntopic a A\nprice 0\nYes.\n",
		  "greeting\nHello.\ntopic a A\nprice much\nYes.\n",
		  "greeting\nHello.\ntopic a A\nstays linas 3\nYes.\n"}) {
		CAPTURE(bad);
		parsed(bad, errors);
		CHECK_FALSE(errors.empty());
	}
}

TEST_CASE("hirelings: hired, following and settled people save and load; a save before them has none") {
	const Shipped& s = shipped();
	std::vector<std::string> warnings;
	std::string error, old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const SaveTables tables{s.tables, s.party};
	SaveHead head;
	const std::unique_ptr<GameState> v1 = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	CHECK(v1->party.hirelings.empty());
	CHECK(v1->party.followers.empty());
	CHECK(v1->party.settled.empty());

	v1->party.gold = 1000;
	hire(s.party, v1->party, "daumantas", profession("healer"));
	v1->party.hirelings[0].castDay = 7;
	follow(v1->party, "linas");
	stay(v1->party, "tauras", "pagirys", 12.5f, 40.f);
	const std::unique_ptr<GameState> back = readSave(writeSave(*v1, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	REQUIRE(back->party.hirelings.size() == 1);
	CHECK(back->party.hirelings[0].npc == "daumantas");
	CHECK(back->party.hirelings[0].profession == "healer");
	CHECK(back->party.hirelings[0].castDay == 7);
	CHECK(back->party.followers == std::vector<std::string>{"linas"});
	REQUIRE(back->party.settled.contains("tauras"));
	CHECK(back->party.settled.at("tauras").x == doctest::Approx(12.5f));
}
