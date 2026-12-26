#include "portrait.h"
#include "../world/rule_names.h"

Expression conditionExpression(Condition c) {
	switch (c) {
	case Condition::Dead:
		return Expression::Dead;
	case Condition::Stoned:
		return Expression::Stoned;
	case Condition::Unconscious:
		return Expression::Unconscious;
	case Condition::Weak:
	case Condition::Poisoned:
	case Condition::Diseased:
		return Expression::Sick;
	case Condition::Afraid:
	case Condition::Insane:
	case Condition::Paralysed:
		return Expression::Afraid;
	case Condition::Good:
	case Condition::Cursed:
		return Expression::Neutral;
	}
	return Expression::Neutral;
}

Expression expressionOf(Condition worst, int hurtAt, int now) {
	const Expression face = conditionExpression(worst);
	const bool awake = face == Expression::Neutral || face == Expression::Afraid || face == Expression::Sick;
	if (awake && hurtAt >= 0 && now >= hurtAt && now - hurtAt < HURT_FACE_MS)
		return Expression::Hurt;
	return face;
}

namespace {
std::string picturePath(int portrait, const char* name) {
	const int n = portrait >= 0 && portrait < PORTRAITS ? portrait : 0;
	return "textures/portraits/" + std::to_string(n) + "/" + name + ".png";
}
} // namespace

std::string portraitPicture(int portrait, Expression e) {
	return picturePath(portrait, EXPRESSION_NAMES[static_cast<size_t>(e)]);
}

std::string idlePicture(int portrait, IdleFrame f) {
	return picturePath(portrait, IDLE_FRAME_NAMES[static_cast<size_t>(f)]);
}

void HurtFaces::update(const Party& party, int now) {
	for (size_t i = 0; i < PARTY_SIZE; i++) {
		const int health = party.members[i].health;
		if (seen_ && health < health_[i])
			hurtAt_[i] = now;
		health_[i] = health;
	}
	seen_ = true;
}

Expression HurtFaces::expression(const PartyTables& tables, const Character& c, int member, int now) const {
	return expressionOf(worstCondition(tables, c.conditions), hurtAt(member), now);
}

// ---- The idle faces (plan living-portraits)

namespace {
using namespace IdleTuning;

void addBlink(std::vector<IdleStep>& steps) {
	steps.insert(
		steps.end(),
		{{IdleFrame::BlinkHalf, LID_HALF_MS}, {IdleFrame::Blink, LID_CLOSED_MS}, {IdleFrame::BlinkHalf, LID_HALF_MS}}
	);
}

std::vector<IdleStep> glance(Rng& rng) {
	struct Look {
		IdleFrame half, full; // half Still: a small turn, none needed
	};
	constexpr std::array<Look, 6> LOOKS = {
		{{IdleFrame::LookLeftHalf, IdleFrame::LookLeft},
		 {IdleFrame::LookRightHalf, IdleFrame::LookRight},
		 {IdleFrame::Still, IdleFrame::LookUp},
		 {IdleFrame::Still, IdleFrame::LookDown},
		 {IdleFrame::LookLeftHalf, IdleFrame::LookUpLeft},
		 {IdleFrame::LookRightHalf, IdleFrame::LookUpRight}}
	};
	const Look look = LOOKS[static_cast<size_t>(rng.below(static_cast<int>(LOOKS.size())))];
	std::vector<IdleStep> steps;
	if (look.half != IdleFrame::Still)
		steps.push_back({look.half, TURN_MS});
	steps.push_back({look.full, rng.range(GLANCE_MIN_MS, GLANCE_MAX_MS)});
	if (look.half != IdleFrame::Still)
		steps.push_back({look.half, TURN_MS});
	if (rng.percent(GLANCE_BLINK_PERCENT))
		steps.push_back({IdleFrame::BlinkHalf, LID_HALF_MS});
	return steps;
}

IdleAct drawAct(Rng& rng, bool night) {
	const int roll = rng.below(100);
	if (roll < ROLL_PERCENT)
		return IdleAct::HeadRoll;
	return roll < ROLL_PERCENT + (night ? YAWN_NIGHT_PERCENT : YAWN_PERCENT) ? IdleAct::Yawn : IdleAct::Glance;
}

// The frame `ms` into the steps, Still after the last.
IdleFrame frameAt(const std::vector<IdleStep>& steps, int ms) {
	for (const IdleStep& s : steps) {
		if (ms < s.ms)
			return s.frame;
		ms -= s.ms;
	}
	return IdleFrame::Still;
}

int totalMs(const std::vector<IdleStep>& steps) {
	int sum = 0;
	for (const IdleStep& s : steps)
		sum += s.ms;
	return sum;
}
} // namespace

