#ifndef PARTY_TABLES_H
#define PARTY_TABLES_H

#include "../core/rgb.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include "../world/rule_names.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The party's data tables (plan party-stats, design.md Party), in content/tables/ as the item tables (tsv.h):
//
//   classes.tsv          the five classes, a row per promotion tier (tier 3: a Light and a Dark row)
//   skills.tsv           every skill, its group, and a column per class row: the highest rank it can reach
//   skill_ranks.tsv      normal, expert, master, grandmaster: the skill level each needs, a trainer's price
//   conditions.tsv       the conditions, their severity (the worst shows) and colour
//   attribute_bonus.tsv  MM's stepped table: an attribute's value to its bonus
//   party_default.tsv    the four characters the game starts with until the creation screen (plan party-create)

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

// The third tier's choice, the party's path: the Christian (Light) or the Pagan (Dark).
enum class Path : std::uint8_t { None, Light, Dark };
constexpr std::array<const char*, 3> PATH_NAMES = {"", "light", "dark"};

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

// An award (plan awards-page, MM's Awards page): a quest done, a promotion, a knowledge (plan knowledge), a guild's
// membership (plan magic-guilds: bought as a knowledge is). Its kind's order is the page's: knowledge first.
enum class AwardKind : std::uint8_t { Knowledge, Guild, Promotion, Quest };
constexpr std::array<const char*, 4> AWARD_KIND_NAMES = {"knowledge", "guild", "promotion", "quest"};
struct AwardRow {
	std::string id;
	AwardKind kind = AwardKind::Quest;
	std::string text; // its row on the page; `{class}`: the class's name for the character's sex (awardText)
	std::string info; // the right-click's longer text, `{class}` as text's
	std::string classId; // a promotion: the class row it promotes to
	int line = 0;
};

// A knowledge (plans knowledge, knowledge-per-person; design.md Party): what a teacher asks for it, the homelands that
// know it from birth. Its name and right-click text are its award row's (kind knowledge, or guild: a guild's
// membership, plan magic-guilds): every knowledge has one, every knowledge or guild award a row here.
struct KnowledgeRow {
	std::string id;
	int price = 0; // gold
	std::array<bool, HOMELANDS> start{}; // by Homeland: a new character of it knows it (all: the Olden tongue)
	std::vector<std::string> startClasses; // tier 1 class ids: a new character of it knows it (plan foraging-knowledge)
	int line = 0;
};

// A quest (plan village-quests, design.md Quests): quests.tsv's row. The person who gives it (an npcs.tsv row) shows
// its title as a tile beside their topics; its goal, its rewards and what is said at each step (src/rules/quests.h).
//
// A piece of a quest in stages (plan promotion-quests; design.md, Stages), brought whole in one go, the pieces in any
// order: so many of each item; `colours`: reagents of so many different basic colours, one each; `mixes`: so many
// different mixes of a rank (0: every one), one each, both by alchemy.tsv; `later`: something the game does not have
// yet.
struct QuestPiece {
	enum class Kind : std::uint8_t { Items, Colours, Mixes, Later };
	std::string name; // saved, and shown with its `_` as spaces ("normal potions")
	Kind kind = Kind::Items;
	std::vector<std::pair<std::string, int>> items;
	int count = 0;
	Rank rank = Rank::Normal;
};
struct QuestGoal {
	enum class Kind : std::uint8_t { Bring, Kill, Pieces };
	Kind kind = Kind::Bring;
	std::vector<std::pair<std::string, int>> items; // bring: each item id and how many, taken from the grids
	std::vector<QuestPiece> pieces; // pieces: the parts, each paying its share of the experience
	std::string map; // kill: the map (its folder's name) whose monsters...
	std::vector<std::string> monsters; // ...of these monsters.tsv ids (none: every one) are all dead
};
struct QuestRow {
	std::string id;
	std::string giver; // an npcs.tsv row; empty: the party's from a new game, no tile (plan invitation-letter)
	// The person the goal is brought to (plan kernave-duke: the duke's letter to the duke): their talk shows its tile
	// once it is given (the giver's before); empty: the giver throughout.
	std::string to;
	// The quests that must be done before the giver offers it (plan quest-deliver); empty: from the start.
	std::vector<std::string> needs;
	// The quest during which alone it is offered: that one given and not done (plan errand-gifts: the chief's favour
	// while the party has his letter); empty: at any time.
	std::string during;
	std::string title; // the giver's tile
	std::string award; // an awards.tsv quest row: all four get it when it is done
	QuestGoal goal;
	int advance = 0; // gold to the purse when it is taken, once (plan quest-deliver)
	std::string with; // the quest it is taken with, no tile of its own before (plan dukes-errand); empty: on its own
	std::vector<std::string> gives; // items/ ids handed to the party when it is taken (plan dukes-errand)
	int gold = 0, experience = 0; // the reward: gold to the purse, experience to each member not dead
	std::string promote; // the tier 2 class row it promotes the party's members of the class to (plan promotion-quests)
	std::string item; // the reward's item (an items/ row), to the selected one's grid or the next one's; empty: none
	// How it moves the reputations (plan reputation), each faction id and by how much; empty: REPUTATION_QUEST up with
	// the faction of the land it was given in.
	std::vector<std::pair<std::string, int>> reputation;
	std::string offer, waiting, done; // said when it is given, asked about before the goal is met, rewarded
	std::string part; // said when a piece is taken and more are missing
	std::string log; // its line in the quest log (the Awards page's Current quests)
	int line = 0;
};

