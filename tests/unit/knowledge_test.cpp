// Knowledge (plans knowledge, knowledge-per-person): each character's own, from birth by its homeland; the party
// knows what a conscious member knows; learning costs the price once, for one character; its refusals and their texts,
// a teacher's `teaches` line, the tables' cross checks. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/people_row.h"
#include "../../src/world/item_row.h"
#include "../../src/world/talk.h"
#include "../../src/rules/award_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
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

TEST_CASE("knowledge: from birth by homeland, everyone the Olden tongue; the default party and the creation's") {
	const PartyTables& t = shipped();
	const Party party = defaultParty(t);
	CHECK(party.gold == START_GOLD);
	CHECK(START_GOLD == 200);
	// Darius the Fighter (Baltic), Rūta the Herbalist (Baltic), Bruno the Missionary (Germanic), Eglė the Sorcerer.
	const std::vector<std::string> baltic = {"olden", "baltic", "rune_lore"};
	CHECK(party.members[0].homeland == Homeland::Baltic);
	CHECK(party.members[0].awards == baltic);
	// Rūta the Herbalist: foraging from birth by her class (plan foraging-knowledge)
	CHECK(party.members[1].awards == std::vector<std::string>{"olden", "baltic", "rune_lore", "foraging"});
	CHECK(party.members[2].homeland == Homeland::Germanic);
	// Bruno the Missionary: Latin from birth by his class, the clergy's tongue (plan letters-runes)
	CHECK(party.members[2].awards == std::vector<std::string>{"olden", "germanic", "latin", "letters"});
	CHECK(party.members[3].awards == baltic);
	for (int m = 0; m < PARTY_SIZE; m++)
		CHECK(has(t, party, m, "olden")); // on its own Awards page
	CHECK_FALSE(has(t, party, 2, "baltic"));

	PartyCreation c = startCreation(t);
	c.member = 1;
	stepClass(t, c, 2); // Rūta the Herbalist to a Hunter: Slavic, the Slavic tongue only
	REQUIRE(c.choices[1].classId == "hunter");
	const std::optional<Party> made = acceptCreation(t, c);
	REQUIRE(made.has_value());
	CHECK(made->gold == START_GOLD);
	CHECK(made->members[1].homeland == Homeland::Slavic);
	CHECK(made->members[1].awards == std::vector<std::string>{"olden", "slavic"}); // no herbalist: no foraging
	CHECK(knows(*made, "letters")); // Bruno
	CHECK_FALSE(knows(*made, "cartography"));
	CHECK_FALSE(knows(*made, "foraging"));
	CHECK(knows(defaultParty(t), "foraging"));
}

TEST_CASE("knowledge: by class from birth (plan foraging-knowledge): a herbalist knows foraging, promoted too") {
	const PartyTables& t = shipped();
	const KnowledgeRow* foraging = t.knowledgeRow("foraging");
	REQUIRE(foraging != nullptr);
	CHECK(foraging->startClasses == std::vector<std::string>{"herbalist"});
	CHECK(foraging->start == std::array{false, false, false});
	CreationChoice choice = t.defaultParty[1]; // Rūta
	REQUIRE(choice.classId == "herbalist");
	CHECK(std::ranges::contains(createCharacter(t, choice).awards, "foraging"));
	choice.classId = "herbalist_alchemist"; // a promoted row reads its tier 1 class
	CHECK(std::ranges::contains(createCharacter(t, choice).awards, "foraging"));
	for (const CreationChoice& other : {t.defaultParty[0], t.defaultParty[2], t.defaultParty[3]})
		CHECK_FALSE(std::ranges::contains(createCharacter(t, other).awards, "foraging"));
}

TEST_CASE("knowledge: the party knows what a conscious member knows") {
	const PartyTables& t = shipped();
	Party party = defaultParty(t);
	CHECK(knows(party.members[2], "letters"));
	CHECK_FALSE(knows(party.members[0], "letters"));
	CHECK(knows(party, "letters"));
	for (const Condition out : {Condition::Unconscious, Condition::Dead, Condition::Stoned, Condition::Paralysed}) {
		Character& bruno = party.members[2];
		bruno.conditions.reset();
		bruno.conditions.set(static_cast<size_t>(out));
		CHECK_FALSE(conscious(bruno));
		CHECK_FALSE(knows(party, "letters")); // the only reader is out
		CHECK(knows(bruno, "letters")); // still his
	}
	party.members[2].conditions.reset();
	party.members[2].conditions.set(static_cast<size_t>(Condition::Afraid)); // awake
	CHECK(knows(party, "letters"));
	party.members[0].conditions.set(static_cast<size_t>(Condition::Dead));
	CHECK(knows(party, "baltic")); // Rūta and Eglė still speak it
}

