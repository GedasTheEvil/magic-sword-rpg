#ifndef SKILL_TEACHERS_H
#define SKILL_TEACHERS_H

#include "character.h"
#include "lesson_prices.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include "../world/talk.h"
#include <cstdint>
#include <string>
#include <vector>

// Skill teachers (plan skill-teachers; design.md Party, Skills), MM7's way: a character learns a new skill (none to
// normal, level 1) from its trade's teacher for gold, no skill points. A person teaches the skills of their talk
// file's `learn` lines (talk.h); a shop's keeper with none, the weapon and armour skills of the shop's stock. The
// price: lessonPrice (lesson_prices.h), the learner's own on the `terms` of the place. A guild teaches its members
// alone. The ranks above: rank_trainers.h. GL-free; tests/unit/skill_teachers_test.cpp.

// The skills the person teaches: `talk`'s learn lines in their order; without any, the skills the items of `shop`'s
// stock need, in the stock's order, each once (null: no talk file, no shop).
[[nodiscard]] std::vector<Skill> skillsTaught(const Tables& tables, const Talk* talk, const ShopRow* shop);
// Those the character's class can learn (skills.tsv; a known one too): a tile each, the others are not listed.
[[nodiscard]] std::vector<Skill>
skillsOffered(const PartyTables& tables, const Character& c, const std::vector<Skill>& taught);
// Why member `member` can or cannot learn the skill: NoOne (no such member), Unable (not conscious), ClassCannot,
// Known, NotMember (`shop` is a guild's and the member not in it), Gold. Checked in that order.
enum class SkillLearnCheck : std::uint8_t { Ok, NoOne, Unable, ClassCannot, Known, NotMember, Gold };
[[nodiscard]] SkillLearnCheck canLearnSkill(
	const PartyTables& tables,
	const Party& party,
	int member,
	Skill skill,
	const ShopRow* shop,
	const LessonTerms& terms = {}
);
// Learns it if canLearnSkill allows it: the price leaves the purse, the skill is known at level 1, normal rank, the
// maxima follow (Bodybuilding, Meditation; the current health and mana stay). What it did, for the message line:
// "Egle learns Meditation for 500 gold", "Egle knows Meditation already", "Learning Meditation costs 500 gold: the
// party has 40", "Egle is not a member of the Guild of Fire", "Egle cannot learn now".
struct SkillLesson {
	SkillLearnCheck check = SkillLearnCheck::NoOne;
	std::string message;
};
SkillLesson learnSkill(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	Skill skill,
	const ShopRow* shop,
	const LessonTerms& terms = {}
);
// The character's tile (plan talk-tile-icons), after canLearnSkill: "Learn Mace for 500", its own price (Ok, Gold);
// "Egle knows Mace", "Egle is not a member", "Egle cannot learn now".
[[nodiscard]] std::string learnSkillTitle(
	const PartyTables& tables,
	const Character& c,
	Skill skill,
	SkillLearnCheck check,
	const LessonTerms& terms = {}
);

#endif
