// The duke's errand (plan dukes-errand) on the shipped tables: one tile gives the three letters and 300 gold, a letter
// each to its lord for his answer and a share of the experience, in any order, the three answers to the duke for the
// deed; no room for the letters, nothing taken; the `with` and `gives` columns' checks.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/game_time.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <tuple>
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

struct Lord {
	std::string quest, person, letter, answer, faction, gift;
};
const std::array<Lord, 3> LORDS{
	{{"letter_medvegalis", "skirmantas", "duke_letter_medvegalis", "answer_medvegalis", "baltic", "fire_pot"},
	 {"letter_ritterburg", "konrad", "duke_letter_ritterburg", "answer_ritterburg", "germanic", "amber_gift"},
	 {"letter_belozersk", "mstislav", "duke_letter_belozersk", "answer_belozersk", "slavic", "sable_fur"}}
};

const QuestRow& quest(const std::string& id) {
	const QuestRow* q = partyTables().quest(id);
	REQUIRE(q != nullptr);
	return *q;
}

// The party before the duke, its call answered, the grids empty.
Party answered() {
	Party party = defaultParty(partyTables());
	for (Character& c : party.members)
		c.inventory = {};
	party.gold = 0;
	party.quests["answer_call"] = {.given = true, .met = false, .done = true};
	return party;
}

ItemCells letterCells(const ItemRow& /*item*/) { return {.w = 1, .h = 2}; }

QuestTalk talk(Party& party, const std::string& id, const std::string& faction = "duke") {
	return talkQuest(tables(), partyTables(), party, 0, quest(id), letterCells, faction);
}

void hold(Party& party, const std::string& id) {
	const ItemRow* row = tables().item(id);
	REQUIRE(row != nullptr);
	REQUIRE(putInGrids(tables(), party, 0, *row, letterCells(*row)) >= 0);
}

std::vector<std::string> tiles(const Party& party, const std::string& person) {
	std::vector<std::string> out;
	for (const QuestRow* q : questsOf(partyTables(), party, person))
		out.push_back(q->id);
	return out;
}

} // namespace

TEST_CASE("dukes-errand: offered after the call only, by one tile; it gives three letters and 300 gold") {
	Party party = answered();
	party.quests.clear();
	CHECK_FALSE(std::ranges::contains(tiles(party, "vytenis"), std::string("dukes_errand")));
	party = answered();
	CHECK(tiles(party, "vytenis") == std::vector<std::string>{"answer_call", "dukes_errand"});
	for (const Lord& l : LORDS)
		CHECK(tiles(party, l.person).empty());

	const QuestTalk said = talk(party, "dukes_errand");
	CHECK(said.said == quest("dukes_errand").offer);
	CHECK(said.message.ends_with("(300 gold in advance)"));
	CHECK(party.gold == 300);
	CHECK(currentQuests(partyTables(), party).size() == 4); // the three letters, and the answers to the duke
	for (const Lord& l : LORDS) {
		CHECK(countInGrids(party, l.letter) == 1);
		CHECK(tiles(party, l.person).front() == l.quest); // the bajoras' favour after it (plan errand-gifts)
	}
	CHECK(talk(party, "dukes_errand").said == quest("dukes_errand").waiting);
	CHECK(party.gold == 300); // once
}

TEST_CASE("dukes-errand: no room for a letter: nothing is taken or given") {
	Party party = answered();
	for (Character& c : party.members)
		while (const auto at = c.inventory.freeCell({.w = 1, .h = 1}))
			REQUIRE(c.inventory.place(Item{"potion_healing"}, at->first, at->second, {}));
	party.members[2].inventory.take(0, 0);
	party.members[2].inventory.take(0, 1); // room for one letter of three
	const QuestTalk said = talk(party, "dukes_errand");
	CHECK(said.message.starts_with("No room for the Letter to"));
	CHECK(party.gold == 0);
	CHECK(countInGrids(party, "duke_letter_medvegalis") == 0);
	CHECK(questStep(party, quest("dukes_errand")) == QuestStep::Offer);
	CHECK(questStep(party, quest("letter_medvegalis")) == QuestStep::Offer);
}

