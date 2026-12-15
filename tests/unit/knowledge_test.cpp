// Knowledge (plan knowledge): a new party starts with Baltic, learning costs the price once and is the party's, its
// refusals and their texts, a teacher's `teaches` line, the tables' cross checks. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <format>
#include <map>
#include <string>
#include <vector>

namespace {

const PartyTables& shipped() {
	static const PartyTables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> loaded = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

} // namespace

TEST_CASE("knowledge: a new party knows Baltic, the default one and the creation screen's") {
	const PartyTables& t = shipped();
	CHECK(defaultParty(t).knowledge == std::vector<std::string>{"baltic"});
	PartyCreation c = startCreation(t);
	const std::optional<Party> made = acceptCreation(t, c);
	REQUIRE(made.has_value());
	CHECK(knows(*made, "baltic"));
	CHECK_FALSE(knows(*made, "cartography"));
	for (int m = 0; m < PARTY_SIZE; m++)
		CHECK(has(t, *made, m, "baltic")); // on every character's Awards page
}

TEST_CASE("knowledge: learning costs the price once, the party's; refused when known, short of gold or no knowledge") {
	const PartyTables& t = shipped();
	Party party = defaultParty(t);
	const int price = t.knowledgeRow("cartography")->price;
	party.gold = price - 1;
	CHECK(learn(t, party, "cartography") == LearnCheck::Gold);
	CHECK(party.gold == price - 1);
	CHECK_FALSE(knows(party, "cartography"));
	CHECK(
		learnText(t, party, "cartography", LearnCheck::Gold) ==
		std::format("Cartography costs {} gold: the party has {}", price, price - 1)
	);

	party.gold = price + 20;
	CHECK(canLearn(t, party, "cartography") == LearnCheck::Ok);
	CHECK(learn(t, party, "cartography") == LearnCheck::Ok);
	CHECK(party.gold == 20);
	CHECK(knows(party, "cartography"));
	for (int m = 0; m < PARTY_SIZE; m++)
		CHECK(has(t, party, m, "cartography"));
	CHECK(
		learnText(t, party, "cartography", LearnCheck::Ok) ==
		std::format("The party learns Cartography for {} gold", price)
	);

	party.gold = 10'000;
	CHECK(learn(t, party, "cartography") == LearnCheck::Known); // a second lesson: refused, nothing paid
	CHECK(party.gold == 10'000);
	CHECK(learnText(t, party, "cartography", LearnCheck::Known) == "The party knows Cartography already");
	CHECK(learn(t, party, "baltic") == LearnCheck::Known);
	CHECK(learn(t, party, "quest_bat_cave") == LearnCheck::NotKnowledge); // an award, not a knowledge
	CHECK(learn(t, party, "no_such") == LearnCheck::NotKnowledge);
	CHECK(party.gold == 10'000);
}

TEST_CASE("knowledge: the shipped table, a row per knowledge award; letters and cartography dearer than a tongue") {
	const PartyTables& t = shipped();
	for (const AwardRow& a : t.awards)
		if (a.kind == AwardKind::Knowledge)
			CHECK(t.knowledgeRow(a.id) != nullptr);
	for (const char* tongue : {"slavic", "germanic", "latin"})
		for (const char* dear : {"letters", "cartography"})
			CHECK(t.knowledgeRow(tongue)->price < t.knowledgeRow(dear)->price);
	CHECK(learnTitle(t, "cartography") == "Learn Cartography");
	CHECK(
		learnOffer(t, "cartography") ==
		std::format("I can teach you Cartography for {} gold.", t.knowledgeRow("cartography")->price)
	);
}

TEST_CASE("knowledge: a table row's errors") {
	MapErrors errors("knowledge.tsv");
	const std::vector<KnowledgeRow> rows = parseKnowledge("id\tprice\tstart\nbaltic\t0\tyes\nlatin\t250\t\n", errors);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].start);
	CHECK_FALSE(rows[1].start);
	CHECK(rows[1].price == 250);
	MapErrors bad("knowledge.tsv");
	parseKnowledge("id\tprice\nlatin\t-5\nlatin\t10\nlatin\t20\n", bad);
	CHECK(bad.all().size() == 2); // a price below 0; latin again (the third row)
}

TEST_CASE("knowledge: a teacher's `teaches ID` line; an unknown knowledge or a bad line is an error") {
	MapErrors errors("t.txt");
	const Talk talk = parseTalk("greeting\nHello.\n\nteaches cartography\ntopic a A\nText.\n", errors);
	CHECK(errors.all().empty());
	REQUIRE(talk.teaches.size() == 1);
	CHECK(talk.teaches[0].id == "cartography");
	CHECK(talk.teaches[0].line == 4);
	CHECK(talk.greeting == "Hello.");
	CHECK(talk.topics.size() == 1);

	MapErrors bad("t.txt");
	parseTalk("greeting\nHi.\nteaches\nteaches latin\nteaches latin\n", bad);
	CHECK(bad.all().size() == 2); // no id; latin again

	std::vector<std::string> unknown;
	const std::map<std::string, Talk> all = {
		{"ona", parseTalk("greeting\nHi.\nteaches sorcery\n", errors)},
	};
	checkTeachers(shipped(), all, "talk", unknown);
	REQUIRE(unknown.size() == 1);
	CHECK(unknown[0] == "talk/ona.txt:3: teaches: no knowledge 'sorcery' in knowledge.tsv");
}

TEST_CASE("knowledge: the shipped teachers name known knowledge; Eitvilas teaches cartography") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::map<std::string, Talk> all = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
	checkTeachers(shipped(), all, TALK_DIR, errors);
	CHECK(errors.empty());
	REQUIRE(all.contains("eitvilas"));
	CHECK(std::ranges::contains(all.at("eitvilas").teaches, "cartography", &Teaching::id));
}
