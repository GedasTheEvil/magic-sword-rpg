#ifndef CLASS_ROW_H
#define CLASS_ROW_H

#include "party_names.h"
#include "../core/rgb.h"
#include "../world/rule_names.h"
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The rows a character is made of: classes.tsv, skills.tsv, conditions.tsv, attribute_bonus.tsv, party_default.tsv,
// names.tsv, portraits.tsv (party_tables.h).

// An attribute at creation: the class's base, and the range the bonus points may move it in.
struct AttributeRange {
	int base = 0, min = 0, max = 0;
};

struct ClassRow {
	std::string id;
	std::string name, nameFemale; // nameFemale: as name when the cell is empty
	int tier = 1;
	std::string from; // the class row it promotes from (tier 2 and 3)
	Path path = Path::None; // tier 3 only
	// Tier 1 only: creation.
	std::optional<Homeland> homeland; // none: any, the player picks (the Fighter)
	std::array<AttributeRange, ATTRIBUTES> attributes{};
	int bonusPoints = 0;
	std::vector<Skill> fixedSkills, pickSkills;
	// A promoted row's empty cells take its `from` row's.
	int health = 0, healthGain = 0, mana = 0, manaGain = 0;
	Casting casting = Casting::None;
	std::array<int, RESISTANCES> resist{}; // by Resistance
	// By DamageType, percent, mind, spirit and dark alone: no gear or spell adds to them (plan light-path-resistances).
	std::array<int, DAMAGE_TYPES> flatResist{};
	std::array<int, SKILLS> skillBonus{}; // by Skill: added to the level of one it knows (plan tier3-perks)
	int age = 0; // a new character's (plan character-stats-page); a promoted row keeps its from row's
	// From skills.tsv: by Skill, none where the class cannot learn it.
	std::array<std::optional<Rank>, SKILLS> maxRank{};
	int line = 0;
};

struct SkillRow {
	Skill skill = Skill::None;
	std::string name;
	SkillGroup group = SkillGroup::Misc;
	std::string text; // what it does, a sentence (the Skills page's info box, plan character-skills-page)
	std::string startItem; // an item id a character with the skill starts with (plan skill-starting-items); empty: none
	int learnPrice = 0; // gold a teacher asks for it, before haggling (plan skill-teachers); 0: no one teaches it
	int line = 0;
};

struct ConditionRow {
	Condition condition = Condition::Good;
	std::string name;
	int severity = 0; // the highest of a character's shows
	Rgb colour{1.f, 1.f, 1.f};
	// What it does (plan party-conditions, afflictions.h).
	DamageType resist = DamageType::Physical; // the resistance against catching it; physical: none
	int drain = 0, every = 0; // health lost every so many game minutes
	int fumble = 0; // percent: an action comes to nothing
	int wears = 0; // game minutes after which it is gone by itself (plan monster-spells); 0: never
	int line = 0;
};

// From this value up (to the next step), an attribute gives this bonus.
struct BonusStep {
	int from = 0, bonus = 0;
};

// A character to make with the creation rule (createCharacter): what the creation screen picks.
struct CreationChoice {
	std::string name;
	int portrait = 0; // 0 to PORTRAITS-1 (plan portraits)
	Sex sex = Sex::Male; // the portrait's (portraits.tsv, plan portrait-sex-name)
	std::string classId;
	std::array<int, ATTRIBUTES> attributes{};
	std::vector<Skill> picks;
	// The starting items, in the grid (party_default.tsv's items; plan inventory-screen): each `id`,
	// `id+enchantment` or `id+enchantment=amount` (parseItem, item.h; plan unidentified-items).
	std::vector<std::string> items;
	int age = 0; // party_default.tsv's age; 0: the class's (plan character-stats-page)
	Homeland homeland = Homeland::Baltic; // a class of any homeland's pick; else the class's wins (homelandOf)
	int line = 0; // party_default.tsv's
};

constexpr size_t NAME_LETTERS =
	14; // a name's letters (code points): it fits the party bar's info box and the screen's card

// A name a portrait step may draw (names.tsv, plan portrait-sex-name).
struct NameRow {
	std::string name;
	Sex sex = Sex::Male;
	Homeland homeland = Homeland::Baltic; // plan class-homelands
	int line = 0;
};

// A portrait's row (portraits.tsv): its sex, the character's; its people (plan baltic-faces), none for a variety face.
struct PortraitRow {
	Sex sex = Sex::Male;
	std::optional<Homeland> people;
};

[[nodiscard]] const std::string& className(const ClassRow& row, Sex sex);
// A choice's homeland (plan class-homelands): its class's, or its own pick for a class of any homeland.
[[nodiscard]] Homeland homelandOf(const PartyTables& tables, const CreationChoice& choice);

#endif
