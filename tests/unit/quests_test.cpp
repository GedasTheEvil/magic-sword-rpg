// Quests (plan village-quests): quests.tsv's goals and errors, the cross checks, giving, the steps, a bring goal's
// items taken, a kill goal met and kept, the rewards (gold, experience, the item, the award to all four), a quest not
// given or rewarded twice, the quest log. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/quests.h"
#include "../../src/world/item_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <array>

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

Party emptyParty() {
	Party party = defaultParty(partyTables());
	for (Character& c : party.members)
		c.inventory = {};
	return party;
}

void give(Party& party, int m, const std::string& id, int n) {
	for (int i = 0; i < n; i++)
		REQUIRE(putInGrids(tables(), party, m, *tables().item(id), {}) >= 0);
}

ItemCells oneCell(const ItemRow& /*item*/) { return {}; }

QuestTalk talk(Party& party, const std::string& id, int selected = 0) {
	return talkQuest(tables(), partyTables(), party, selected, *partyTables().quest(id), oneCell);
}

const std::string HEAD = "id\tgiver\ttitle\taward\tgoal\tgold\texperience\titem\toffer\twaiting\tdone\tlog\n";

std::vector<std::string> errorsOf(const std::string& goal) {
	MapErrors errors("q");
	parseQuests(HEAD + "q\tzieda\tT\tquest_herb_woman\t" + goal + "\t1\t1\t\to\tw\td\tl\n", errors);
	return errors.all();
}

} // namespace