TEST_CASE("dukes-errand: in any order each lord takes his letter, answers and pays a share; the deed with all three") {
	std::array<size_t, 3> order{0, 1, 2};
	do {
		Party party = answered();
		talk(party, "dukes_errand");
		const std::int64_t before = party.members[0].experience;
		int done = 0;
		for (const size_t i : order) {
			const Lord& l = LORDS[i];
			CHECK(talk(party, "dukes_errand").said == quest("dukes_errand").waiting);
			const int name = reputation(party, l.faction);
			// Plan errand-gifts: without his gift he asks for it, and keeps nothing.
			CHECK(talk(party, l.quest, l.faction).said == quest(l.quest).waiting);
			CHECK(countInGrids(party, l.letter) == 1);
			hold(party, l.gift);
			CHECK(talk(party, l.quest, l.faction).said == quest(l.quest).done);
			CHECK(countInGrids(party, l.letter) == 0);
			CHECK(countInGrids(party, l.gift) == 0);
			CHECK(countInGrids(party, l.answer) == 1);
			CHECK(party.members[0].experience == before + 1500 * ++done);
			CHECK(reputation(party, l.faction) == name + 3);
			talk(party, l.quest, l.faction); // asked again: nothing more
			CHECK(countInGrids(party, l.answer) == 1);
		}
		CHECK(countInGrids(party, "deed_vilkakalnis") == 0);
		const QuestTalk said = talk(party, "dukes_errand");
		CHECK(said.said == quest("dukes_errand").done);
		CHECK(countInGrids(party, "deed_vilkakalnis") == 1);
		for (const Lord& l : LORDS)
			CHECK(countInGrids(party, l.answer) == 0);
		CHECK(party.members[0].experience == before + 6000);
		CHECK(party.gold == 300); // the land is the reward
		CHECK(currentQuests(partyTables(), party).empty());
		for (const Character& c : party.members)
			CHECK(std::ranges::contains(c.awards, std::string("quest_dukes_errand")));
	} while (std::ranges::next_permutation(order).found);
}

TEST_CASE("quests table: with and gives: the head's giver, no needs of its own, items that exist") {
	const std::string head = "id\tgiver\tto\ttitle\taward\tgoal\toffer\twaiting\tdone\tlog\tneeds\twith\tgives\n";
	const auto row = [](const std::string& id, const std::string& giver, const std::string& end) {
		return id + "\t" + giver + "\t\tT\tquest_bat_cave\tkill bat-cave\to\tw\td\tl\t" + end + "\n";
	};
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(
		head + row("a", "zieda", "\t\t") + row("b", "zieda", "\ta\tbow nothing") + row("c", "vaidotas", "\ta\t") +
			row("d", "zieda", "\tnowhere\t") + row("e", "zieda", "a\ta\t"),
		errors
	);
	REQUIRE(errors.empty());
	CHECK(takenTogether(t, t.quests[0]).size() == 4);
	std::vector<std::string> found;
	checkQuests(t, tables(), "tables", CONTENT_DIR "maps", found);
	REQUIRE(found.size() == 4);
	CHECK(found[0] == "tables/quests.tsv:3: gives: no item 'nothing' in items/");
	CHECK(found[1].starts_with("tables/quests.tsv:4: with: 'a' is taken from this one's giver"));
	CHECK(found[2] == "tables/quests.tsv:5: with: no quest 'nowhere' in quests.tsv");
	CHECK(found[3].starts_with("tables/quests.tsv:6: needs:"));
}

