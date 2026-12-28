// The second promotions' quests (plan promotion-quests): a goal in pieces (its errors, what the party must hold, one by
// one and at once, the shares of the experience, the log), the promotion of the members of the class with their health
// and mana counted back, the honorary award of a party without one. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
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

const QuestRow& quest(const char* id) { return *partyTables().quest(id); }

Party emptyParty() {
	Party party = defaultParty(partyTables()); // fighter, herbalist, missionary, sorcerer
	for (Character& c : party.members) {
		c.inventory = {};
		c.experience = 0;
		c.skills[static_cast<size_t>(Skill::Learning)] = {};
	}
	return party;
}

void give(Party& party, const std::string& id, int n = 1) {
	for (int i = 0; i < n; i++) {
		bool put = false;
		for (int m = 0; m < PARTY_SIZE && !put; m++)
			put = putInGrids(tables(), party, m, *tables().item(id), {}) >= 0;
		REQUIRE(put);
	}
}

QuestTalk talk(Party& party, const char* id) {
	return talkQuest(tables(), partyTables(), party, 0, quest(id), [](const ItemRow&) { return ItemCells{}; });
}

std::vector<std::string> errorsOf(const std::string& goal, const std::string& experience, const std::string& part) {
	MapErrors errors("q");
	parseQuests(
		"id\tgiver\ttitle\taward\tgoal\tgold\texperience\titem\toffer\twaiting\tdone\tlog\tpart\n"
		"q\tzieda\tT\tquest_herb_woman\t" +
			goal + "\t1\t" + experience + "\t\to\tw\td\tl\t" + part + "\n",
		errors
	);
	return errors.all();
}

// One of each result of alchemy.tsv's rank (none: the basic colours' first reagent).
std::vector<std::string> mixes(Rank rank) {
	std::vector<std::string> out;
	for (const AlchemyRow& m : tables().alchemy)
		if (m.rank == rank && !std::ranges::contains(out, m.result))
			out.push_back(m.result);
	return out;
}

} // namespace

TEST_CASE("promotion-quests: a goal in pieces, and its errors") {
	CHECK(errorsOf("pieces a rock 1 | b colours 5 | c mixes expert all | d later", "400", "p").empty());
	CHECK(errorsOf("pieces a rock 1 | b later", "401", "p").size() == 1); // no even shares
	CHECK(errorsOf("pieces a rock 1 | b later", "400", "").size() == 1); // nothing to say for a piece
	for (const char* bad :
		 {"pieces",
		  "pieces a",
		  "pieces a rock",
		  "pieces a rock 0",
		  "pieces a later |",
		  "pieces a later | a later",
		  "pieces a colours x",
		  "pieces a mixes clever 2",
		  "pieces a mixes normal 0"}) {
		CAPTURE(bad);
		CHECK_FALSE(errorsOf(bad, "400", "p").empty());
	}
}

TEST_CASE("promotion-quests: the proofs one by one, a quarter each, those not in the game missing") {
	Party party = emptyParty();
	const QuestRow& q = quest("four_proofs");
	CHECK(talk(party, "four_proofs").said == q.offer);
	CHECK(questLogLine(party, q) == q.log + " (0 of 4)");
	QuestTalk said = talk(party, "four_proofs");
	CHECK(said.said == q.waiting);
	CHECK(said.message == "Missing: fire, air, water, earth.");

	give(party, "proof_of_fire");
	said = talk(party, "four_proofs");
	CHECK(said.said == q.part);
	CHECK(said.message == "2000 experience each. Brought: fire. Missing: air, water, earth.");
	CHECK(countInGrids(party, "proof_of_fire") == 0);
	CHECK(questStep(party, q) == QuestStep::Waiting);
	CHECK(questLogLine(party, q) == q.log + " (1 of 4)");
	for (const Character& c : party.members)
		CHECK(c.experience == 2000);

	give(party, "proof_of_fire"); // a second one pays nothing
	CHECK(talk(party, "four_proofs").said == q.waiting);
	CHECK(countInGrids(party, "proof_of_fire") == 1);
	CHECK(party.members[0].experience == 2000);
	CHECK(party.members[3].classId == "sorcerer");
}