bool yawnsMore(int hour) { return hour >= NIGHT_FROM_HOUR || hour < NIGHT_TO_HOUR; }

std::vector<IdleStep> idleSteps(IdleAct act, Rng& rng) {
	std::vector<IdleStep> steps;
	switch (act) {
	case IdleAct::Blink:
		addBlink(steps);
		if (rng.percent(DOUBLE_BLINK_PERCENT)) {
			steps.push_back({IdleFrame::Still, DOUBLE_BLINK_GAP_MS});
			addBlink(steps);
		}
		break;
	case IdleAct::Glance:
		steps = glance(rng);
		break;
	case IdleAct::HeadRoll:
		steps = {
			{IdleFrame::LookLeftHalf, TURN_MS},
			{IdleFrame::LookUpLeft, ROLL_MS},
			{IdleFrame::LookUp, ROLL_MS},
			{IdleFrame::LookUpRight, ROLL_MS},
			{IdleFrame::LookRightHalf, TURN_MS}
		};
		break;
	case IdleAct::Yawn:
		steps = {
			{IdleFrame::Yawn1, YAWN_STEP_MS},
			{IdleFrame::Yawn2, YAWN_STEP_MS},
			{IdleFrame::Yawn3, YAWN_HOLD_MS},
			{IdleFrame::Yawn2, YAWN_STEP_MS},
			{IdleFrame::Yawn1, YAWN_STEP_MS}
		};
		break;
	}
	return steps;
}

IdleFaces::IdleFaces(std::uint64_t seed) {
	for (size_t i = 0; i < members_.size(); i++)
		members_[i].rng = Rng(seed * PARTY_SIZE + i);
}

void IdleFaces::Member::rest() {
	shown = IdleFrame::Still;
	steps.clear();
	waiting = false;
}

void IdleFaces::Member::move(bool night, int now) {
	if (!waiting) {
		waiting = true;
		blinkAt = now + rng.range(BLINK_EVERY_MIN, BLINK_EVERY_MAX);
		actAt = now + rng.range(ACT_EVERY_MIN, ACT_EVERY_MAX);
	}
	if (!steps.empty() && now - startedAt >= totalMs(steps)) {
		steps.clear();
		blinkAt = now + rng.range(BLINK_EVERY_MIN, BLINK_EVERY_MAX); // after any act: no blink on a glance's heels
	}
	if (steps.empty() && now >= actAt) {
		steps = idleSteps(drawAct(rng, night), rng);
		startedAt = now;
		actAt = now + totalMs(steps) + rng.range(ACT_EVERY_MIN, ACT_EVERY_MAX);
	} else if (steps.empty() && now >= blinkAt) {
		steps = idleSteps(IdleAct::Blink, rng);
		startedAt = now;
	}
	shown = frameAt(steps, now - startedAt);
}

void IdleFaces::update(const std::array<Expression, PARTY_SIZE>& faces, bool night, int now) {
	const bool clockBack = now < last_; // a scenario's clock starts again
	last_ = now;
	for (size_t i = 0; i < members_.size(); i++) {
		if (clockBack || faces[i] != Expression::Neutral)
			members_[i].rest();
		if (faces[i] == Expression::Neutral)
			members_[i].move(night, now);
	}
}