TEST_CASE("quests table: bring and kill goals; a bad goal is an error") {
	MapErrors errors("q");
	const std::vector<QuestRow> rows = parseQuests(
		HEAD + "a\tzieda\tT\tquest_herb_woman\tbring chanterelle 5 bilberry 2\t10\t20\tbow\to\tw\td\tl\n" +
			"b\tvaidotas\tT\tquest_granary_rats\tkill pagirys rat rat_giant\t\t\t\to\tw\td\tl\n" +
			"c\teitvilas\tT\tquest_bat_cave\tkill bat-cave\t\t\t\to\tw\td\tl\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 3);
	CHECK(rows[0].goal.kind == QuestGoal::Kind::Bring);
	CHECK(rows[0].goal.items == std::vector<std::pair<std::string, int>>{{"chanterelle", 5}, {"bilberry", 2}});
	CHECK(rows[0].gold == 10);
	CHECK(rows[0].experience == 20);
	CHECK(rows[0].item == "bow");
	CHECK(rows[1].goal.kind == QuestGoal::Kind::Kill);
	CHECK(rows[1].goal.map == "pagirys");
	CHECK(rows[1].goal.monsters == std::vector<std::string>{"rat", "rat_giant"});
	CHECK(rows[2].goal.monsters.empty());

	CHECK(errorsOf("bring chanterelle").size() == 1);
	CHECK(errorsOf("bring chanterelle 0").size() == 1);
	CHECK(errorsOf("bring chanterelle five").size() == 1);
	CHECK(errorsOf("kill").size() == 1);
	CHECK(errorsOf("find the fern flower").size() == 1);
}

TEST_CASE("quests cross checks: the giver, the goal's items, monsters and map, the reward's item, the award") {
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(
		HEAD + "a\tnobody\tT\tquest_herb_woman\tbring nothing 1\t\t\tno_item\to\tw\td\tl\n" +
			"b\tvaidotas\tT\tquest_granary_rats\tkill no-map dragon\t\t\t\to\tw\td\tl\n",
		errors
	);
	REQUIRE(errors.empty());
	std::vector<std::string> found;
	checkQuests(t, tables(), "tables", CONTENT_DIR "maps", found);
	CHECK(found.size() == 5);
	const auto has = [&](const std::string& part) {
		return std::ranges::any_of(found, [&](const std::string& e) { return e.find(part) != std::string::npos; });
	};
	CHECK(has("tables/quests.tsv:2: giver: no person 'nobody'"));
	CHECK(has("goal: no item 'nothing'"));
	CHECK(has("item: no item 'no_item'"));
	CHECK(has("goal: no map 'no-map'"));
	CHECK(has("goal: no monster 'dragon'"));

	std::vector<std::string> shipped;
	checkQuests(partyTables(), tables(), "tables", CONTENT_DIR "maps", shipped);
	CHECK(shipped.empty());
}

TEST_CASE("quest: given once, waiting until the goal is met; the bring goal's items taken, the rewards to all four") {
	Party party = emptyParty();
	party.gold = 0;
	const QuestRow& q = *partyTables().quest("herb_woman");
	CHECK(questStep(party, q) == QuestStep::Offer);
	QuestTalk said = talk(party, "herb_woman");
	CHECK(said.said == q.offer);
	CHECK(said.message == "New quest: " + q.log);
	CHECK(questStep(party, q) == QuestStep::Waiting);
	CHECK(currentQuests(partyTables(), party).size() == 1);

	give(party, 0, "chanterelle", 3);
	give(party, 1, "chanterelle", 2);
	give(party, 1, "bilberry", 4);
	said = talk(party, "herb_woman");
	CHECK(said.said == q.waiting); // one bilberry short
	CHECK(said.message.empty());
	give(party, 2, "bilberry", 2);
	CHECK(questStep(party, q) == QuestStep::Ready);

	party.members[3].conditions.set(static_cast<size_t>(Condition::Dead));
	party.members[1].skills[static_cast<size_t>(Skill::Learning)] = {1, Rank::Normal}; // plan passive-skills: +10 %
	said = talk(party, "herb_woman", 2);
	CHECK(said.said == q.done);
	CHECK(said.message.starts_with("Quest done: "));
	CHECK(questStep(party, q) == QuestStep::Done);
	CHECK(countInGrids(party, "chanterelle") == 0);
	CHECK(countInGrids(party, "bilberry") == 1); // one more than asked: kept
	CHECK(countInGrids(party, q.item) == 1);
	CHECK(party.members[2].inventory.items().back().item.id == q.item); // the selected one's
	CHECK(party.gold == q.gold);
	CHECK(party.members[0].experience == q.experience);
	CHECK(party.members[1].experience == q.experience + q.experience / 10); // Learning on a reward
	CHECK(party.members[3].experience == 0); // the dead get none
	for (int m = 0; m < PARTY_SIZE; m++)
		CHECK(has(partyTables(), party, m, q.award)); // the dead too: they were there
	CHECK(currentQuests(partyTables(), party).empty());
	CHECK(questsDone(party) == 1);

	// Not given or rewarded twice.
	said = talk(party, "herb_woman");
	CHECK(said.said == q.done);
	CHECK(said.message.empty());
	CHECK(party.gold == q.gold);
}

TEST_CASE("quest: a reward item with no room keeps the quest ready, nothing taken") {
	Party party = emptyParty();
	const QuestRow& q = *partyTables().quest("bat_cave");
	talk(party, "bat_cave");
	markKills(partyTables(), party, "bat-cave", [](const auto&, const std::string&) { return true; });
	for (int m = 0; m < PARTY_SIZE; m++)
		give(party, m, "whetstone", GRID_WIDTH * GRID_HEIGHT);
	const int gold = party.gold;
	const QuestTalk said = talk(party, "bat_cave");
	CHECK(said.message == "No room for the Bow: make room first");
	CHECK(questStep(party, q) == QuestStep::Ready);
	CHECK(party.gold == gold);
	CHECK_FALSE(has(partyTables(), party, 0, q.award));
}

TEST_CASE("quest: a kill goal is met on its map once its monsters are all dead, given or not, and stays met") {
	Party party = emptyParty();
	const QuestRow& q = *partyTables().quest("granary_rats");
	std::vector<std::string> asked;
	bool clear = false;
	const auto cleared = [&](const std::vector<std::string>& ids, const std::string& /*keys*/) {
		asked = ids;
		return clear;
	};
	CHECK(markKills(partyTables(), party, "pagirys", cleared).empty());
	CHECK(asked == std::vector<std::string>{"rat", "rat_giant"});
	clear = true;
	CHECK(markKills(partyTables(), party, "bat-cave", cleared).size() == 1); // the bats', not the rats'
	CHECK(questStep(party, q) == QuestStep::Offer);
	CHECK(markKills(partyTables(), party, "pagirys", cleared).size() == 1); // before it is given
	CHECK(questStep(party, q) == QuestStep::Offer);
	clear = false; // the monsters back (the debug respawn): it stays met
	CHECK(markKills(partyTables(), party, "pagirys", cleared).empty());
	talk(party, "granary_rats");
	CHECK(questStep(party, q) == QuestStep::Ready); // given after the deed: ready at once
	const QuestTalk said = talk(party, "granary_rats");
	CHECK(said.said == q.done);
}

namespace {

// Plan quest-deliver's columns, as a later errand has them: a letter to Zieda, then a second quest once it is done.
const std::string ERRAND_HEAD =
	"id\tgiver\tto\ttitle\taward\tgoal\tgold\texperience\titem\toffer\twaiting\tdone\tlog\tneeds\tadvance\n";
const std::string LETTER =
	"letter\tvaidotas\tzieda\tLetter\tquest_herb_woman\tbring invitation_letter 1\t20\t10\t\to\tw\td\tl\t\t50\n";

std::vector<std::string> crossErrors(const std::string& rows) {
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(ERRAND_HEAD + rows, errors);
	REQUIRE(errors.empty());
	std::vector<std::string> found;
	checkQuests(t, tables(), "tables", CONTENT_DIR "maps", found);
	return found;
}

} // namespace

TEST_CASE("quest-deliver: an advance when it is taken, once; the item handed to another person than the giver") {
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(ERRAND_HEAD + LETTER, errors);
	REQUIRE(errors.empty());
	const QuestRow& q = *t.quest("letter");
	CHECK(q.advance == 50);
	Party party = emptyParty();
	party.gold = 0;
	const auto say = [&] { return talkQuest(tables(), t, party, 0, q, oneCell); };
	CHECK(questHolder(party, q) == "vaidotas");
	CHECK(say().message == "New quest: l (50 gold in advance)");
	CHECK(party.gold == 50);
	CHECK(questHolder(party, q) == "zieda");
	CHECK(questsOf(t, party, "vaidotas").empty());
	REQUIRE(questsOf(t, party, "zieda").size() == 1);
	CHECK(say().said == q.waiting);
	CHECK(party.gold == 50); // not paid again
	give(party, 1, "invitation_letter", 1);
	CHECK(say().said == q.done);
	CHECK(countInGrids(party, "invitation_letter") == 0);
	CHECK(party.gold == 70);
	CHECK(questDone(party, "letter"));
}

TEST_CASE("quest-deliver: a quest is offered only once those it needs are done") {
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(
		ERRAND_HEAD + LETTER + "next\tzieda\t\tNext\tquest_bat_cave\tkill bat-cave\t\t\t\to\tw\td\tl\tletter\t\n",
		errors
	);
	REQUIRE(errors.empty());
	const QuestRow& next = *t.quest("next");
	Party party = emptyParty();
	CHECK_FALSE(questOpen(party, next));
	CHECK(questsOf(t, party, "zieda").empty());
	party.quests["letter"].given = true;
	CHECK_FALSE(questOpen(party, next)); // taken is not done
	party.quests["letter"].met = party.quests["letter"].done = true;
	CHECK(questOpen(party, next));
	const std::vector<const QuestRow*> shown = questsOf(t, party, "zieda");
	CHECK(std::ranges::find(shown, &next) != shown.end());

	CHECK(crossErrors(LETTER).empty());
	const std::string row = "\tzieda\t\tT\tquest_bat_cave\tkill bat-cave\t\t\t\to\tw\td\tl\t";
	const std::vector<std::string> unknown = crossErrors("a" + row + "gone\t\n");
	REQUIRE(unknown.size() == 1);
	CHECK(unknown[0].find("no quest 'gone'") != std::string::npos);
	CHECK_FALSE(crossErrors("a" + row + "b\t\nb" + row + "a\t\n").empty()); // a circle: neither is ever offered
}

TEST_CASE("travel-locks: an edge or a coach opened by a quest the table does not have is an error") {
	std::vector<std::string> errors;
	Region region;
	region.text.edges[0] = {"up", 1, 7, "granary_rats"};
	checkEdgeQuests(partyTables(), region, "m", errors);
	CHECK(errors.empty());
	region.text.edges[0].needs = "gone";
	checkEdgeQuests(partyTables(), region, "m", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0] == "m/region.map:7: edge: needs: no quest 'gone' in quests.tsv");

	errors.clear();
	Tables t = tables();
	checkCoachQuests(partyTables(), t, "tables", errors);
	CHECK(errors.empty());
	BuildingRow stable;
	stable.line = 9;
	stable.coaches.push_back({"there", "stable_there", 1, 30, "gone"});
	t.buildings.push_back(stable);
	checkCoachQuests(partyTables(), t, "tables", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0] == "tables/buildings.tsv:9: coach: needs: no quest 'gone' in quests.tsv");
}