TEST_CASE(
	"errand-gifts: the bajoras' favour, only while the party has his letter: a pot, the elder's embers, the answer"
) {
	Party party = answered();
	CHECK(tiles(party, "skirmantas").empty());
	talk(party, "dukes_errand");
	CHECK(tiles(party, "skirmantas") == std::vector<std::string>{"letter_medvegalis", "favour_medvegalis"});
	CHECK(tiles(party, "vaidotas") == std::vector<std::string>{"granary_rats"});
	CHECK(talk(party, "favour_medvegalis", "baltic").said == quest("favour_medvegalis").offer);
	CHECK(countInGrids(party, "clay_pot") == 1);
	CHECK(tiles(party, "vaidotas") == std::vector<std::string>{"granary_rats", "favour_medvegalis"});
	CHECK(talk(party, "letter_medvegalis", "baltic").said == quest("letter_medvegalis").waiting);

	const std::int64_t before = party.members[0].experience;
	CHECK(talk(party, "favour_medvegalis", "baltic").said == quest("favour_medvegalis").done);
	CHECK(countInGrids(party, "clay_pot") == 0);
	CHECK(countInGrids(party, "fire_pot") == 1);
	CHECK(party.members[0].experience == before + 500);
	CHECK(talk(party, "letter_medvegalis", "baltic").said == quest("letter_medvegalis").done);
	CHECK(countInGrids(party, "fire_pot") == 0);
	CHECK(countInGrids(party, "answer_medvegalis") == 1);

	// A save from before the gifts, the bajoras' answer given: no favour is asked for any more.
	Party old = answered();
	old.quests["dukes_errand"] = {.given = true, .met = false, .done = false};
	old.quests["letter_medvegalis"] = {.given = true, .met = false, .done = true};
	CHECK(tiles(old, "skirmantas") == std::vector<std::string>{"letter_medvegalis"});
}

TEST_CASE("errand-gifts: each gift is for sale, more than one, and not at the lord's door only") {
	for (const auto& [shop, item] : {std::pair{"trader_house", "amber_gift"}, {"fur_trader", "sable_fur"}}) {
		const auto row = std::ranges::find(partyTables().shops, std::string(shop), &ShopRow::id);
		REQUIRE(row != partyTables().shops.end());
		CHECK(stockLeft(answered(), *row, item) >= 2);
	}
}

TEST_CASE("quest-goods-sold-out: a gift sold out is on the shelf again the next First Day, an old save's too") {
	const auto days = [](int n) { return static_cast<double>(n) * MINUTES_PER_DAY; };
	CHECK(restockWeek(days(0)) == 0); // day 1, Third Day
	CHECK(restockWeek(days(5) - 1) == 0); // Seventh Day's last minute
	CHECK(restockWeek(days(5)) == 1); // First Day
	CHECK(restockWeek(days(12)) == 2);
	for (const auto& [keeper, item, stock] : {std::tuple{"rimtautas", "amber_gift", 4}, {"radko", "sable_fur", 2}}) {
		CAPTURE(keeper);
		const ShopRow& shop = *shopOf(partyTables(), keeper);
		Talker who{.person = tables().npc(keeper), .shop = &shop};
		const TalkOption trade{TalkOption::Kind::Trade, {}, "Trade"};
		const auto open = [&](Party& party, double now) {
			who.now = now;
			const TalkAct done = act(trade, who, party, tables(), partyTables(), 0, [](const ItemRow&) {
				return ItemCells{};
			});
			CHECK(done.then == TalkAct::Then::Trade);
			return stockLeft(party, shop, item);
		};
		Party party = answered();
		CHECK(open(party, days(0)) == stock);
		party.bought[shop.id][item] = stock;
		CHECK(open(party, days(5) - 1) == 0);
		CHECK(open(party, days(5)) == stock);
		party.bought[shop.id][item] = 1;
		CHECK(open(party, days(6)) == stock - 1); // the same week: no second lot
		Party old = answered(); // no week saved
		old.bought[shop.id][item] = stock;
		CHECK(open(old, days(40)) == stock);
	}
}

TEST_CASE("quests table: during names another quest") {
	const std::string head = "id\tgiver\ttitle\taward\tgoal\toffer\twaiting\tdone\tlog\tduring\n";
	const std::string row = "\tzieda\tT\tquest_bat_cave\tkill bat-cave\to\tw\td\tl\t";
	PartyTables t = partyTables();
	MapErrors errors("q");
	t.quests = parseQuests(head + "a" + row + "\nb" + row + "a\nc" + row + "c\nd" + row + "nowhere\n", errors);
	REQUIRE(errors.empty());
	std::vector<std::string> found;
	checkQuests(t, tables(), "tables", CONTENT_DIR "maps", found);
	REQUIRE(found.size() == 2);
	CHECK(found[0] == "tables/quests.tsv:4: during: no other quest 'c' in quests.tsv");
	CHECK(found[1] == "tables/quests.tsv:5: during: no other quest 'nowhere' in quests.tsv");
}
