// Training (plan training-hall): a master's `trains MAX` line, the level a click for gold (TRAINING_PRICE x the level),
// the skill points (5 + the new level / 10), the maxima and the current health and mana; the refusals (cap,
// experience, gold, not conscious) and their texts; the Train tile on the shipped trainer, Gedgaudas in Laumkiemis.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/training.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/game_time.h"
#include "../../src/world/talk.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <format>
#include <functional>
#include <iterator>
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
	c.health = healthMax - 3; // hurt: the training rests the party (plan travel-training-heal)
	const int points = c.skillPoints;
	REQUIRE(canTrainLevel(p, 0, 10) == TrainCheck::Ok);
	CHECK(trainLevel(tables(), partyTables(), p, 0, 10) == TrainCheck::Ok);
	CHECK(c.level == 2);
	CHECK(p.gold == 1000 - 50);
	CHECK(c.skillPoints == points + 5);
	CHECK(c.healthMax > healthMax);
	CHECK(c.health == c.healthMax);
	CHECK(
		trainText(p, 0, TrainCheck::Ok) ==
		c.name + " trains to level 2 for 50 gold: 5 skill points, the party is rested"
	);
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

namespace {

// All hurt, weak and with experience for `level`.
Party hurtParty(const std::array<int, PARTY_SIZE>& experienceForLevel, int gold = 100000) {
	Party p = party(0, gold);
	for (size_t i = 0; i < p.members.size(); i++) {
		Character& c = p.members[i];
		c.experience = experienceFor(experienceForLevel[i]);
		c.health = 1;
		c.mana = 0;
		setCondition(c, Condition::Weak, 0.0);
	}
	return p;
}

void checkRested(const Party& p) {
	for (const Character& c : p.members) {
		CAPTURE(c.name);
		CHECK(c.health == c.healthMax);
		CHECK(c.mana == c.manaMax);
		CHECK_FALSE(c.conditions.test(static_cast<size_t>(Condition::Weak)));
	}
}

Talker gedgaudas() {
	const NpcRow* row = tables().npc("gedgaudas");
	REQUIRE(row != nullptr);
	return {row, &shippedTalk().at(row->talk), nullptr};
}

std::optional<TalkOption> tileOf(const Party& p, TalkOption::Kind kind) {
	const std::vector<TalkOption> options = talkOptions(gedgaudas(), p, tables(), partyTables());
	const auto it = std::ranges::find(options, kind, &TalkOption::kind);
	return it == options.end() ? std::nullopt : std::optional(*it);
}

TalkAct takeTile(const TalkOption& o, Party& p, int selected = 0) {
	return act(o, gedgaudas(), p, tables(), partyTables(), selected, {});
}

} // namespace

TEST_CASE("travel-training-heal: a level's days by the level before it") {
	CHECK(trainingDays(1) == 1);
	CHECK(trainingDays(14) == 1);
	CHECK(trainingDays(15) == 2);
	CHECK(trainingDays(29) == 2);
	CHECK(trainingDays(30) == 3);
}

TEST_CASE("travel-training-heal: a level rests the whole party, takes its days; the drains come before the heal") {
	GameState g;
	g.party = hurtParty({2, 1, 1, 1});
	setCondition(g.party.members[1], Condition::Poisoned, g.time.minutes);
	setCondition(g.party.members[2], Condition::Afraid, g.time.minutes);
	drainParty(partyTables(), g);
	const double before = g.time.minutes;
	const TalkAct done = takeTile(*tileOf(g.party, TalkOption::Kind::Train), g.party);
	CHECK(done.minutes == MINUTES_PER_DAY);
	CHECK(done.rests);
	checkRested(g.party);
	passServiceTime(partyTables(), g, done.minutes, done.rests); // as the game does (exploration)
	drainParty(partyTables(), g); // the next frame
	CHECK(g.time.minutes == before + MINUTES_PER_DAY);
	checkRested(g.party);
	CHECK(g.party.members[1].conditions.test(static_cast<size_t>(Condition::Poisoned)));
	CHECK(g.party.members[2].conditions.test(static_cast<size_t>(Condition::Afraid)));
}

TEST_CASE("travel-training-heal: a refused training heals nobody and passes no time") {
	Party p = hurtParty({2, 1, 1, 1}, 40); // gold short
	TalkOption train{TalkOption::Kind::Train, {}, "Train"};
	const TalkAct done = takeTile(train, p);
	CHECK(done.minutes == 0.0);
	CHECK_FALSE(done.rests);
	CHECK(p.members[1].health == 1);
	CHECK(p.members[1].conditions.test(static_cast<size_t>(Condition::Weak)));
}

