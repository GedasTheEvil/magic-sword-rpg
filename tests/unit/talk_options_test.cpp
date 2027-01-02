// Talk options (plan talk-options): a person's tiles as a rules model (topics, quests, Learn tiles, Trade, Buy food,
// Leave), what taking one does (act), the gates (the tongue, a guild's door, the talk files' `needs` lines: quest given
// or done, item carried) and their parse and checks. On the shipped tables and talk files.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/people_row.h"
#include "../../src/rules/award_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/rest.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

const PartyTables& partyTables() {
	static const PartyTables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> loaded = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

const std::map<std::string, Talk>& shippedTalk() {
	static const std::map<std::string, Talk> t = [] {
		std::vector<std::string> errors;
		std::map<std::string, Talk> loaded = loadTalk(TALK_DIR, tables(), TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return loaded;
	}();
	return t;
}

const NpcRow& npc(const char* id) {
	const NpcRow* row = tables().npc(id);
	REQUIRE(row != nullptr);
	return *row;
}

// The shipped person, their talk and their shop as on a building's screen (`atShop` false: met in the street).
Talker talker(const char* id, bool atShop = true) {
	const NpcRow& row = npc(id);
	return {&row, &shippedTalk().at(row.talk), atShop ? shopOf(partyTables(), id) : nullptr};
}

Party party(int gold) {
	Party p = defaultParty(partyTables());
	for (Character& c : p.members)
		c.inventory = {};
	p.gold = gold;
	return p;
}

std::vector<TalkOption::Kind> kinds(const std::vector<TalkOption>& options) {
	std::vector<TalkOption::Kind> out;
	for (const TalkOption& o : options)
		out.push_back(o.kind);
	return out;
}

std::vector<std::string> ids(const std::vector<TalkOption>& options) {
	std::vector<std::string> out;
	for (const TalkOption& o : options)
		out.push_back(o.id);
	return out;
}

ItemCells oneCell(const ItemRow& /*item*/) { return {}; }

TalkAct take(const TalkOption& option, const Talker& who, Party& p, int selected = 0) {
	return act(option, who, p, tables(), partyTables(), selected, oneCell);
}

Talk parsed(const std::string& text, std::vector<std::string>& errors) {
	MapErrors e("t.txt");
	Talk t = parseTalk(text, e);
	errors = e.all();
	return t;
}

using Kind = TalkOption::Kind;

std::vector<TalkOption> learnMenu(const Talker& who, const Party& p, int selected) {
	return talkOptions(who, p, tables(), partyTables(), selected, TalkMenu::Learn);
}

// Their first tile of the kind.
TalkOption tileOf(const Talker& who, const Party& p, Kind kind) {
	const std::vector<TalkOption> options = talkOptions(who, p, tables(), partyTables());
	const auto it = std::ranges::find(options, kind, &TalkOption::kind);
	REQUIRE(it != options.end());
	return *it;
}

} // namespace

TEST_CASE("building-screen: everyone's services, Learn skills, quests, the finished ones, topics, Leave last") {
	Party p = party(1000);
	for (size_t i = 0; i < partyTables().quests.size(); i += 2) // every other quest is finished
		p.quests[partyTables().quests[i].id] = {.given = true, .met = true, .done = true};
	const auto group = [&p](const TalkOption& o) {
		return o.kind == Kind::LearnMenu ? 1
			   : o.kind == Kind::Quest	 ? (questDone(p, o.id) ? 3 : 2)
			   : o.kind == Kind::Topic	 ? 4
			   : o.kind == Kind::Leave	 ? 5
										 : 0;
	};
	for (Character& c : p.members) // a member of every guild, who speaks every tongue
		for (const AwardRow& a : partyTables().awards)
			if (a.kind == AwardKind::Guild || a.kind == AwardKind::Knowledge)
				c.awards.push_back(a.id);
	int mixed = 0, finished = 0; // people with a service, a lesson and a quest; with topics and a finished quest
	for (const NpcRow& row : tables().npcs) {
		CAPTURE(row.id);
		if (!shippedTalk().contains(row.talk))
			continue;
		Talker who = talker(row.id.c_str());
		who.building = tables().building(row.building);
		std::vector<TalkOption> options = talkOptions(who, p, tables(), partyTables());
		CHECK(std::ranges::is_sorted(options, {}, group));
		CHECK(options.back().kind == Kind::Leave);
		mixed += std::ranges::contains(options, 0, group) && std::ranges::contains(options, 1, group) &&
						 (std::ranges::contains(options, 2, group) || std::ranges::contains(options, 3, group))
					 ? 1
					 : 0;
		finished += std::ranges::contains(options, 4, group) && std::ranges::contains(options, 3, group) ? 1 : 0;
		addCoach(options, {Kind::Coach, "stable", "A coach"});
		CHECK(std::ranges::is_sorted(options, {}, group));
	}
	CHECK(mixed > 0);
	CHECK(finished > 0);
}

TEST_CASE("talk-tiles-order: the duke's errand comes before his answered call") {
	Party p = party(200);
	p.quests["answer_call"] = {.given = true, .met = true, .done = true};
	const std::vector<TalkOption> options = talkOptions(talker("vytenis"), p, tables(), partyTables());
	REQUIRE(options.size() >= 3);
	const std::vector<std::string> all = ids(options);
	const auto errand = std::ranges::find(all, "dukes_errand"), call = std::ranges::find(all, "answer_call");
	REQUIRE(errand != all.end());
	REQUIRE(call != all.end());
	CHECK(errand < call);
	CHECK(options.back().kind == Kind::Leave);
}

TEST_CASE("monthly-bounties: the giver's tile among the quests, paid behind the finished ones; its steps") {
	Party p = party(100);
	Talker who = talker("vaidotas");
	CHECK_FALSE(std::ranges::contains(kinds(talkOptions(who, p, tables(), partyTables())), Kind::Bounty)); // none drawn
	offerBounty(partyTables(), p, "pagirys", 1);
	who.bountyPlace = [](Rng&) { return std::optional(BountyPlace{1.f, 2.f, "Pagirys", "in the woods"}); };
	const TalkOption offer = tileOf(who, p, Kind::Bounty);
	CHECK(offer.id == "pagirys");
	CHECK(offer.icon == TalkOption::Icon::Quest);
	CHECK(offer.title.starts_with("Bounty of "));
	CHECK(take(offer, who, p).message.starts_with("New bounty: "));
	p.bounties.regions.at("pagirys").step = BountyStep::Killed;
	const TalkAct paid = take(tileOf(who, p, Kind::Bounty), who, p);
	CHECK(paid.then == TalkAct::Then::Show);
	CHECK(paid.message.starts_with("Bounty: "));
	CHECK(p.gold >= 300);
	p.quests["granary_rats"] = {.given = true, .met = true, .done = true};
	const std::vector<TalkOption> options = talkOptions(who, p, tables(), partyTables());
	const auto tile = std::ranges::find(options, Kind::Bounty, &TalkOption::kind);
	REQUIRE(tile != options.end());
	CHECK(tile->title == "The month's bounty");
	CHECK(std::ranges::none_of(tile, options.end(), [](const TalkOption& o) { return o.kind == Kind::Quest; }));
	CHECK(take(*tile, who, p).said == BOUNTY_PAID);
	who.building = nullptr; // another person offers none
	CHECK_FALSE(std::ranges::contains(kinds(talkOptions(talker("zieda"), p, tables(), partyTables())), Kind::Bounty));
}

TEST_CASE("talk options: Trade, Learn skills, quests, topics and Leave in that order (Žieda at her shop)") {
	const Party p = party(0);
	const std::vector<TalkOption> options = talkOptions(talker("zieda"), p, tables(), partyTables());
	CHECK(
		kinds(options) ==
		std::vector<Kind>{Kind::Trade, Kind::LearnMenu, Kind::Quest, Kind::Topic, Kind::Topic, Kind::Topic, Kind::Leave}
	);
	CHECK(ids(options) == std::vector<std::string>{"", "", "herb_woman", "herbs", "mushrooms", "sickness", ""});
	CHECK(options[3].title == "Herbs");
	CHECK(options[2].title == partyTables().quest("herb_woman")->title);
	CHECK(options[1].title == "Learn skills");
	CHECK(options[0].title == "Trade");
	const std::vector<TalkOption> lessons = learnMenu(talker("zieda"), p, 0);
	CHECK(kinds(lessons) == std::vector<Kind>{Kind::Learn, Kind::Back, Kind::Leave});
	CHECK(lessons[0].id == "foraging");
	CHECK(lessons[0].title == learnTitle(partyTables(), p, 0, "foraging", LearnCheck::Gold));
	CHECK(options.back().title == "Leave");
	// Met in the street: no shop, no Trade.
	CHECK(kinds(talkOptions(talker("zieda", false), p, tables(), partyTables())).back() == Kind::Leave);
	CHECK_FALSE(
		std::ranges::contains(kinds(talkOptions(talker("zieda", false), p, tables(), partyTables())), Kind::Trade)
	);
}

TEST_CASE("talk options: a tavern's Buy food tile; no talk file, nobody to talk to: Leave alone") {
	const Party p = party(0);
	const ShopRow* tavern = shopOf(partyTables(), "rimgaile");
	REQUIRE(tavern != nullptr);
	const std::vector<TalkOption> options = talkOptions(talker("rimgaile"), p, tables(), partyTables());
	const auto food = std::ranges::find(options, Kind::Food, &TalkOption::kind);
	REQUIRE(options.end() - food >= 2);
	CHECK(food->title == foodTitle(*tavern, p));
	CHECK(food[1].kind == Kind::Bed); // plan tavern-bed
	CHECK(food[1].title == "Rent a room for 5");
	CHECK_FALSE(food[1].enabled); // an empty purse
	CHECK_FALSE(std::ranges::contains(kinds(options), Kind::Trade)); // she sells nothing but food

	const Talker silent{&npc("zieda"), nullptr, shopOf(partyTables(), "zieda")};
	CHECK(talkOptions(silent, p, tables(), partyTables()) == std::vector<TalkOption>{{Kind::Leave, {}, "Leave"}});
	CHECK(talkGreeting(silent, p, partyTables(), 0) == "...");
}

TEST_CASE("building-screen: Learn skills is never greyed; what the member knows or cannot learn is left out") {
	Party p = party(0); // an empty purse
	const Talker zieda = talker("zieda");
	CHECK(tileOf(zieda, p, Kind::LearnMenu).enabled);
	p.members[1].awards.emplace_back("foraging");
	CHECK(kinds(learnMenu(zieda, p, 0)) == std::vector<Kind>{Kind::Learn, Kind::Back, Kind::Leave});
	CHECK(kinds(learnMenu(zieda, p, 1)) == std::vector<Kind>{Kind::Back, Kind::Leave}); // NOTHING_TO_TEACH
	const std::vector<TalkOption> main = talkOptions(zieda, p, tables(), partyTables(), 1);
	const auto menu = std::ranges::find(main, Kind::LearnMenu, &TalkOption::kind);
	REQUIRE(menu != main.end());
	CHECK(menu->enabled);
	CHECK(menu->title == "Learn skills");
}

TEST_CASE("building-screen: the words show by themselves for a refusal and for who has several greetings") {
	Party p = party(0);
	std::vector<std::string> first;
	for (const NpcRow& row : tables().npcs) {
		if (row.building.empty() || !shippedTalk().contains(row.talk))
			continue;
		const Talker who = talker(row.id.c_str());
		for (Character& c : p.members)
			for (const AwardRow& a : partyTables().awards)
				if (a.kind == AwardKind::Guild || a.kind == AwardKind::Knowledge)
					c.awards.push_back(a.id);
		if (greetsFirst(who, p))
			first.push_back(row.id);
	}
	std::ranges::sort(first);
	CHECK(
		first == std::vector<std::string>{
					 "aldona",
					 "dailius",
					 "daugirdas",
					 "eckart",
					 "jogaile",
					 "konrad",
					 "kunigunde",
					 "lyubava",
					 "mantrimas",
					 "mstislav",
					 "rimgaile",
					 "rimtautas",
					 "ringaile",
					 "skirmantas",
					 "vytenis"
				 }
	);
	CHECK(greetsFirst(talker("ugne"), party(0))); // "Members only."
	NpcRow prince = npc("zieda");
	prince.speaks = {"slavic"};
	CHECK(greetsFirst({&prince, &shippedTalk().at("zieda"), nullptr}, party(0))); // no shared tongue
}

TEST_CASE("talk gates: no shared tongue, trade only and the refusal's words; a guild's door, Leave only") {
	Party p = party(100);
	NpcRow prince = npc("zieda");
	prince.speaks = {"slavic"};
	const Talker foreign{&prince, &shippedTalk().at("zieda"), shopOf(partyTables(), "zieda")};
	CHECK(talkAccess(foreign, p) == TalkAccess::Foreign);
	CHECK(tongueOf(TalkAccess::Foreign) == Tongue::Foreign);
	CHECK(tongueOf(TalkAccess::Open) == Tongue::Shared);
	CHECK(kinds(talkOptions(foreign, p, tables(), partyTables())) == std::vector<Kind>{Kind::Trade, Kind::Leave});
	CHECK(talkGreeting(foreign, p, partyTables(), 0) == "You don't understand Slavic.");

	const Talker keeper = talker("ugne");
	CHECK(talkAccess(keeper, p) == TalkAccess::Barred);
	CHECK(kinds(talkOptions(keeper, p, tables(), partyTables())) == std::vector<Kind>{Kind::Leave});
	CHECK(talkGreeting(keeper, p, partyTables(), 0) == "Members only.");
	REQUIRE(learn(partyTables(), p, 1, "guild_fire") == LearnCheck::Ok);
	CHECK(talkAccess(keeper, p) == TalkAccess::Open);
	CHECK(std::ranges::contains(kinds(talkOptions(keeper, p, tables(), partyTables())), Kind::Trade));
	CHECK(talkAccess(talker("ugne", false), party(0)) == TalkAccess::Open); // the door is the shop's
}

TEST_CASE("talk greeting: the plain one, a teacher's offers under it") {
	const Party p = party(0);
	const std::string greeting = talkGreeting(talker("zieda"), p, partyTables(), 0);
	CHECK(greeting == shippedTalk().at("zieda").greeting + "\n" + learnOffer(partyTables(), p, 0, "foraging"));
}

TEST_CASE("act: a topic says its text, a quest goes a step on, Learn teaches, Trade, Buy food, Leave") {
	Party p = party(1000);
	const Talker zieda = talker("zieda");
	const std::vector<TalkOption> options = talkOptions(zieda, p, tables(), partyTables());

	const TalkAct topic = take(options[3], zieda, p);
	CHECK(topic.then == TalkAct::Then::Show);
	CHECK(topic.said == shippedTalk().at("zieda").topics[0].text);
	CHECK(topic.message.empty());

	const TalkAct quest = take(options[2], zieda, p);
	CHECK(quest.then == TalkAct::Then::Show);
	CHECK(quest.said == partyTables().quest("herb_woman")->offer);
	CHECK(questStep(p, *partyTables().quest("herb_woman")) == QuestStep::Waiting);

	CHECK(take(options[1], zieda, p).then == TalkAct::Then::Learn);
	const std::vector<TalkOption> lessons = learnMenu(zieda, p, 2);
	CHECK(take(lessons[lessons.size() - 2], zieda, p).then == TalkAct::Then::Back);
	const TalkAct learned = take(lessons[0], zieda, p, 2);
	CHECK(learned.then == TalkAct::Then::Stay);
	CHECK(knows(p.members[2], "foraging"));
	CHECK(learned.message == learnText(partyTables(), p, 2, "foraging", LearnCheck::Ok));

	CHECK(take(options[0], zieda, p).then == TalkAct::Then::Trade);
	CHECK(take(options.back(), zieda, p).then == TalkAct::Then::Leave);

	const Talker tavern = talker("rimgaile");
	const TalkAct meal = take(tileOf(tavern, p, Kind::Food), tavern, p);
	CHECK(meal.then == TalkAct::Then::Stay);
	CHECK(p.food == 7); // filled up to her days (plan tavern-food-days)
	CHECK(meal.message.starts_with("Bought "));
	CHECK(meal.minutes == 0.0);
	const TalkAct full = take(tileOf(tavern, p, Kind::Food), tavern, p); // greyed: nothing
	CHECK(full.message.empty());
	CHECK(p.food == 7);

	const int fed = p.food, gold = p.gold; // plan tavern-bed
	p.members[0].health = 1;
	const TalkAct night = take(tileOf(tavern, p, Kind::Bed), tavern, p);
	CHECK(night.then == TalkAct::Then::Stay);
	CHECK(night.minutes >= 8 * 60); // the caller moves the clock
	CHECK(p.members[0].health > 1);
	CHECK(p.gold == gold - 5);
	CHECK(p.food == fed);
}

TEST_CASE("talk files: `needs` gates a topic or a greeting; its parse errors") {
	std::vector<std::string> errors;
	const Talk t = parsed(
		"greeting\nHello.\n"
		"greeting\nneeds quest:herb_woman\nBack again?\n"
		"greeting\nneeds quest:herb_woman:done item:chanterelle\nThank you, and a mushroom!\n"
		"topic a A\nneeds item:chanterelle\nA mushroom.\n"
		"topic b B\nAlways.\n",
		errors
	);
	CHECK(errors.empty());
	CHECK(t.greeting == "Hello.");
	REQUIRE(t.gated.size() == 2);
	CHECK(t.gated[0].text == "Back again?");
	REQUIRE(t.gated[1].needs.size() == 2);
	CHECK(t.gated[1].needs[0].kind == TalkNeed::Kind::QuestDone);
	CHECK(t.gated[1].needs[0].id == "herb_woman");
	CHECK(t.gated[1].needs[1].kind == TalkNeed::Kind::Item);
	CHECK(t.gated[1].needs[1].line == 7);
	REQUIRE(t.topics.size() == 2);
	CHECK(t.topics[0].needs.size() == 1);
	CHECK(t.topics[0].text == "A mushroom.");
	CHECK(t.topics[1].needs.empty());

	parsed("greeting\nHi.\nneeds quest:a\n", errors); // after the text
	CHECK(errors.size() == 1);
	parsed("line\nneeds quest:a\nHi.\n", errors); // not on a pool's line
	CHECK(errors.size() == 1);
	parsed("needs quest:a\ngreeting\nHi.\n", errors); // before any block
	CHECK(errors.size() == 1);
	parsed("greeting\nneeds quest\nHi.\n", errors); // no id
	CHECK(errors.size() == 1);
	parsed("greeting\nneeds rep:5 item:\nHi.\n", errors); // not a gate; no id
	CHECK(errors.size() == 2);
	parsed("greeting\nneeds\nHi.\n", errors);
	CHECK(errors.size() == 1);
	parsed("greeting\nneeds quest:a\nHi.\n", errors); // gated greetings only: nothing to say otherwise
	CHECK(errors.size() == 1);
	parsed("greeting\nHi.\ngreeting\nHo.\n", errors); // two plain ones
	CHECK(errors.size() == 1);
}

TEST_CASE("talk gates: quest given, quest done, item carried; the first gated greeting that holds") {
	std::vector<std::string> errors;
	const Talk t = parsed(
		"greeting\nHello.\n"
		"greeting\nneeds quest:herb_woman:done\nThank you.\n"
		"greeting\nneeds quest:herb_woman\nBack again?\n"
		"topic given Given\nneeds quest:herb_woman\nG.\n"
		"topic done Done\nneeds quest:herb_woman:done\nD.\n"
		"topic carried Carried\nneeds item:chanterelle\nC.\n",
		errors
	);
	REQUIRE(errors.empty());
	const Talker who{&npc("eitvilas"), &t, nullptr}; // the topics alone counted
	Party p = party(0);
	const auto shown = [&] {
		std::vector<std::string> out;
		for (const TalkOption& o : talkOptions(who, p, tables(), partyTables()))
			if (o.kind == Kind::Topic)
				out.push_back(o.id);
		return out;
	};
	const auto greeting = [&] {
		const std::string g = talkGreeting(who, p, partyTables(), 0);
		return g.substr(0, g.find('\n'));
	};
	CHECK(shown().empty());
	CHECK(greeting() == "Hello.");

	p.quests["herb_woman"].given = true;
	CHECK(holds(TalkNeed{TalkNeed::Kind::Quest, "herb_woman", 0}, p));
	CHECK_FALSE(holds(TalkNeed{TalkNeed::Kind::QuestDone, "herb_woman", 0}, p));
	CHECK(shown() == std::vector<std::string>{"given"});
	CHECK(greeting() == "Back again?");

	p.quests["herb_woman"].done = true;
	CHECK(shown() == std::vector<std::string>{"given", "done"});
	CHECK(greeting() == "Thank you."); // the first that holds

	REQUIRE(p.members[0].inventory.place(Item{"chanterelle"}, 0, 0, {}));
	CHECK(holds(TalkNeed{TalkNeed::Kind::Item, "chanterelle", 0}, p));
	CHECK(shown() == std::vector<std::string>{"given", "done", "carried"});
	CHECK_FALSE(holds(TalkNeed{TalkNeed::Kind::Quest, "granary_rats", 0}, p));
	CHECK(holds(std::vector<TalkNeed>{}, p));
}

TEST_CASE("talk gates: every gate names a quest or an item; the shipped talk passes") {
	std::vector<std::string> errors;
	const std::map<std::string, Talk> all = {
		{"ona", parsed("greeting\nHi.\ntopic a A\nneeds quest:nowhere item:dagger\nA.\n", errors)},
		{"jonas", parsed("greeting\nHi.\ngreeting\nneeds item:nothing\nHo.\n", errors)},
	};
	std::vector<std::string> found;
	checkTalkNeeds(partyTables(), tables(), all, "talk", found);
	REQUIRE(found.size() == 2);
	CHECK(found[0] == "talk/jonas.txt:4: needs: no item 'nothing' in items/");
	CHECK(found[1] == "talk/ona.txt:4: needs: no quest 'nowhere' in quests.tsv");

	std::vector<std::string> shipped;
	checkTalkNeeds(partyTables(), tables(), shippedTalk(), TALK_DIR, shipped);
	CHECK(shipped.empty());
}

TEST_CASE("kernave-duke: `admit` lines, the ways in past a door keeper; their parse errors and checks") {
	std::vector<std::string> errors;
	const Talk t = parsed("admit item:dagger quest:herb_woman\nadmit quest:granary_rats:done\ngreeting\nHi.\n", errors);
	CHECK(errors.empty());
	REQUIRE(t.admits.size() == 2);
	CHECK(t.admits[0].size() == 2);
	CHECK(t.admits[1][0].kind == TalkNeed::Kind::QuestDone);
	CHECK(t.greeting == "Hi.");
	Party p = party(0);
	CHECK_FALSE(admitted(&t, p));
	p.quests["herb_woman"].given = true;
	CHECK_FALSE(admitted(&t, p)); // every gate of one line
	REQUIRE(p.members[0].inventory.place(Item{"dagger"}, 0, 0, {}));
	CHECK(admitted(&t, p));
	Party q = party(0);
	q.quests["granary_rats"].done = true;
	CHECK(admitted(&t, q)); // any one line
	CHECK(admitted(nullptr, q)); // no talk file: shown
	CHECK(admitted(&shippedTalk().at("vaidotas"), q)); // no `admit`: shown

	parsed("admit\ngreeting\nHi.\n", errors);
	CHECK(errors.size() == 1);
	parsed("admit rep:5 item:\ngreeting\nHi.\n", errors);
	CHECK(errors.size() == 2);
	const std::map<std::string, Talk> all = {{"ona", parsed("admit quest:nowhere\ngreeting\nHi.\n", errors)}};
	std::vector<std::string> found;
	checkTalkNeeds(partyTables(), tables(), all, "talk", found);
	REQUIRE(found.size() == 1);
	CHECK(found[0] == "talk/ona.txt:1: needs: no quest 'nowhere' in quests.tsv");
}

TEST_CASE("kernave-duke: the steward's gate: in to the duke with his letter, not without, and again after giving it") {
	const Talk& duke = shippedTalk().at("vytenis");
	const Talker steward = talker("daugirdas");
	const auto greeting = [&](const Party& p) { return talkGreeting(steward, p, partyTables(), 0); };
	Party p = party(0);
	p.quests["answer_call"].given = true; // the party's from a new game
	CHECK_FALSE(admitted(&duke, p)); // no letter: the steward alone, turning the party away
	CHECK(admitted(&shippedTalk().at("daugirdas"), p));
	CHECK(greeting(p).starts_with("The duke receives those he called."));

	REQUIRE(p.members[1].inventory.place(Item{"invitation_letter"}, 0, 0, {}));
	CHECK(admitted(&duke, p)); // any member carrying it
	CHECK(greeting(p).starts_with("You carry the duke's seal"));
	const Talker vytenis = talker("vytenis");
	const std::vector<TalkOption> options = talkOptions(vytenis, p, tables(), partyTables());
	CHECK(std::ranges::contains(ids(options), std::string("answer_call")));
	const TalkAct handed = take({Kind::Quest, "answer_call", {}}, vytenis, p);
	CHECK(handed.said == partyTables().quest("answer_call")->done);
	CHECK(questStep(p, *partyTables().quest("answer_call")) == QuestStep::Done);

	CHECK_FALSE(carries(p, "invitation_letter")); // the duke has it now
	CHECK(admitted(&duke, p)); // and his door stays open
	CHECK(greeting(p).starts_with("Welcome back."));
	CHECK(talkGreeting(vytenis, p, partyTables(), 0).starts_with("My letter-bearers!"));
}

TEST_CASE("languages: the deal's terms: the keeper's tongue and the reputation with their land are in the price") {
	Party p = party(300);
	Talker smith = talker("tautvydas");
	smith.faction = "baltic";
	const ItemRow* dagger = tables().item("dagger");
	REQUIRE(dagger != nullptr);
	const auto asks = [&] { return buyPrice(*smith.shop, *dagger, dealTerms(smith, p, 0)); };
	CHECK(dealTerms(smith, p, 0).tongue == Tongue::Shared);
	CHECK(asks() == 40);
	for (Character& c : p.members)
		std::erase(c.awards, "baltic");
	CHECK(dealTerms(smith, p, 0).tongue == Tongue::Foreign);
	CHECK(asks() == 52);
	p.standing["baltic"].points = -25;
	CHECK(dealTerms(smith, p, 0).reputation == -25);
	CHECK(asks() > 52);
}
