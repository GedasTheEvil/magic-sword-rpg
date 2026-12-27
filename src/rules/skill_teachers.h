#ifndef SKILL_TEACHERS_H
#define SKILL_TEACHERS_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include "../world/talk.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Skill teachers (plan skill-teachers; design.md Party, Skills), MM7's way: a character learns a new skill (none to
// normal, level 1) from its trade's teacher for gold, no skill points. A person teaches the skills of their talk
// file's `learn` lines (talk.h); a shop's keeper with none, the weapon and armour skills of the shop's stock. The
// price: skills.tsv's learn_price, haggled as a ware's (learnerPrice). A guild teaches its members alone. The ranks
// above: rank_trainers.h. GL-free; tests/unit/skill_teachers_test.cpp.

// The skills the person teaches: `talk`'s learn lines in their order; without any, the skills the items of `shop`'s
// stock need, in the stock's order, each once (null: no talk file, no shop).
[[nodiscard]] std::vector<Skill> skillsTaught(const Tables& tables, const Talk* talk, const ShopRow* shop);
// Those the character's class can learn (skills.tsv; a known one too): a tile each, the others are not listed.
[[nodiscard]] std::vector<Skill>
skillsOffered(const PartyTables& tables, const Character& c, const std::vector<Skill>& taught);
// What the skill costs the character: its learn_price at the character's own terms (priceTerms, shops.h).
// `reputation` here and below: the teacher's faction's percent (reputationPrice, plan reputation).
[[nodiscard]] int learnerPrice(const PartyTables& tables, const Character& c, Skill skill, int reputation = 0);

// Why member `member` can or cannot learn the skill: NoOne (no such member), Unable (not conscious), ClassCannot,
// Known, NotMember (`shop` is a guild's and the member not in it), Gold. Checked in that order.
enum class SkillLearnCheck : std::uint8_t { Ok, NoOne, Unable, ClassCannot, Known, NotMember, Gold };
[[nodiscard]] SkillLearnCheck canLearnSkill(
	const PartyTables& tables,
	const Party& party,
	int member,
	Skill skill,
	const ShopRow* shop,
	int reputation = 0
);
// Learns it if canLearnSkill allows it: the price leaves the purse, the skill is known at level 1, normal rank, the
// maxima follow (Bodybuilding, Meditation; the current health and mana stay). What it did, for the message line:
// "Egle learns Meditation for 200 gold", "Egle knows Meditation already", "Learning Meditation costs 200 gold: the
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
	int reputation = 0
);
// The character's tile (plan talk-tile-icons), after canLearnSkill: "Learn Mace for 100", its own price (Ok, Gold);
// "Egle knows Mace", "Egle is not a member", "Egle cannot learn now".
[[nodiscard]] std::string
learnSkillTitle(const PartyTables& tables, const Character& c, Skill skill, SkillLearnCheck check, int reputation = 0);

// Every skill a `learn` line names has a learn_price: errors as `<talkDir>/ugne.txt:12: learn: ...`.
void checkSkillTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

#endif
