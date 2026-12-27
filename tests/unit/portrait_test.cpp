// The portraits' expressions (plan portraits): the worst condition's face, the short hurt face after a loss of health,
// the pictures' paths, the default party's portraits; the idle faces (plan living-portraits).
#include "../../external/doctest/doctest.h"
#include "../../src/rules/portrait.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include <algorithm>
#include <array>
#include <set>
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
	const std::string head = "name\tclass\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\n";
	const std::string row = "A\twarrior\t1\t1\t1\t1\t1\t1\tsword axe\n";
	const std::vector<CreationChoice> rows = parseDefaultParty(head + row + row + row + row, errors);
	CHECK(errors.all().empty());
	REQUIRE(rows.size() == 4);
	for (size_t i = 0; i < rows.size(); i++)
		CHECK(rows[i].portrait == static_cast<int>(i));
	MapErrors bad("p.tsv");
	parseDefaultParty(
		"name\tclass\tportrait\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\n"
		"A\twarrior\t8\t1\t1\t1\t1\t1\t1\tsword axe\n",
		bad
	);
	CHECK(!bad.all().empty());
}

// ---- The idle faces (plan living-portraits)

namespace {
using Faces = std::array<Expression, PARTY_SIZE>;
constexpr int FRAME = 16;

struct Shown {
	int at;
	IdleFrame frame;
};

// The frames each member shows over `ms`, one entry per change, the party's faces all `face`.
std::array<std::vector<Shown>, PARTY_SIZE> play(std::uint64_t seed, int ms, bool night = false) {
	IdleFaces idle(seed);
	std::array<std::vector<Shown>, PARTY_SIZE> out;
	for (int now = 0; now < ms; now += FRAME) {
		idle.update(Faces{}, night, now);
		for (int i = 0; i < PARTY_SIZE; i++) {
			std::vector<Shown>& o = out[static_cast<size_t>(i)];
			if (o.empty() || o.back().frame != idle.frame(i))
				o.push_back({now, idle.frame(i)});
		}
	}
	return out;
}

int starts(const std::vector<Shown>& shown, IdleFrame f) {
	return static_cast<int>(std::ranges::count_if(shown, [f](const Shown& s) { return s.frame == f; }));
}

std::vector<IdleFrame> framesOf(const std::vector<IdleStep>& steps) {
	std::vector<IdleFrame> out;
	for (const IdleStep& s : steps)
		out.push_back(s.frame);
	return out;
}

// Plays until member 0 shows something else than the still face; the time of it.
int untilMoving(IdleFaces& idle) {
	int now = 0;
	for (; idle.frame(0) == IdleFrame::Still && now < 60000; now += FRAME)
		idle.update(Faces{}, false, now);
	REQUIRE(idle.frame(0) != IdleFrame::Still);
	return now;
}
} // namespace

TEST_CASE("living portraits: an act's frames and times") {
	using enum IdleFrame;
	Rng rng(5);
	bool once = false, twice = false;
	for (int i = 0; i < 100; i++) {
		const std::vector<IdleStep> blink = idleSteps(IdleAct::Blink, rng);
		once = once || framesOf(blink) == std::vector{BlinkHalf, Blink, BlinkHalf};
		twice = twice ||
				framesOf(blink) == std::vector{BlinkHalf, Blink, BlinkHalf, Still, BlinkHalf, Blink, BlinkHalf};
		CHECK(blink[1].ms == IdleTuning::LID_CLOSED_MS);
	}
	CHECK(once);
	CHECK(twice);
	CHECK(
		framesOf(idleSteps(IdleAct::HeadRoll, rng)) ==
		std::vector{LookLeftHalf, LookUpLeft, LookUp, LookUpRight, LookRightHalf}
	);
	const std::vector<IdleStep> yawn = idleSteps(IdleAct::Yawn, rng);
	CHECK(framesOf(yawn) == std::vector{Yawn1, Yawn2, Yawn3, Yawn2, Yawn1});
	CHECK(yawn[2].ms == IdleTuning::YAWN_HOLD_MS);
}