TEST_CASE("food-as-days: a region hostile until a quest the table does not have is an error") {
	MapErrors parse("m");
	Region region;
	region.text = parseRegionText(
		"region r\nheights h.png scale 1 base 0\nsurfaces s.png\nhostile until nothing\n",
		parse
	);
	std::vector<std::string> errors;
	checkEdgeQuests(partyTables(), region, "m", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0] == "m/region.map:4: hostile: until: no quest 'nothing' in quests.tsv");
}

TEST_CASE("quests of a person, the quest log on the Awards page") {
	Party party = emptyParty();
	CHECK(questsOf(partyTables(), party, "zieda").size() == 1);
	CHECK(questsOf(partyTables(), party, "rimgaile").empty());
	const CharacterScreenLayout layout = characterScreen(CharacterPage::Awards);
	AwardsPageLayout page = awardsPage(layout, partyTables(), party, 0);
	const auto anyCurrent = [&] {
		return std::ranges::any_of(page.lines, [](const AwardLine& l) { return l.current; });
	};
	CHECK_FALSE(anyCurrent());
	talk(party, "granary_rats");
	page = awardsPage(layout, partyTables(), party, 0);
	REQUIRE(page.lines.size() >= 2);
	CHECK(page.lines[0].current); // the heading first
	CHECK(page.lines[0].quest == nullptr);
	CHECK(page.lines[1].quest == partyTables().quest("granary_rats"));
	CHECK(awardLineAt(page, page.lines[1].rect.cx(), page.lines[1].rect.cy()) == &page.lines[1]);
	CHECK(awardAt(page, page.lines[1].rect.cx(), page.lines[1].rect.cy()) == nullptr);
	CHECK_FALSE(page.empty);

	// A text too long for its line goes on in the next one (plan errand-gifts), every part a hit; scrolling counts it.
	const auto halves = [](const std::string& text, float width) {
		CHECK(width > 40.f);
		const size_t cutAt = std::min<size_t>(10, text.size());
		return std::vector<std::string>{text.substr(0, cutAt), text.substr(cutAt)};
	};
	const AwardsPageLayout cut = awardsPage(layout, partyTables(), party, 0, 0, halves);
	REQUIRE(cut.lines.size() >= 3);
	CHECK(cut.lines[1].text + cut.lines[2].text == partyTables().quest("granary_rats")->log);
	CHECK_FALSE(cut.lines[1].more);
	CHECK(cut.lines[2].more);
	CHECK(cut.lines[2].quest == cut.lines[1].quest);
	CHECK(awardLineAt(cut, cut.lines[2].rect.cx(), cut.lines[2].rect.cy()) == &cut.lines[2]);
	CHECK(cut.lines[2].rect.y < cut.lines[1].rect.y);
}