TEST_CASE("proofs-giver: an old save's quest, the fire piece paid, goes on with Girstautas; Tarvydas has none") {
	const auto offers = [](const Party& party, const char* npc) {
		return std::ranges::contains(questsOf(partyTables(), party, npc), "four_proofs", &QuestRow::id);
	};
	CHECK(offers(emptyParty(), "girstautas"));
	CHECK(questsOf(partyTables(), emptyParty(), "tarvydas").empty());

	std::string text; // saved while Tarvydas was the giver
	REQUIRE(readWholeFile("tests/saves/v1-plots.sav", text));
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const auto back = readSave(text, {tables(), partyTables(), MEDIA_DIR}, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	Party& party = back->party;
	CHECK(offers(party, "girstautas"));
	CHECK(questsOf(partyTables(), party, "tarvydas").empty());
	const QuestRow& q = quest("four_proofs");
	CHECK(questLogLine(party, q) == q.log + " (1 of 4)");
	const auto before = party.members[0].experience;
	give(party, "proof_of_fire"); // paid already: not taken again
	const QuestTalk said = talk(party, "four_proofs");
	CHECK(said.said == q.waiting);
	CHECK(said.message == "Brought: fire. Missing: air, water, earth.");
	CHECK(countInGrids(party, "proof_of_fire") == 1);
	CHECK(party.members[0].experience == before);
}

TEST_CASE("promotion-quests: the Herbalist's lots, each whole; with the master's the promotion") {
	Party party = emptyParty();
	const QuestRow& q = quest("spirit_alchemy");
	talk(party, "spirit_alchemy");
	for (const char* r : {"bilberry", "lingonberry", "wormwood", "snowdrop"})
		give(party, r);
	give(party, "linden_blossom"); // the bilberry's colour again
	CHECK(talk(party, "spirit_alchemy").said == q.waiting);
	CHECK(countInGrids(party, "bilberry") == 1); // a lot not whole stays
	give(party, "nightshade");
	const std::vector<std::string> normal = mixes(Rank::Normal), expert = mixes(Rank::Expert);
	REQUIRE(normal.size() > 5);
	for (size_t i = 0; i < 5; i++)
		give(party, normal[i]);
	QuestTalk said = talk(party, "spirit_alchemy"); // two lots at once
	CHECK(said.message.starts_with("4000 experience each. Brought: reagents, normal potions."));
	CHECK(countInGrids(party, "bilberry") + countInGrids(party, "linden_blossom") == 1); // one a colour taken
	CHECK(countInGrids(party, normal[0]) == 0);

	for (size_t i = 1; i < expert.size(); i++)
		give(party, expert[i]);
	CHECK(talk(party, "spirit_alchemy").said == q.waiting);
	give(party, expert[0]);
	CHECK(talk(party, "spirit_alchemy").said == q.part);
	CHECK(party.members[1].experience == 6000);
	CHECK(questStep(party, q) == QuestStep::Waiting);
	CHECK(party.members[1].classId == "herbalist");
	const int gold = party.gold;
	give(party, "potion_attack"); // plan alchemy-master; two of one are not two different
	give(party, "potion_attack");
	CHECK(talk(party, "spirit_alchemy").said == q.waiting);
	give(party, "potion_armour");
	CHECK(talk(party, "spirit_alchemy").said == q.done);
	CHECK(party.gold == gold + 500);
	CHECK(party.members[1].experience == 8000);
	CHECK(party.members[1].classId == "herbalist_alchemist");
	CHECK(countInGrids(party, "potion_attack") == 1);
	CHECK(countInGrids(party, "potion_armour") == 0);
}

TEST_CASE("promotion-quests: the last piece does the quest: its share, the gold, the award, the promotion") {
	Party party = emptyParty();
	party.gold = 0;
	QuestRow q = quest("four_proofs");
	q.gold = 70;
	for (size_t i = 1; i < q.goal.pieces.size(); i++) { // as if the three others were in the game
		q.goal.pieces[i].kind = QuestPiece::Kind::Items;
		q.goal.pieces[i].items = {{i == 1 ? "lingonberry" : i == 2 ? "bilberry" : "wormwood", 1}};
	}
	const auto ask = [&] {
		return talkQuest(tables(), partyTables(), party, 0, q, [](const ItemRow&) { return ItemCells{}; });
	};
	ask();
	for (const char* id : {"lingonberry", "bilberry", "wormwood"})
		give(party, id);
	CHECK(ask().said == q.part);
	CHECK(party.gold == 0);
	give(party, "proof_of_fire");
	const QuestTalk said = ask();
	CHECK(said.said == q.done);
	CHECK(said.message.contains(
		"Promoted to " + partyTables().classRow("sorcerer_elementalist")->name + ": " + party.members[3].name
	));
	CHECK(questStep(party, q) == QuestStep::Done);
	CHECK(party.gold == 70);
	CHECK(party.members[0].experience == 8000);
	CHECK(party.members[3].classId == "sorcerer_elementalist");
	CHECK(has(partyTables(), party, 3, "promotion_sorcerer_elementalist"));
	CHECK_FALSE(has(partyTables(), party, 0, "promotion_sorcerer_elementalist"));
	CHECK(has(partyTables(), party, 0, "quest_four_proofs"));
	CHECK(reputation(party, "duke") == 1); // plan village-horde: the old gods' temple in the duke's city
	CHECK(reputation(party, "baltic") == 2);
}

TEST_CASE(
	"promotion-quests: every member of the class at once, health and mana counted back, the others as they were"
) {
	Party party = emptyParty();
	Character& second = party.members[2];
	second.classId = "fighter";
	const Character darius = party.members[0], egle = party.members[3];
	party.members[0].health = darius.healthMax - 5;
	const ClassRow& champion = *partyTables().classRow("fighter_champion");
	CHECK(
		promoteParty(partyTables(), party, champion) ==
		"Promoted to " + champion.name + ": " + darius.name + ", " + second.name
	);
	const Character& c = party.members[0];
	CHECK(c.classId == "fighter_champion");
	CHECK(second.classId == "fighter_champion");
	CHECK(c.healthMax > darius.healthMax);
	CHECK(c.health == c.healthMax - 5); // the wound stays, the rest grows with the maximum
	CHECK(c.level == darius.level);
	CHECK(has(partyTables(), party, 0, "promotion_fighter_champion"));
	CHECK(has(partyTables(), party, 2, "promotion_fighter_champion"));
	CHECK(party.members[3].classId == egle.classId);
	CHECK(party.members[3].healthMax == egle.healthMax);
	CHECK_FALSE(has(partyTables(), party, 3, "promotion_fighter_champion"));

	CHECK(promoteParty(partyTables(), party, champion).empty()); // not twice
	CHECK(party.members[0].healthMax == c.healthMax);
	CHECK_FALSE(has(partyTables(), party, 0, "honorary_fighter_champion"));
}

TEST_CASE("promotion-quests: a party without the class gets the honorary award") {
	Party party = emptyParty(); // no hunter in it
	const ClassRow& tracker = *partyTables().classRow("hunter_tracker");
	CHECK(promoteParty(partyTables(), party, tracker) == "The party is now Honorary " + tracker.name);
	for (int m = 0; m < PARTY_SIZE; m++)
		CHECK(has(partyTables(), party, m, "honorary_hunter_tracker"));
	CHECK(party.members[0].classId == "fighter");
}

TEST_CASE("promotion-quests: the bravery and the bear by their kills, met before they are given too") {
	Party party = emptyParty();
	const auto all = [](const std::vector<std::string>& ids, const std::string&) {
		return ids.empty() || ids == std::vector<std::string>{"bear_old"};
	};
	CHECK(markKills(partyTables(), party, "bog-cave", all).size() == 1);
	CHECK(markKills(partyTables(), party, "belozersk", all).size() == 1);
	talk(party, "proof_bravery");
	CHECK(questStep(party, quest("proof_bravery")) == QuestStep::Ready);
	CHECK(talk(party, "proof_bravery").said == quest("proof_bravery").done);
	CHECK(party.members[0].classId == "fighter_champion");
	talk(party, "old_bear");
	talk(party, "old_bear");
	CHECK(has(partyTables(), party, 1, "honorary_hunter_tracker"));
}

TEST_CASE("promotion-quests: the bell found before the quest is taken when asked; no promotion yet") {
	Party party = emptyParty();
	give(party, "broken_bell");
	talk(party, "broken_bell");
	const QuestTalk said = talk(party, "broken_bell");
	CHECK(said.said == quest("broken_bell").done);
	CHECK(countInGrids(party, "broken_bell") == 0);
	CHECK(party.members[0].experience == 2000);
	CHECK(party.members[2].classId == "missionary"); // the church is a later stage (plan fort-church)
}
