// Training (plan training-hall): a master's `trains MAX` line, the level a click for gold (TRAINING_PRICE x the level),
// the skill points (5 + the new level / 10), the maxima and the current health and mana; the refusals (cap,
// experience, gold, not conscious) and their texts; the Train tile on the shipped trainer, Gedgaudas in Laumkiemis.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/training.h"
#include "../../src/world/talk.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <format>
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

// The default party with gold, its maxima set with the gear, member 0 with experience for `level`.
Party party(std::int64_t experience, int gold = 1000) {
	Party p = defaultParty(partyTables());
	p.gold = gold;
	for (Character& c : p.members) {
		updateMaxima(tables(), partyTables(), c);
		c.health = c.healthMax;
		c.mana = c.manaMax;
	}
	p.members[0].experience = experience;
	return p;
}

std::vector<std::string> parseErrors(const std::string& text) {
	MapErrors e("t.txt");
	(void)parseTalk(text, e);
	return e.all();
}

} // namespace

TEST_CASE("training-hall: the price and the skill points a level") {
	CHECK(trainingPrice(1) == 50);
	CHECK(trainingPrice(9) == 450);
	CHECK(skillPointsAt(2) == 5);
	CHECK(skillPointsAt(9) == 5);
	CHECK(skillPointsAt(10) == 6);
	CHECK(skillPointsAt(25) == 7);
}

TEST_CASE("training-hall: a level for gold: skill points, maxima, health and mana up") {
	Party p = party(experienceFor(2));
	Character& c = p.members[0];
	REQUIRE(c.level == 1);
	const int healthMax = c.healthMax;
	c.health = healthMax - 3; // hurt: it stays 3 below the new maximum
	const int points = c.skillPoints;
	REQUIRE(canTrainLevel(p, 0, 10) == TrainCheck::Ok);
	CHECK(trainLevel(tables(), partyTables(), p, 0, 10) == TrainCheck::Ok);
	CHECK(c.level == 2);
	CHECK(p.gold == 1000 - 50);
	CHECK(c.skillPoints == points + 5);
	CHECK(c.healthMax > healthMax);
	CHECK(c.health == c.healthMax - 3);
	CHECK(trainText(p, 0, TrainCheck::Ok) == c.name + " trains to level 2 for 50 gold: 5 skill points");
	// The next level needs more experience: refused, nothing changes.
	CHECK(trainLevel(tables(), partyTables(), p, 0, 10) == TrainCheck::Experience);
	CHECK(c.level == 2);
	CHECK(p.gold == 950);
	CHECK(
		trainText(p, 0, TrainCheck::Experience) ==
		std::format("{} needs 3000 experience for level 3: has {}", c.name, experienceFor(2))
	);

	// A caster's mana maximum rises too (member 3, the default party's Sorcerer).
	Party q = party(0);
	q.members[3].experience = experienceFor(2);
	const int manaMax = q.members[3].manaMax;
	REQUIRE(manaMax > 0);
	CHECK(trainLevel(tables(), partyTables(), q, 3, 10) == TrainCheck::Ok);
	CHECK(q.members[3].manaMax > manaMax);
	CHECK(q.members[3].mana == q.members[3].manaMax);
}

TEST_CASE("training-hall: the refusals: the master's cap, the gold, not conscious, no one") {
	Party p = party(experienceFor(11), 40);
	Character& c = p.members[0];
	CHECK(canTrainLevel(p, 0, 10) == TrainCheck::Gold);
	CHECK(trainText(p, 0, TrainCheck::Gold) == "Training " + c.name + " to level 2 costs 50 gold: the party has 40");
	p.gold = 100000;
	for (int l = 1; l < 10; l++)
		REQUIRE(trainLevel(tables(), partyTables(), p, 0, 10) == TrainCheck::Ok);
	CHECK(c.level == 10);
	CHECK(canTrainLevel(p, 0, 10) == TrainCheck::Cap);
	CHECK(trainText(p, 0, TrainCheck::Cap) == c.name + " is level 10: no one here trains past it");
	CHECK(canTrainLevel(p, 0, 15) == TrainCheck::Ok); // a higher hall trains on

	c.conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(canTrainLevel(p, 0, 15) == TrainCheck::Unable);
	CHECK(canTrainLevel(p, -1, 15) == TrainCheck::NoOne);
	CHECK(canTrainLevel(p, PARTY_SIZE, 15) == TrainCheck::NoOne);
}

TEST_CASE("training-hall: the talk file's `trains MAX` line and its errors") {
	MapErrors e("t.txt");
	const Talk t = parseTalk("greeting\nHello.\ntrains 10\ntopic a A\nText.\n", e);
	CHECK(e.all().empty());
	CHECK(t.trains == 10);
	CHECK(t.greeting == "Hello."); // the line ends the greeting's block
	CHECK(parseTalk("greeting\nHello.\n", e).trains == 0);
	for (const char* bad : {"trains", "trains ten", "trains 1", "trains 10 12"})
		CHECK(parseErrors(std::string("greeting\nHi.\n") + bad + "\n").size() == 1);
	CHECK(parseErrors("greeting\nHi.\ntrains 10\ntrains 12\n").size() == 1);
}

TEST_CASE("training-hall: Gedgaudas in the elder's house trains to level 10: his offer, the Train tile") {
	const NpcRow* row = tables().npc("gedgaudas");
	REQUIRE(row != nullptr);
	CHECK(row->building == "elder");
	const Talker talker{row, &shippedTalk().at(row->talk), nullptr};
	CHECK(talker.talk->trains == 10);
	Party p = party(experienceFor(2));
	const std::string greeting = talkGreeting(talker, p, partyTables(), 0);
	CHECK(greeting.ends_with("\nI train anyone up to level 10, for 50 gold a level they have."));
	const std::vector<TalkOption> options = talkOptions(talker, p, tables(), partyTables());
	const auto train = std::ranges::find(options, TalkOption::Kind::Train, &TalkOption::kind);
	REQUIRE(train != options.end());
	CHECK(train->title == "Train to level 2 for 50");
	const TalkAct act1 = act(*train, talker, p, tables(), partyTables(), 0, {});
	CHECK(act1.then == TalkAct::Then::Stay);
	CHECK(act1.message == p.members[0].name + " trains to level 2 for 50 gold: 5 skill points");
	CHECK(p.members[0].level == 2);
	// The elder's other people train no one.
	const NpcRow* elder = tables().npc("vaidotas");
	const Talker vaidotas{elder, &shippedTalk().at(elder->talk), nullptr};
	CHECK(std::ranges::none_of(talkOptions(vaidotas, p, tables(), partyTables()), [](const TalkOption& o) {
		return o.kind == TalkOption::Kind::Train;
	}));
}
