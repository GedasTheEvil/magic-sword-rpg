#ifndef LESSON_PRICES_H
#define LESSON_PRICES_H

#include "party_names.h"
#include "price_range.h"

// What a lesson costs (plan lesson-prices; design/skills.md, Lesson prices): a membership, a knowledge, a tongue, a new
// skill, by the learner's Merchant skill, the reputation with the land's faction and the land's tax. The three numbers
// per kind: lesson_prices.tsv. The ranks above normal: rank_trainers.h, fixed. GL-free;
// tests/unit/lesson_prices_test.cpp.

struct Character;

// What a lesson's price hangs on beside the learner, by the place it is given in.
struct LessonTerms {
	int reputation = 0; // points with the land's faction (reputation.h)
	int tax = 0; // the region's, percent (region.map's `tax`)
};

// A new skill's kind: Light and Dark magic are dearer than the others.
[[nodiscard]] LessonKind lessonKind(Skill skill);
// The learner's price of a lesson of the kind: rangePrice of the kind's three numbers.
[[nodiscard]] int
lessonPrice(const PartyTables& tables, LessonKind kind, const Character& learner, const LessonTerms& terms);

#endif
