#ifndef PARTY_TABLES_H
#define PARTY_TABLES_H

#include "party_names.h"
#include "price_range.h"
#include "../world/map_lines.h"
#include "../world/rule_names.h"
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The party's data tables (plan party-stats, design.md Party), in content/tables/ as the item tables (tsv.h):
//
//   classes.tsv          the five classes, a row per promotion tier (tier 3: a Light and a Dark row)
//   skills.tsv           every skill, its group, and a column per class row: the highest rank it can reach
//   skill_ranks.tsv      normal, expert, master, grandmaster: the skill level each needs, a trainer's price
//   lesson_prices.tsv    what a lesson costs, by kind: the lowest, base and highest price (plan lesson-prices)
//   conditions.tsv       the conditions, their severity (the worst shows) and colour
//   attribute_bonus.tsv  MM's stepped table: an attribute's value to its bonus
//   party_default.tsv    the four characters the game starts with until the creation screen (plan party-create)

// The letters of a name: the number of code points of valid UTF-8 text; none when it is malformed (plan
// portrait-sex-name; src/render/glyphs.h's reader).
[[nodiscard]] std::optional<size_t> utf8Letters(std::string_view text);
// A letter the name field types and the fonts draw: printable ASCII (a space too), ą č ę ė į š ų ū ž, upper or lower.
[[nodiscard]] bool isNameLetter(unsigned long codePoint);

// In their headers (class_row.h; the others' forward declarations: party_names.h).
struct BonusStep;
struct PortraitRow;
struct NameRow;

struct PartyTables {
	std::vector<ClassRow> classes;
	std::vector<SkillRow> skills; // by Skill, from Skill::Sword (index 0 is Skill::None's empty row)
	std::array<int, RANKS> rankLevel{}; // the skill level a rank needs
	std::array<int, RANKS> rankPrice{}; // gold a trainer asks for it, never haggled (plan rank-trainers)
	std::array<std::string, RANKS> rankName{};
	std::array<PriceRange, LESSON_KINDS> lessonPrices{}; // by LessonKind (plan lesson-prices)
	std::vector<ConditionRow> conditions; // by Condition
	std::vector<BonusStep> bonusSteps; // ascending, the first from 0
	std::vector<CreationChoice> defaultParty;
	std::vector<PortraitRow> portraits; // by portrait, PORTRAITS of them (portraits.tsv)
	std::vector<NameRow> names; // names.tsv's order
	std::vector<AwardRow> awards; // awards.tsv's order
	std::vector<KnowledgeRow> knowledge; // knowledge.tsv's order
	std::vector<QuestRow> quests; // quests.tsv's order (plan village-quests)
	std::vector<ShopRow> shops; // shops.tsv's order (plan village-shops)
	std::vector<HirelingRow> hirelings; // hirelings.tsv's order (plan hirelings)
	std::vector<FortRow> fort; // fort.tsv's order (plan fort-buildings)
	std::vector<BountyRow> bounties; // bounties.tsv's order (plan monthly-bounties)
	std::vector<TurnRow> turns; // turns.tsv's order (plan saturn-signs)

	// In party_tables.cpp: the rows are whole there.
	PartyTables();
	~PartyTables();
	PartyTables(const PartyTables& other);
	PartyTables(PartyTables&& other) noexcept;
	PartyTables& operator=(const PartyTables& other);
	PartyTables& operator=(PartyTables&& other) noexcept;

	[[nodiscard]] const ClassRow* classRow(std::string_view id) const;
	// The tier 1 row a class row promotes from (itself at tier 1).
	[[nodiscard]] const ClassRow& baseClass(const ClassRow& row) const;
	[[nodiscard]] const SkillRow& skill(Skill skill) const;
	[[nodiscard]] const ConditionRow& condition(Condition c) const;
	[[nodiscard]] const AwardRow* award(std::string_view id) const;
	[[nodiscard]] const KnowledgeRow* knowledgeRow(std::string_view id) const;
	[[nodiscard]] const QuestRow* quest(std::string_view id) const;
	// A quest or a story turn (plan saturn-signs): what a `from`, an `until`, a `needs` or a talk's gate may name.
	[[nodiscard]] bool questOrTurn(std::string_view id) const;
	[[nodiscard]] const FortRow* fortRow(std::string_view building) const;
	[[nodiscard]] const HirelingRow* hireling(std::string_view id) const;
};

// One file's rows from its text (each table checks its own rows; the cross checks are loadPartyTables').
std::vector<ClassRow> parseClasses(std::string_view text, MapErrors& errors);
// Fills `classes`' maxRank: a column per class id.
std::vector<SkillRow> parseSkills(std::string_view text, std::vector<ClassRow>& classes, MapErrors& errors);
void parseSkillRanks(std::string_view text, PartyTables& tables, MapErrors& errors);
// A row per LessonKind, each 0 < lowest <= base <= highest.
std::array<PriceRange, LESSON_KINDS> parseLessonPrices(std::string_view text, MapErrors& errors);
std::vector<ConditionRow> parseConditions(std::string_view text, MapErrors& errors);
std::vector<BonusStep> parseAttributeBonus(std::string_view text, MapErrors& errors);
std::vector<AwardRow> parseAwards(std::string_view text, MapErrors& errors);
std::vector<KnowledgeRow> parseKnowledge(std::string_view text, MapErrors& errors);
// Each portrait's sex and people (the optional column; empty: a variety face), in portrait order (a row each, 0 to
// PORTRAITS-1).
std::vector<PortraitRow> parsePortraits(std::string_view text, MapErrors& errors);
// The portraits a character of `homeland` steps through (plan baltic-faces): its people's faces first, then the other
// peoples' (in Homeland order), then the variety faces; each group in portrait order.
[[nodiscard]] std::vector<int> portraitOrder(const PartyTables& tables, Homeland homeland);
// The names; refused: a bad sex or homeland, more than NAME_LETTERS letters, malformed UTF-8, a letter the name field
// cannot type, fewer than PARTY_SIZE + 1 names of a sex and homeland.
std::vector<NameRow> parseNames(std::string_view text, MapErrors& errors);
// The rows as choices; the sex is not read (loadPartyTables sets it from the portrait); checked against the creation
// rule by loadPartyTables.
std::vector<CreationChoice> parseDefaultParty(std::string_view text, MapErrors& errors);

// Loads the party tables under `dir` (TABLES_DIR) and checks them across files (a promotion's class, a starting skill
// the class can learn, the default party against the creation rule, a knowledge row and its award row both ways).
// Errors as loadTables'.
std::optional<PartyTables> loadPartyTables(const std::string& dir, std::vector<std::string>& errors);

#endif