TEST_CASE("travel-training-heal: Train party: the common level, 5 % off, the longest member's days") {
	Party p = hurtParty({5, 7, 6, 10});
	p.members[2].level = 6; // already past it: gains none
	p.members[2].experience = experienceFor(7);
	const std::optional<PartyTraining> t = partyTraining(p, 10);
	REQUIRE(t);
	CHECK(t->level == 5);
	CHECK(t->price == 3 * 500 * 95 / 100); // three from 1 to 5, each 50 x (1+2+3+4)
	CHECK(t->days == 4); // not 12
	const std::optional<TalkOption> tile = tileOf(p, TalkOption::Kind::TrainParty);
	REQUIRE(tile);
	CHECK(tile->title == "Train party up to level 5 for 1425");
	const std::vector<TalkOption> options = talkOptions(gedgaudas(), p, tables(), partyTables());
	const auto single = std::ranges::find(options, TalkOption::Kind::Train, &TalkOption::kind);
	CHECK(std::next(single)->kind == TalkOption::Kind::TrainParty);
	const int points = p.members[0].skillPoints;
	const TalkAct done = takeTile(*tile, p);
	CHECK(done.message == "The party trains to level 5 for 1425 gold");
	CHECK(done.minutes == 4 * MINUTES_PER_DAY);
	CHECK(done.rests);
	CHECK(p.gold == 100000 - 1425);
	CHECK(p.members[0].level == 5);
	CHECK(p.members[1].level == 5); // experience for more: trains on alone
	CHECK(p.members[2].level == 6);
	CHECK(p.members[3].level == 5);
	CHECK(p.members[0].skillPoints == points + 4 * 5);
	checkRested(p);
}

TEST_CASE("travel-training-heal: Train party: the discount rounds down, the cap, the days across level 15") {
	Party p = hurtParty({2, 2, 2, 2});
	p.members[0].level = 2; // three levels 1 to 2 and one 2 to 3: 250, less 5 %: 237.5
	p.members[0].experience = experienceFor(3);
	p.members[1].experience = p.members[2].experience = p.members[3].experience = experienceFor(3);
	CHECK(partyTraining(p, 3)->price == (100 + 3 * 150) * 95 / 100);
	p.members[1].level = p.members[2].level = p.members[3].level = 2;
	p.members[0].level = 1;
	CHECK(partyTraining(p, 3)->price == (150 + 3 * 100) * 95 / 100); // 427.5 rounded down
	CHECK(partyTraining(p, 3)->price == 427);

	Party high = hurtParty({40, 40, 40, 40});
	CHECK(partyTraining(high, 10)->level == 10); // the hall's cap
	for (Character& c : high.members)
		c.level = 16;
	high.members[0].level = 13;
	const std::optional<PartyTraining> t = partyTraining(high, 17);
	CHECK(t->level == 17);
	CHECK(t->days == 1 + 1 + 2 + 2); // 13, 14, 15, 16
}

TEST_CASE("travel-training-heal: Train party: no tile when one cannot train, greyed 1 gold short, nothing in part") {
	Party p = hurtParty({5, 5, 5, 5});
	CHECK(tileOf(p, TalkOption::Kind::TrainParty));
	for (const auto& spoil : std::vector<std::function<void(Character&)>>{
			 [](Character& c) { c.experience = 0; },
			 [](Character& c) { c.level = 10; },
			 [](Character& c) { setCondition(c, Condition::Dead, 0.0); },
			 [](Character& c) { setCondition(c, Condition::Stoned, 0.0); },
			 [](Character& c) { setCondition(c, Condition::Unconscious, 0.0); },
		 }) {
		Party q = p;
		spoil(q.members[2]);
		CHECK_FALSE(partyTraining(q, 10));
		CHECK_FALSE(tileOf(q, TalkOption::Kind::TrainParty));
	}
	p.gold = partyTraining(p, 10)->price - 1;
	const std::optional<TalkOption> tile = tileOf(p, TalkOption::Kind::TrainParty);
	REQUIRE(tile);
	CHECK_FALSE(tile->enabled);
	CHECK(tile->title.substr(tile->redFrom) == std::to_string(p.gold + 1));
	CHECK_FALSE(trainParty(tables(), partyTables(), p, 10));
	CHECK(takeTile(*tile, p).minutes == 0.0);
	CHECK(p.members[0].level == 1);
	CHECK(p.members[0].health == 1);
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

TEST_CASE("training-hall: Gedgaudas in his tent trains to level 10: his offer, the Train tile") {
	const NpcRow* row = tables().npc("gedgaudas");
	REQUIRE(row != nullptr);
	CHECK(row->building == "training_tent");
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
	CHECK(act1.message == p.members[0].name + " trains to level 2 for 50 gold: 5 skill points, the party is rested");
	CHECK(p.members[0].level == 2);
	// His brother the elder trains no one.
	const NpcRow* elder = tables().npc("vaidotas");
	const Talker vaidotas{elder, &shippedTalk().at(elder->talk), nullptr};
	CHECK(std::ranges::none_of(talkOptions(vaidotas, p, tables(), partyTables()), [](const TalkOption& o) {
		return o.kind == TalkOption::Kind::Train;
	}));
}
