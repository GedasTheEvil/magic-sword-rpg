// The portraits' expressions (plan portraits): the worst condition's face, the short hurt face after a loss of health,
// the pictures' paths, the default party's portraits.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/portrait.h"
#include <string>
#include <vector>

TEST_CASE("portraits: the worst condition picks the face") {
	CHECK(conditionExpression(Condition::Good) == Expression::Neutral);
	CHECK(conditionExpression(Condition::Cursed) == Expression::Neutral);
	CHECK(conditionExpression(Condition::Poisoned) == Expression::Sick);
	CHECK(conditionExpression(Condition::Diseased) == Expression::Sick);
	CHECK(conditionExpression(Condition::Weak) == Expression::Sick);
	CHECK(conditionExpression(Condition::Afraid) == Expression::Afraid);
	CHECK(conditionExpression(Condition::Insane) == Expression::Afraid);
	CHECK(conditionExpression(Condition::Paralysed) == Expression::Afraid);
	CHECK(conditionExpression(Condition::Unconscious) == Expression::Unconscious);
	CHECK(conditionExpression(Condition::Dead) == Expression::Dead);
	CHECK(conditionExpression(Condition::Stoned) == Expression::Stoned);
}

TEST_CASE("portraits: the hurt face for a moment after a hit, not on the unconscious, dead or stoned") {
	CHECK(expressionOf(Condition::Good, -1, 5000) == Expression::Neutral);
	CHECK(expressionOf(Condition::Good, 1000, 1000) == Expression::Hurt);
	CHECK(expressionOf(Condition::Good, 1000, 1000 + HURT_FACE_MS - 1) == Expression::Hurt);
	CHECK(expressionOf(Condition::Good, 1000, 1000 + HURT_FACE_MS) == Expression::Neutral);
	CHECK(expressionOf(Condition::Poisoned, 1000, 1100) == Expression::Hurt);
	CHECK(expressionOf(Condition::Poisoned, 1000, 9000) == Expression::Sick);
	CHECK(expressionOf(Condition::Unconscious, 1000, 1100) == Expression::Unconscious);
	CHECK(expressionOf(Condition::Dead, 1000, 1100) == Expression::Dead);
	CHECK(expressionOf(Condition::Stoned, 1000, 1100) == Expression::Stoned);
}

TEST_CASE("portraits: a loss of health starts the hurt face, a gain or the first frame does not") {
	PartyTables tables;
	tables.conditions.resize(CONDITIONS);
	for (int i = 0; i < CONDITIONS; i++)
		tables.conditions[static_cast<size_t>(i)].severity = i * 10;
	Party party;
	for (Character& c : party.members)
		c.health = 20;
	HurtFaces faces;
	faces.update(party, 100); // the first frame: nothing to compare with
	CHECK(faces.hurtAt(0) == -1);
	party.members[2].health = 15;
	party.members[1].health = 25;
	faces.update(party, 200);
	CHECK(faces.hurtAt(2) == 200);
	CHECK(faces.hurtAt(1) == -1);
	CHECK(faces.expression(tables, party.members[2], 2, 300) == Expression::Hurt);
	CHECK(faces.expression(tables, party.members[2], 2, 200 + HURT_FACE_MS) == Expression::Neutral);
	faces.update(party, 400); // no change: the time stays
	CHECK(faces.hurtAt(2) == 200);
}

TEST_CASE("portraits: the pictures' paths, out of range is portrait 0") {
	CHECK(portraitPicture(3, Expression::Hurt) == "textures/portraits/3/hurt.png");
	CHECK(portraitPicture(PORTRAITS, Expression::Dead) == "textures/portraits/0/dead.png");
	CHECK(portraitPicture(-1, Expression::Neutral) == "textures/portraits/0/neutral.png");
}

TEST_CASE("portraits: party_default.tsv's column is optional, the member's place by default") {
	MapErrors errors("p.tsv");
	const std::string head = "name\tsex\tclass\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\n";
	const std::string row = "A\tmale\twarrior\t1\t1\t1\t1\t1\t1\tsword axe\n";
	const std::vector<CreationChoice> rows = parseDefaultParty(head + row + row + row + row, errors);
	CHECK(errors.all().empty());
	REQUIRE(rows.size() == 4);
	for (size_t i = 0; i < rows.size(); i++)
		CHECK(rows[i].portrait == static_cast<int>(i));
	MapErrors bad("p.tsv");
	parseDefaultParty(
		"name\tsex\tclass\tportrait\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\n"
		"A\tmale\twarrior\t8\t1\t1\t1\t1\t1\t1\tsword axe\n",
		bad
	);
	CHECK(!bad.all().empty());
}