// A shop (plan village-shops, design.md Trade): shops.tsv's row. Its keeper (an npcs.tsv row) shows a Trade tile (its
// wares, buying, identifying) and a Buy food tile (a meal price) beside their topics (src/rules/shops.h).
struct ShopRow {
	std::string id;
	std::string keeper; // an npcs.tsv row
	std::vector<std::pair<std::string, int>>
		stock; // each item id it sells and how many, anew each week (restock, shops.h)
	std::array<bool, ITEM_KINDS> buys{}; // by ItemKind: the kinds it buys and identifies
	int identify = 0; // gold an item to identify; 0: it does not
	int repair = 0; // percent of an item's value to mend it (plan repair-skill); 0: it does not
	std::array<bool, ITEM_KINDS> mends{}; // by ItemKind: the kinds it mends; none listed: the kinds it buys
	int enchanted = 0; // enchanted pieces beside the stock, rolled on its worn items (plan magic-shop)
	int meal = 0; // gold a meal (the tavern); 0: it sells no food
	int bed = 0; // gold for the party's night (plan tavern-bed); 0: no beds
	Rank rank = Rank::Normal; // a guild's highest (plan kernave-guilds): no spell above it is sold or taught
	std::string guild; // a guild's shop (plan magic-guilds): the membership (a guild award) a buyer needs; empty: none
	int line = 0;
};

// A skill a character knows (level 0: not known) and its rank.
struct SkillLevel {
	int level = 0;
	Rank rank = Rank::Normal;
};

// A hired helper's profession (plan hirelings, design.md Party): hirelings.tsv's row; a person's talk names it (`hire
// ID`). What they do: hirelings.h.
struct HirelingRow {
	std::string id, name; // name: "Cook"
	int fee = 0; // gold, once
	int share = 0; // percent of the gold found
	std::vector<std::pair<Skill, int>> skills; // levels added to every member's
	std::string spell; // a healing spell they cast once a day; empty: none
	SkillLevel casts; // at this
	int meals = 0, days = 0; // fewer a rest, fewer a journey on foot
	std::string text; // what they do, a sentence
	int line = 0;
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

// The letters of a name: the number of code points of valid UTF-8 text; none when it is malformed (plan
// portrait-sex-name; src/render/glyphs.h's reader).
[[nodiscard]] std::optional<size_t> utf8Letters(std::string_view text);
// A letter the name field types and the fonts draw: printable ASCII (a space too), ą č ę ė į š ų ū ž, upper or lower.
[[nodiscard]] bool isNameLetter(unsigned long codePoint);

// A portrait's row (portraits.tsv): its sex, the character's; its people (plan baltic-faces), none for a variety face.
struct PortraitRow {
	Sex sex = Sex::Male;
	std::optional<Homeland> people;
};

struct PartyTables {
	std::vector<ClassRow> classes;
	std::vector<SkillRow> skills; // by Skill, from Skill::Sword (index 0 is Skill::None's empty row)
	std::array<int, RANKS> rankLevel{}; // the skill level a rank needs
	std::array<int, RANKS> rankPrice{}; // gold a trainer asks for it, never haggled (plan rank-trainers)
	std::array<std::string, RANKS> rankName{};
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

	[[nodiscard]] const ClassRow* classRow(std::string_view id) const;
	// The tier 1 row a class row promotes from (itself at tier 1).
	[[nodiscard]] const ClassRow& baseClass(const ClassRow& row) const;
	[[nodiscard]] const SkillRow& skill(Skill skill) const { return skills[static_cast<size_t>(skill)]; }
	[[nodiscard]] const ConditionRow& condition(Condition c) const { return conditions[static_cast<size_t>(c)]; }
	[[nodiscard]] const AwardRow* award(std::string_view id) const;
	[[nodiscard]] const KnowledgeRow* knowledgeRow(std::string_view id) const;
	[[nodiscard]] const QuestRow* quest(std::string_view id) const;
	[[nodiscard]] const HirelingRow* hireling(std::string_view id) const;
};

[[nodiscard]] const std::string& className(const ClassRow& row, Sex sex);
// A choice's homeland (plan class-homelands): its class's, or its own pick for a class of any homeland.
[[nodiscard]] Homeland homelandOf(const PartyTables& tables, const CreationChoice& choice);

// One file's rows from its text (each table checks its own rows; the cross checks are loadPartyTables').
std::vector<ClassRow> parseClasses(std::string_view text, MapErrors& errors);
// Fills `classes`' maxRank: a column per class id.
std::vector<SkillRow> parseSkills(std::string_view text, std::vector<ClassRow>& classes, MapErrors& errors);
void parseSkillRanks(std::string_view text, PartyTables& tables, MapErrors& errors);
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
