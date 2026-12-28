#include "lesson_prices.h"

#include "party_tables.h"

LessonKind lessonKind(Skill skill) {
	return skill == Skill::Light || skill == Skill::Dark ? LessonKind::PathSkill : LessonKind::Skill;
}

int lessonPrice(const PartyTables& tables, LessonKind kind, const Character& learner, const LessonTerms& terms) {
	return rangePrice(tables.lessonPrices[static_cast<size_t>(kind)], learner, terms.reputation, terms.tax);
}