TEST_CASE("knowledge: learning costs the price once, for one character; refused when known, short of gold or none") {
	const PartyTables& t = shipped();
	Party party = defaultParty(t);
	const int price = 120; // the base of lesson_prices.tsv: reputation 0, no Merchant (plan lesson-prices)
	party.gold = price - 1;
	CHECK(learn(t, party, 3, "cartography") == LearnCheck::Gold);
	CHECK(party.gold == price - 1);
	CHECK_FALSE(knows(party, "cartography"));
	CHECK(
		learnText(t, party, 3, "cartography", LearnCheck::Gold) ==
		std::format("Cartography costs {} gold: the party has {}", price, price - 1)
	);

	party.gold = price + 20;
	CHECK(canLearn(t, party, 3, "cartography") == LearnCheck::Ok);
	CHECK(learn(t, party, 3, "cartography") == LearnCheck::Ok);
	CHECK(party.gold == 20);
	CHECK(knows(party, "cartography"));
	CHECK(has(t, party, 3, "cartography")); // Eglė's alone
	for (int m = 0; m < 3; m++)
		CHECK_FALSE(has(t, party, m, "cartography"));
	CHECK(
		learnText(t, party, 3, "cartography", LearnCheck::Ok) ==
		std::format("Eglė learns Cartography for {} gold", price)
	);

	party.gold = 10'000;
	CHECK(learn(t, party, 3, "cartography") == LearnCheck::Known); // a second lesson: refused, nothing paid
	CHECK(party.gold == 10'000);
	CHECK(learnText(t, party, 3, "cartography", LearnCheck::Known) == "Eglė knows Cartography already");
	CHECK(learn(t, party, 0, "cartography") == LearnCheck::Ok); // another character pays again
	CHECK(party.gold == 10'000 - price);
	CHECK(learn(t, party, 2, "germanic") == LearnCheck::Known); // Bruno's from birth
	CHECK(learn(t, party, 0, "germanic") == LearnCheck::Ok);
	CHECK(learn(t, party, 0, "quest_bat_cave") == LearnCheck::NotKnowledge); // an award, not a knowledge
	CHECK(learn(t, party, 0, "no_such") == LearnCheck::NotKnowledge);
	CHECK(learn(t, party, 4, "latin") == LearnCheck::NotKnowledge); // no such character

	// Not conscious (plan talk-tile-icons): no lesson, nothing paid, whatever it knows.
	party.members[0].conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(learn(t, party, 0, "latin") == LearnCheck::Unable);
	CHECK(learn(t, party, 0, "germanic") == LearnCheck::Unable);
	CHECK(party.gold == 10'000 - price - 300);
	CHECK(learnText(t, party, 0, "latin", LearnCheck::Unable) == "Darius cannot learn now");
	CHECK(learnText(t, party, 0, "guild_fire", LearnCheck::Unable) == "Darius cannot join now");
}

TEST_CASE("knowledge: the shipped table, a row per knowledge award; its kinds (plan lesson-prices)") {
	const PartyTables& t = shipped();
	for (const char* tongue : {"baltic", "slavic", "germanic", "latin"})
		CHECK(t.knowledgeRow(tongue)->kind == LessonKind::Language);
	for (const char* known : {"letters", "rune_lore", "cartography", "calendar", "foraging"})
		CHECK(t.knowledgeRow(known)->kind == LessonKind::Knowledge);
	CHECK_FALSE(t.knowledgeRow("olden")->kind.has_value()); // never taught
	Party unborn = defaultParty(t);
	std::erase(unborn.members[0].awards, "olden");
	CHECK(canLearn(t, unborn, 0, "olden") == LearnCheck::NotKnowledge);
	for (const AwardRow& a : t.awards)
		if (a.kind == AwardKind::Knowledge)
			CHECK(t.knowledgeRow(a.id) != nullptr);
	CHECK(learnTitle(t, defaultParty(t), 0, "cartography", LearnCheck::Ok) == "Learn Cartography for 120");
}

TEST_CASE("knowledge: a table row's errors") {
	MapErrors errors("knowledge.tsv");
	const std::vector<KnowledgeRow> rows = parseKnowledge(
		"id\tkind\tstart\nolden\t\tall\nrunes\tknowledge\tbaltic slavic\nlatin\tlanguage\t\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 3);
	CHECK(rows[0].start == std::array{true, true, true});
	CHECK(rows[1].start == std::array{true, false, true});
	CHECK(rows[2].start == std::array{false, false, false});
	CHECK_FALSE(rows[0].kind.has_value());
	CHECK(rows[1].kind == LessonKind::Knowledge);
	CHECK(rows[2].kind == LessonKind::Language);
	MapErrors bad("knowledge.tsv");
	const std::vector<KnowledgeRow> classes = parseKnowledge(
		"id\tkind\tstart\nlatin\tskill\t\nlatin\tlanguage\t\nlatin\tlanguage\t\ngreek\tlanguage\tgreeks slavic\n",
		bad
	);
	CHECK(bad.all().size() == 2); // a new skill is no knowledge; latin again (the third row)
	REQUIRE(classes.size() == 2);
	CHECK(classes[1].startClasses == std::vector<std::string>{"greeks"}); // not a homeland: a class, checked on load
	CHECK(classes[1].start == std::array{false, false, true});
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
	unknown.clear();
	const Talk olden = parseTalk("greeting\nHi.\nteaches olden\n", errors); // plan lesson-prices: no kind, no price
	checkTeachers(shipped(), {{"ona", olden}}, "talk", unknown);
	REQUIRE(unknown.size() == 1);
	CHECK(unknown[0] == "talk/ona.txt:3: teaches: no kind, so never taught: 'olden' in knowledge.tsv");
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

// Plan magic-guilds: a guild's membership is a knowledge row with a guild award: joined for its price by the selected
// character, never from birth; its own words; the elder sells the Guild of Fire's, the weaver the Guild of Air's.
TEST_CASE("magic guilds: joined as a knowledge is learned, in its own words; the elder and the weaver sell them") {
	const PartyTables& t = shipped();
	for (const char* id : {"guild_fire", "guild_air"}) {
		CAPTURE(id);
		REQUIRE(t.knowledgeRow(id) != nullptr);
		CHECK(t.knowledgeRow(id)->kind == LessonKind::Membership);
		REQUIRE(t.award(id) != nullptr);
		CHECK(t.award(id)->kind == AwardKind::Guild);
	}
	Party party = defaultParty(t);
	CHECK_FALSE(knows(party, "guild_fire")); // no one is born a member
	CHECK(learnTitle(t, party, 0, "guild_fire", LearnCheck::Ok) == "Join the Guild of Fire for 60");
	CHECK(learnOffer(t, party, 0, "guild_fire") == "I can make you a member of the Guild of Fire for 60 gold.");
	party.gold = 70;
	REQUIRE(learn(t, party, 3, "guild_fire") == LearnCheck::Ok);
	CHECK(party.gold == 10);
	CHECK(learnText(t, party, 3, "guild_fire", LearnCheck::Ok) == "Eglė joins the Guild of Fire for 60 gold");
	CHECK(learn(t, party, 3, "guild_fire") == LearnCheck::Known);
	CHECK(learnText(t, party, 3, "guild_fire", LearnCheck::Known) == "Eglė is a member of the Guild of Fire already");
	CHECK(learn(t, party, 0, "guild_fire") == LearnCheck::Gold);
	CHECK(awardsOf(t, party, 3).back()->kind == AwardKind::Guild);

	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::map<std::string, Talk> all = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
	CHECK(errors.empty());
	CHECK(std::ranges::contains(all.at("vaidotas").teaches, "guild_fire", &Teaching::id));
	CHECK(std::ranges::contains(all.at("butvile").teaches, "guild_air", &Teaching::id));
	CHECK(all.at("ugne").teaches.empty()); // never at the guild itself
	CHECK_FALSE(std::ranges::contains(all.at("audrius").teaches, "guild_air", &Teaching::id));
	// The wind reader teaches the signs (plan letters-runes), the monk the letters and Latin.
	CHECK(std::ranges::contains(all.at("audrius").teaches, "rune_lore", &Teaching::id));
	CHECK(std::ranges::contains(all.at("anselm").teaches, "letters", &Teaching::id));
	CHECK(std::ranges::contains(all.at("anselm").teaches, "latin", &Teaching::id));
	// Plan languages: a party without a Balt has him alone to learn Baltic from; his Olden tongue everybody knows.
	CHECK(std::ranges::contains(all.at("anselm").teaches, "baltic", &Teaching::id));
}

TEST_CASE("tongues (plan languages): talk while a conscious member speaks one of the person's; the refusal's words") {
	const PartyTables& t = shipped();
	Party party = defaultParty(t); // Darius, Rūta and Eglė Baltic; Bruno Germanic
	NpcRow villager; // speaks: Baltic by default
	CHECK(villager.speaks == std::vector<std::string>{"baltic"});
	CHECK(understands(party, villager));
	NpcRow knight;
	knight.speaks = {"germanic"};
	CHECK(understands(party, knight)); // Bruno
	party.members[2].conditions.set(static_cast<size_t>(Condition::Unconscious)); // Bruno: no one speaks it now
	REQUIRE_FALSE(conscious(party.members[2]));
	CHECK_FALSE(understands(party, knight));
	NpcRow prince;
	prince.speaks = {"slavic"};
	CHECK_FALSE(understands(party, prince));
	CHECK(notUnderstood(t, prince) == "You don't understand Slavic.");
	CHECK(notUnderstood(t, villager) == "You don't understand Baltic.");
	NpcRow monk;
	monk.speaks = {"latin", "olden"};
	CHECK(notUnderstood(t, monk) == "You don't understand Latin.");
	CHECK(understands(party, monk)); // the Olden tongue: every member's

	// A party without a Balt learns Baltic from the missionary, then understands the villagers.
	for (Character& c : party.members)
		std::erase(c.awards, "baltic");
	CHECK_FALSE(understands(party, villager));
	party.gold = 300;
	REQUIRE(learn(t, party, 0, "baltic") == LearnCheck::Ok);
	CHECK(learnText(t, party, 0, "baltic", LearnCheck::Ok) == "Darius learns the Baltic tongue for 300 gold");
	CHECK(understands(party, villager));
}

TEST_CASE("tongues: every person's `speaks` names a knowledge row; the shipped ones pass") {
	const PartyTables& pt = shipped();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	checkTongues(pt, *tables, "t", errors);
	CHECK(errors.empty());
	const NpcRow* anselm = tables->npc("anselm"); // the path teacher on the river road
	REQUIRE(anselm != nullptr);
	CHECK(anselm->speaks == std::vector<std::string>{"olden", "baltic", "germanic", "latin"}); // a monk (letters-runes)
	Tables bad = *tables;
	bad.npcs[0].speaks = {"elvish"};
	checkTongues(pt, bad, "t", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].starts_with("t/npcs.tsv:"));
	CHECK(errors[0].ends_with("speaks: no knowledge 'elvish' in knowledge.tsv"));
	// A book's tongue too (plan letters-runes).
	errors.clear();
	Tables badBook = *tables;
	std::ranges::find(badBook.items, "prayer_book", &ItemRow::id)->tongue = "elvish";
	checkTongues(pt, badBook, "t", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].starts_with("t/items/books.tsv:"));
	CHECK(errors[0].ends_with("tongue: no knowledge 'elvish' in knowledge.tsv"));
}

TEST_CASE("tongues: a teacher's tile and offer name a tongue short (plan languages)") {
	const PartyTables& t = shipped();
	const Party party = defaultParty(t); // Bruno (2) Germanic from birth
	CHECK(learnTitle(t, party, 0, "germanic", LearnCheck::Ok) == "Learn Germanic for 300");
	CHECK(learnTitle(t, party, 2, "germanic", LearnCheck::Known) == "Bruno knows Germanic");
	CHECK(learnOffer(t, party, 0, "baltic") == "I can teach you the Baltic tongue for 300 gold.");
	CHECK(learnOffer(t, party, 0, "cartography") == "I can teach you Cartography for 120 gold.");
}