TEST_CASE("living portraits: a glance holds one look, a half turn on the way of a turn aside") {
	Rng rng(5);
	std::set<IdleFrame> looks;
	for (int i = 0; i < 300; i++) {
		const std::vector<IdleStep> steps = idleSteps(IdleAct::Glance, rng);
		const auto held = std::ranges::max_element(steps, {}, &IdleStep::ms);
		looks.insert(held->frame);
		CHECK(held->ms >= IdleTuning::GLANCE_MIN_MS);
		CHECK(held->ms <= IdleTuning::GLANCE_MAX_MS);
		if (held->frame == IdleFrame::LookLeft) {
			CHECK(steps.front().frame == IdleFrame::LookLeftHalf);
			CHECK((held + 1)->frame == IdleFrame::LookLeftHalf);
		}
	}
	CHECK(looks.size() == 6);
}

TEST_CASE("living portraits: each member blinks every few seconds and acts now and then, none in step") {
	const auto shown = play(7, 10 * 60 * 1000);
	for (const std::vector<Shown>& member : shown) {
		CHECK(member.front().frame == IdleFrame::Still);
		const int blinks = starts(member, IdleFrame::Blink);
		CHECK(blinks > 80);
		CHECK(blinks < 250);
		CHECK(starts(member, IdleFrame::LookLeft) + starts(member, IdleFrame::LookRight) > 2);
	}
	for (size_t a = 0; a < PARTY_SIZE; a++)
		for (size_t b = a + 1; b < PARTY_SIZE; b++) {
			int together = 0;
			for (const Shown& s : shown[a])
				together += static_cast<int>(std::ranges::count_if(shown[b], [&](const Shown& o) {
					return s.at == o.at && s.frame == IdleFrame::BlinkHalf && o.frame == IdleFrame::BlinkHalf;
				}));
			CHECK(together < 5);
		}
}

TEST_CASE("living portraits: the same seed gives the same frames, another seed others") {
	const auto times = [](std::uint64_t seed) {
		std::vector<int> out;
		for (const Shown& s : play(seed, 60000)[0])
			out.push_back(s.at);
		return out;
	};
	CHECK(times(3) == times(3));
	CHECK(times(3) != times(4));
}

TEST_CASE("living portraits: more yawns at night") {
	CHECK(yawnsMore(22));
	CHECK(yawnsMore(4));
	CHECK(!yawnsMore(5));
	CHECK(!yawnsMore(21));
	int day = 0, night = 0;
	for (std::uint64_t seed = 1; seed <= 5; seed++) {
		day += starts(play(seed, 20 * 60 * 1000)[0], IdleFrame::Yawn3);
		night += starts(play(seed, 20 * 60 * 1000, true)[0], IdleFrame::Yawn3);
	}
	CHECK(day > 0);
	CHECK(night > day * 2);
}

TEST_CASE("living portraits: only the neutral face moves, a hit cuts an act short") {
	IdleFaces idle(1);
	int now = untilMoving(idle);
	Faces faces{};
	faces[0] = Expression::Hurt;
	idle.update(faces, false, now);
	CHECK(idle.frame(0) == IdleFrame::Still);
	now += HURT_FACE_MS;
	idle.update(Faces{}, false, now); // neutral again: the act does not go on, the next blink comes in its time
	CHECK(idle.frame(0) == IdleFrame::Still);
	idle.update(Faces{}, false, now + IdleTuning::BLINK_EVERY_MIN - 1);
	CHECK(idle.frame(0) == IdleFrame::Still);
	for (const Expression e :
		 {Expression::Sick, Expression::Afraid, Expression::Unconscious, Expression::Dead, Expression::Stoned}) {
		IdleFaces still(1);
		faces.fill(e);
		for (int t = 0; t < 120000; t += FRAME) {
			still.update(faces, false, t);
			REQUIRE(still.frame(0) == IdleFrame::Still);
		}
	}
}

TEST_CASE("living portraits: a clock started again stops an act and starts the waits anew") {
	IdleFaces idle(1);
	untilMoving(idle);
	idle.update(Faces{}, false, 0);
	CHECK(idle.frame(0) == IdleFrame::Still);
	untilMoving(idle);
}

TEST_CASE("living portraits: the idle frames' paths") {
	CHECK(idlePicture(3, IdleFrame::BlinkHalf) == "textures/portraits/3/blink_half.png");
	CHECK(idlePicture(3, IdleFrame::Yawn3) == "textures/portraits/3/yawn_3.png");
	CHECK(idlePicture(3, IdleFrame::Still) == portraitPicture(3, Expression::Neutral));
	CHECK(idlePicture(-1, IdleFrame::Blink) == "textures/portraits/0/blink.png");
}
