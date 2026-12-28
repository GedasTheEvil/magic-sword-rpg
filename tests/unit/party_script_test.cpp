// What a script's setup lines make of the party, read alike by the game and bin/fightsim (plan fight-sim), and the
// skill points a party's skills cost against what its level gives.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_script.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/training.h"
#include "../../src/world/tables.h"
#include <string>
#include <utility>
#include <vector>

namespace {

struct Made {
	Party before, party; // the classes set; all of it
	std::vector<std::string> errors;
};

Made make(const std::string& text) {
	Made out;
	const Tables tables = *loadTables(TABLES_DIR, out.errors);
	const PartyTables partyTables = *loadPartyTables(TABLES_DIR, out.errors);
	const script::Script read = *script::parse(text, out.errors);
	const std::string path = "x.txt";
	const PartyScript lines(read, path, out.errors);
	out.party = defaultParty(partyTables);
	lines.changeClasses(partyTables, out.party);
	out.before = out.party;
	lines.giveSkills(partyTables, out.party);
	lines.giveItems(tables, out.party);
	lines.grantAwards(tables, partyTables, {}, out.party);
	return out;
}

SkillLevel skillOf(const Character& c, Skill s) { return c.skills[std::to_underlying(s)]; }

} // namespace

TEST_CASE("Party script: class, skill, wear, quick and gold lines") {
	const Made m = make(
		"class 1 fighter 4\nskill 1 sword normal 3\nskill 4 fire expert\nwear 1 sword\nquick 4 fire_bolt\n"
		"gold 7\nwait 1\n"
	);
	CHECK(m.errors.empty());
	CHECK(m.party.members[0].level == 4);
	CHECK(skillOf(m.party.members[0], Skill::Sword).level == 3);
	CHECK(skillOf(m.party.members[3], Skill::Fire).rank == Rank::Expert);
	CHECK(m.party.members[0].doll[std::to_underlying(Slot::MainHand)].id == "sword");
	CHECK(m.party.members[3].quickSpell == "fire_bolt");
	CHECK(m.party.gold == 7);
}

TEST_CASE("Party script: a wrong line is named with its script and number") {
	const Made m = make("gold 1\nskill 1 juggling normal\nwear 1 no_such_thing\nwait 1\n");
	REQUIRE(m.errors.size() == 2);
	CHECK(m.errors[0] == "x.txt line 2: skill 1 juggling normal: no such skill, rank or level");
	CHECK(m.errors[1].starts_with("x.txt line 3: wear 1 no_such_thing: "));
}

TEST_CASE("Skill points: what a level gives, what the skills cost; a new skill's first level is a teacher's") {
	CHECK(skillPointsBy(1) == 0);
	CHECK(skillPointsBy(4) == 15);
	CHECK(skillPointsBy(10) == 46); // 8 x 5 and level 10's 6
	const Made m = make("skill 1 sword normal 4\nskill 1 merchant normal 1\nwait 1\n");
	CHECK(skillPointsBetween(m.before.members[0], m.party.members[0]) == 2 + 3 + 4);
	CHECK(skillPointsBetween(m.before.members[1], m.party.members[1]) == 0);
}