TEST_CASE("the main line's opening (plan invitation-letter): a new party holds the duke's letter, its quest current") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	const std::optional<PartyTables> pt = loadPartyTables(TABLES_DIR, errors);
	REQUIRE(errors.empty());
	const QuestRow* call = pt->quest("answer_call");
	REQUIRE(call != nullptr);
	CHECK(call->giver.empty()); // no tile: the party's from the start
	Party party = defaultParty(*pt);
	CHECK(questsOf(*pt, party, "").empty());
	giveStartingItems(*tables, *pt, TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	CHECK(countInGrids(party, "invitation_letter") == 1);
	CHECK(std::ranges::any_of(party.members[0].inventory.items(), [](const PlacedItem& p) {
		return p.item.id == "invitation_letter"; // the first character's
	}));
	CHECK(questStep(party, *call) == QuestStep::Ready); // carried; done once the duke takes it (plan kernave-duke)
	const std::vector<const QuestRow*> current = currentQuests(*pt, party);
	CHECK(std::ranges::contains(current, call));
	checkQuests(*pt, *tables, TABLES_DIR, CONTENT_DIR "maps", errors);
	CHECK(errors.empty()); // no giver is no error

	// Its text: read by a right-click, the info box's paragraphs.
	const ItemRow* letter = tables->item("invitation_letter");
	REQUIRE(letter != nullptr);
	CHECK(letter->kind == ItemKind::Quest);
	CHECK(tables->textOf(letter->text).starts_with("To every free man and woman of every land"));
	const ItemInfoBox info = itemInfoBox(*tables, *pt, Item{"invitation_letter"});
	CHECK(info.name == "Letter of invitation");
	REQUIRE(info.reading.size() > 2);
	CHECK(info.reading.front().starts_with("To every free man"));
	CHECK(info.reading.back() == "Vytenis, by his own seal."); // a paragraph each
	CHECK(tables->textOf("no_such_text").empty());
}

