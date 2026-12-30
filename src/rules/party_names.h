#ifndef PARTY_NAMES_H
#define PARTY_NAMES_H

#include "../world/rule_names.h"
#include <array>
#include <cstdint>

// The names the characters, their rules and the party tables share (plan party-stats, design.md Party).

enum class Attribute : std::uint8_t { Might, Intellect, Personality, Endurance, Accuracy, Speed };
constexpr std::array<const char*, 6> ATTRIBUTE_NAMES =
	{"might", "intellect", "personality", "endurance", "accuracy", "speed"};
constexpr int ATTRIBUTES = static_cast<int>(ATTRIBUTE_NAMES.size());
constexpr int MAX_ATTRIBUTE = 500;

// A character's resistances (plan character-stats-page, design.md Party): six. Spirit, mind, light and dark have none
// but the Light path's flat ones (ClassRow::flatResist, plan light-path-resistances); monsters keep one per school
// (monsters.tsv).
enum class Resistance : std::uint8_t { Fire, Air, Water, Earth, Poison, Body };
constexpr std::array<const char*, 6> RESISTANCE_NAMES = {"fire", "air", "water", "earth", "poison", "body"};
constexpr int RESISTANCES = static_cast<int>(RESISTANCE_NAMES.size());

enum class Sex : std::uint8_t { Male, Female };
constexpr std::array<const char*, 2> SEX_NAMES = {"male", "female"};

enum class SkillGroup : std::uint8_t { Weapon, Armour, Magic, Misc };
constexpr std::array<const char*, 4> SKILL_GROUP_NAMES = {"weapon", "armour", "magic", "misc"};

// The attribute(s) whose bonus feeds mana: none (the Fighter), intellect, personality, or both (the Herbalist: their
// bonuses' mean).
enum class Casting : std::uint8_t { None, Intellect, Personality, Both };
constexpr std::array<const char*, 4> CASTING_NAMES = {"none", "intellect", "personality", "both"};

// Where a character comes from (plan class-homelands, game-lore.md Classes and homelands): its names (names.tsv) and
// what it knows from birth (knowledge.tsv's start).
enum class Homeland : std::uint8_t { Baltic, Germanic, Slavic };
constexpr std::array<const char*, 3> HOMELAND_NAMES = {"baltic", "germanic", "slavic"};
constexpr int HOMELANDS = static_cast<int>(HOMELAND_NAMES.size());
// Its name as shown ("Baltic").
[[nodiscard]] const char* homelandName(Homeland homeland);

constexpr int PROMOTION_TIERS = 3;
// 0 to 7 the variety faces (4 men, 4 women), 8 to 15 the Baltic ones (plan baltic-faces), 16 to 19 the Germanic
// (plan germanic-faces), 20 to 23 the Slavic (plan slavic-faces); any member any one; the portrait sets the sex
// (portraits.tsv)
constexpr int PORTRAITS = 24;
constexpr int STARTING_SKILLS = 2; // fixed by the class, and as many picked from its list

// A skill a character knows (level 0: not known) and its rank.
struct SkillLevel {
	int level = 0;
	Rank rank = Rank::Normal;
};

// What a teacher sells, by price (plan lesson-prices, lesson_prices.h): a guild's membership, a knowledge, a tongue, a
// new skill, Light or Dark magic. lesson_prices.tsv has a row each.
enum class LessonKind : std::uint8_t { Membership, Knowledge, Language, Skill, PathSkill };
constexpr std::array<const char*, 5> LESSON_KIND_NAMES = {"membership", "knowledge", "language", "skill", "path_skill"};
constexpr int LESSON_KINDS = static_cast<int>(LESSON_KIND_NAMES.size());

// The party tables' rows (plan party-tables-split): a header that names one by reference needs only this; a file that
// reads one includes its header, so a new column rebuilds its readers only.
struct PartyTables; // party_tables.h
struct ClassRow; // class_row.h
struct SkillRow;
struct ConditionRow;
struct CreationChoice;
struct AwardRow; // award_row.h
struct KnowledgeRow;
struct QuestPiece; // quest_row.h
struct QuestRow;
struct ShopRow; // shop_row.h
struct FortRow;
struct HirelingRow;
struct BountyRow; // bounty_row.h
struct TurnRow; // turns.h

#endif
