#include "portrait.h"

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

std::string portraitPicture(int portrait, Expression e) {
	const int n = portrait >= 0 && portrait < PORTRAITS ? portrait : 0;
	return "textures/portraits/" + std::to_string(n) + "/" + EXPRESSION_NAMES[static_cast<size_t>(e)] + ".png";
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