TEST_CASE(
	"kernave-duke: a quest's `to` person shows its tile once it is given, the giver's before; a bad one is an error"
) {
	MapErrors errors("q");
	PartyTables t = partyTables();
	const std::string head = "id\tgiver\tto\ttitle\taward\tgoal\tgold\texperience\titem\toffer\twaiting\tdone\tlog\n";
	t.quests = parseQuests(
		head + "a\tzieda\tvaidotas\tT\tquest_herb_woman\tbring chanterelle 1\t\t\t\to\tw\td\tl\n" +
			"b\t\tnobody\tT\tquest_herb_woman\tbring chanterelle 1\t\t\t\to\tw\td\tl\n",
		errors
	);
	REQUIRE(errors.empty());
	REQUIRE(t.quests.size() == 2);
	CHECK(t.quests[0].to == "vaidotas");
	Party party = emptyParty();
	CHECK(questHolder(party, t.quests[0]) == "zieda"); // on offer: the giver's
	CHECK(questsOf(t, party, "zieda").front()->id == "a");
	party.quests["a"].given = true;
	CHECK(questHolder(party, t.quests[0]) == "vaidotas"); // given: brought to vaidotas
	CHECK(std::ranges::none_of(questsOf(t, party, "zieda"), [](const QuestRow* q) { return q->id == "a"; }));
	CHECK(questsOf(t, party, "vaidotas").front()->id == "a");
	CHECK(questHolder(party, *partyTables().quest("herb_woman")) == "zieda"); // no `to`: the giver throughout

	std::vector<std::string> found;
	checkQuests(t, tables(), "tables", CONTENT_DIR "maps", found);
	REQUIRE(found.size() == 1);
	CHECK(found[0] == "tables/quests.tsv:3: to: no person 'nobody' in npcs.tsv");
}

TEST_CASE("kernave-duke: the duke takes his letter: answer_call done, 1000 experience each, no gold, the letter gone") {
	std::vector<std::string> errors;
	Party party = defaultParty(partyTables());
	giveStartingItems(tables(), partyTables(), TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	const QuestRow& call = *partyTables().quest("answer_call");
	CHECK(questHolder(party, call) == "vytenis");
	REQUIRE(questsOf(partyTables(), party, "vytenis").size() == 1);
	const int gold = party.gold;
	std::vector<std::int64_t> before;
	for (const Character& c : party.members)
		before.push_back(c.experience);
	const QuestTalk said = talk(party, "answer_call");
	CHECK(said.said == call.done);
	CHECK(said.said.find("I have a task") != std::string::npos);
	CHECK(questStep(party, call) == QuestStep::Done);
	CHECK(countInGrids(party, "invitation_letter") == 0);
	CHECK(party.gold == gold);
	for (size_t m = 0; m < party.members.size(); m++)
		CHECK(party.members[m].experience == before[m] + 1000);
	CHECK(talk(party, "answer_call").said == call.done); // thanked for again, nothing more
	CHECK(party.members[0].experience == before[0] + 1000);
}

TEST_CASE("quests table: escort, pays and the reputation `none` (plan bandit-lair)") {
	const std::string head = "id\tgiver\ttitle\taward\tgoal\treputation\toffer\twaiting\tdone\tlog\tpays\n";
	MapErrors errors("q");
	const std::vector<QuestRow> rows = parseQuests(
		head + "a\tzieda\tT\tquest_herb_woman\tescort vaidotas\t\to\tw\td\tl\t\n" +
			"b\tzieda\tT\tquest_herb_woman\tbring chanterelle 1\tnone\to\tw\td\tl\t200\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].goal.kind == QuestGoal::Kind::Escort);
	CHECK(rows[0].goal.npc == "vaidotas");
	CHECK_FALSE(rows[0].noReputation);
	CHECK(rows[1].pays == 200);
	CHECK(rows[1].noReputation);
	CHECK(rows[1].reputation.empty());

	CHECK(errorsOf("escort").size() == 1);
	CHECK(errorsOf("escort vaidotas zieda").size() == 1);
	MapErrors wrong("q");
	parseQuests(head + "c\tzieda\tT\tquest_herb_woman\tescort vaidotas\t\to\tw\td\tl\t5\n", wrong);
	CHECK(wrong.all().size() == 1); // pays goes with `bring`
}
