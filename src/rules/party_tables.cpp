#include "party_tables.h"
#include "party_path.h"
#include "../world/rule_names.h"

#include "bounties.h"
#include "character.h"
#include "fort.h"
#include "hirelings.h"
#include "quests.h"
#include "shops.h"
#include "turns.h"
#include "../core/utf8.h"
#include "../world/tsv.h"
#include "award_row.h"
#include "class_row.h"
#include "quest_row.h"
#include "shop_row.h"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <map>
#include <span>
#include <sstream>
#include <utility>

PartyTables::PartyTables() = default;
PartyTables::~PartyTables() = default;
PartyTables::PartyTables(const PartyTables& other) = default;
PartyTables::PartyTables(PartyTables&& other) noexcept = default;
PartyTables& PartyTables::operator=(const PartyTables& other) = default;
PartyTables& PartyTables::operator=(PartyTables&& other) noexcept = default;

const SkillRow& PartyTables::skill(Skill skill) const { return skills[static_cast<size_t>(skill)]; }
const ConditionRow& PartyTables::condition(Condition c) const { return conditions[static_cast<size_t>(c)]; }

const ClassRow* PartyTables::classRow(std::string_view id) const {
	const auto it = std::ranges::find(classes, id, &ClassRow::id);
	return it == classes.end() ? nullptr : &*it;
}

const AwardRow* PartyTables::award(std::string_view id) const {
	const auto it = std::ranges::find(awards, id, &AwardRow::id);
	return it == awards.end() ? nullptr : &*it;
}

const KnowledgeRow* PartyTables::knowledgeRow(std::string_view id) const {
	const auto it = std::ranges::find(knowledge, id, &KnowledgeRow::id);
	return it == knowledge.end() ? nullptr : &*it;
}

const QuestRow* PartyTables::quest(std::string_view id) const {
	const auto it = std::ranges::find(quests, id, &QuestRow::id);
	return it == quests.end() ? nullptr : &*it;
}

bool PartyTables::questOrTurn(std::string_view id) const {
	return quest(id) != nullptr || std::ranges::contains(turns, id, &TurnRow::id);
}

const FortRow* PartyTables::fortRow(std::string_view building) const {
	const auto it = std::ranges::find(fort, building, &FortRow::building);
	return it == fort.end() ? nullptr : &*it;
}

const HirelingRow* PartyTables::hireling(std::string_view id) const {
	const auto it = std::ranges::find(hirelings, id, &HirelingRow::id);
	return it == hirelings.end() ? nullptr : &*it;
}

const ClassRow& PartyTables::baseClass(const ClassRow& row) const {
	const ClassRow* r = &row;
	for (int i = 0; i < PROMOTION_TIERS && r->tier > 1; i++) {
		const ClassRow* from = classRow(r->from);
		if (from == nullptr)
			break;
		r = from;
	}
	return *r;
}

const std::string& className(const ClassRow& row, Sex sex) {
	return sex == Sex::Female && !row.nameFemale.empty() ? row.nameFemale : row.name;
}

const char* homelandName(Homeland homeland) {
	constexpr std::array<const char*, HOMELANDS> NAMES = {"Baltic", "Germanic", "Slavic"};
	return NAMES[static_cast<size_t>(homeland)];
}

Homeland homelandOf(const PartyTables& tables, const CreationChoice& choice) {
	const ClassRow* row = tables.classRow(choice.classId);
	return row != nullptr && row->homeland.has_value() ? *row->homeland : choice.homeland;
}

namespace {

constexpr int DEFAULT_AGE = 20; // a tier 1 row without an age

// The resistance columns, by Resistance.
constexpr std::array<const char*, RESISTANCES> RESIST_COLUMNS = {
	"resist_fire",
	"resist_air",
	"resist_water",
	"resist_earth",
	"resist_poison",
	"resist_body",
};
// The flat ones (ClassRow::flatResist).
constexpr std::array<std::pair<const char*, DamageType>, 3> FLAT_RESIST_COLUMNS = {{
	{"resist_mind", DamageType::Mind},
	{"resist_spirit", DamageType::Spirit},
	{"resist_dark", DamageType::Dark},
}};

// A skill by its id; none (with the error) for an unknown one.
std::optional<Skill> readSkill(TsvReader& r, const char* column, const std::string& id) {
	const auto it = std::ranges::find(SKILL_NAMES, id);
	if (id.empty() || it == SKILL_NAMES.end()) {
		r.error(column, "'" + id + "' is not a skill");
		return std::nullopt;
	}
	return static_cast<Skill>(it - SKILL_NAMES.begin());
}

std::vector<Skill> readSkills(TsvReader& r, const char* column) {
	std::vector<Skill> skills;
	for (const std::string& id : r.ids(column))
		if (const std::optional<Skill> s = readSkill(r, column, id))
			skills.push_back(*s);
	return skills;
}

// `BASE MIN-MAX`: the base within its range.
AttributeRange readAttributeRange(TsvReader& r, const char* column) {
	const std::string text = r.text(column);
	std::istringstream in(text);
	AttributeRange a;
	char dash = 0;
	std::string extra;
	if (!(in >> a.base >> a.min >> dash >> a.max) || dash != '-' || (in >> extra) || a.min < 0 ||
		a.max > MAX_ATTRIBUTE || a.base < a.min || a.base > a.max)
		r.error(
			column,
			"'" + text + "' is not BASE MIN-MAX with MIN <= BASE <= MAX <= " + std::to_string(MAX_ATTRIBUTE)
		);
	return a;
}

std::vector<TsvColumn> classColumns() {
	std::vector<TsvColumn> columns = {
		{"id", true},
		{"name", true},
		{"name_female"},
		{"tier", true},
		{"homeland"},
		{"from"},
		{"path"},
		{"bonus_points"},
		{"health"},
		{"health_gain"},
		{"mana"},
		{"mana_gain"},
		{"casting"},
		{"age"},
		{"skill_bonus"},
		{"skills_fixed"},
		{"skills_pick"},
	};
	for (const char* a : ATTRIBUTE_NAMES)
		columns.push_back({a});
	for (const char* name : RESIST_COLUMNS)
		columns.push_back({name});
	for (const auto& [name, type] : FLAT_RESIST_COLUMNS)
		columns.push_back({name});
	return columns;
}

// The tier 1 cells: the attributes, the pool, the starting skills.
void readCreation(TsvReader& r, ClassRow& c) {
	for (int a = 0; a < ATTRIBUTES; a++) {
		const char* column = ATTRIBUTE_NAMES[static_cast<size_t>(a)];
		if (c.tier == 1)
			c.attributes[static_cast<size_t>(a)] = readAttributeRange(r, column);
		else if (r.has(column))
			r.error(column, "only tier 1 has attributes");
	}
	if (c.tier > 1) {
		for (const char* column : {"homeland", "bonus_points", "skills_fixed", "skills_pick"})
			if (r.has(column))
				r.error(column, "only tier 1 has it");
		return;
	}
	// The homeland (plan class-homelands): one of HOMELAND_NAMES or any.
	constexpr std::array<const char*, HOMELANDS + 1> HOMELAND_CELLS = {"baltic", "germanic", "slavic", "any"};
	if (const int h = r.choice("homeland", HOMELAND_CELLS, -1); h < 0 && r.rowOk())
		r.error("homeland", "tier 1 needs it (baltic, germanic, slavic or any)");
	else if (h >= 0 && h < HOMELANDS)
		c.homeland = static_cast<Homeland>(h);
	c.bonusPoints = r.integer("bonus_points", 0, 1000, 0);
	c.fixedSkills = readSkills(r, "skills_fixed");
	c.pickSkills = readSkills(r, "skills_pick");
	if (c.fixedSkills.size() != STARTING_SKILLS)
		r.error("skills_fixed", "needs " + std::to_string(STARTING_SKILLS) + " skills");
	if (c.pickSkills.size() < STARTING_SKILLS)
		r.error("skills_pick", "needs at least " + std::to_string(STARTING_SKILLS) + " skills");
	for (Skill s : c.fixedSkills)
		if (std::ranges::contains(c.pickSkills, s))
			r.error("skills_pick", "'" + std::string(SKILL_NAMES[static_cast<size_t>(s)]) + "' is a fixed skill too");
}

// Health, mana, casting and resistances: a promoted row's empty cells take its `from` row's.
// `SKILL+N [SKILL+N]...` (plan tier3-perks): what the class adds to its skills.
std::array<int, SKILLS> readSkillBonus(TsvReader& r) {
	std::array<int, SKILLS> bonus{};
	std::istringstream words{std::string(r.cell("skill_bonus"))};
	for (std::string word; words >> word;) {
		const size_t plus = word.find('+');
		int n = 0;
		if (plus != std::string::npos) {
			const char* const end = word.data() + word.size();
			const auto [at, error] = std::from_chars(word.data() + plus + 1, end, n);
			if (error != std::errc{} || at != end)
				n = 0;
		}
		if (n < 1 || n > 100) {
			r.error("skill_bonus", "'" + word + "' is not SKILL+N");
			continue;
		}
		if (const std::optional<Skill> skill = readSkill(r, "skill_bonus", word.substr(0, plus)))
			bonus[static_cast<size_t>(*skill)] = n;
	}
	return bonus;
}

void readGains(TsvReader& r, ClassRow& c, const ClassRow* from) {
	const auto value = [&](const char* column, int fallback) {
		return from != nullptr && !r.has(column) ? fallback : r.integer(column, 0, 10000, 0);
	};
	if (from == nullptr)
		for (const char* column : {"health", "health_gain", "casting"})
			if (!r.has(column))
				r.error(column, "tier 1 needs it");
	c.health = value("health", from != nullptr ? from->health : 0);
	c.healthGain = value("health_gain", from != nullptr ? from->healthGain : 0);
	c.mana = value("mana", from != nullptr ? from->mana : 0);
	c.manaGain = value("mana_gain", from != nullptr ? from->manaGain : 0);
	c.casting = from != nullptr && !r.has("casting") ? from->casting
													 : static_cast<Casting>(r.choice("casting", CASTING_NAMES, 0));
	for (int s = 0; s < RESISTANCES; s++) {
		const char* column = RESIST_COLUMNS[static_cast<size_t>(s)];
		c.resist[static_cast<size_t>(s)] = from != nullptr && !r.has(column) ? from->resist[static_cast<size_t>(s)]
																			 : r.integer(column, 0, MAX_RESIST, 0);
	}
	if (from != nullptr)
		c.flatResist = from->flatResist;
	for (const auto& [column, type] : FLAT_RESIST_COLUMNS)
		if (r.has(column))
			c.flatResist[static_cast<size_t>(type)] = r.integer(column, 0, 100, 0);
	if (from != nullptr)
		c.skillBonus = from->skillBonus;
	if (r.has("skill_bonus"))
		c.skillBonus = readSkillBonus(r);
	if (from != nullptr && r.has("age"))
		r.error("age", "only tier 1 has it");
	c.age = from != nullptr ? from->age : r.integer("age", 1, 200, DEFAULT_AGE);
}

// --- skills.tsv ---

constexpr std::array<const char*, RANKS> RANK_TEXT_COLUMNS =
	{"rank_normal", "rank_expert", "rank_master", "rank_grandmaster"};
constexpr TsvColumn SKILL_COLUMNS[] = {
	{"id", true},
	{"name", true},
	{"group", true},
	{"text", true},
	{RANK_TEXT_COLUMNS[0], true},
	{RANK_TEXT_COLUMNS[1], true},
	{RANK_TEXT_COLUMNS[2], true},
	{RANK_TEXT_COLUMNS[3], true},
	{"start_item"}
};

// --- party_default.tsv ---

std::vector<TsvColumn> defaultPartyColumns() {
	std::vector<TsvColumn> columns = {
		{"name", true},
		{"class", true},
		{"portrait", false},
		{"skills", true},
		{"items", false},
		{"age", false},
		{"homeland", false}
	};
	for (const char* a : ATTRIBUTE_NAMES)
		columns.push_back({a, true});
	return columns;
}

} // namespace

std::vector<ClassRow> parseClasses(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	const std::vector<TsvColumn> columns = classColumns();
	TsvReader r(tsv, columns, errors);
	std::vector<ClassRow> rows;
	std::map<std::string, int, std::less<>> lines;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		ClassRow c;
		c.line = row.line;
		c.id = r.id("id");
		c.name = r.text("name");
		c.nameFemale = r.text("name_female");
		c.tier = r.integer("tier", 1, PROMOTION_TIERS, 1);
		c.from = r.id("from");
		c.path = static_cast<Path>(r.choice("path", PATH_NAMES, 0));
		const ClassRow* from = nullptr;
		if (c.tier == 1 && !c.from.empty())
			r.error("from", "a tier 1 class promotes from none");
		if (c.tier > 1) {
			const auto it = std::ranges::find(rows, c.from, &ClassRow::id);
			if (it == rows.end())
				r.error("from", "'" + c.from + "' is no class row above");
			else if (it->tier != c.tier - 1)
				r.error(
					"from",
					"'" + c.from + "' is tier " + std::to_string(it->tier) + ", not " + std::to_string(c.tier - 1)
				);
			else
				from = &*it;
		}
		if ((c.tier == PROMOTION_TIERS) != (c.path != Path::None))
			r.error("path", "tier " + std::to_string(PROMOTION_TIERS) + " and only it is light or dark");
		if (c.tier > 1 && from == nullptr)
			continue;
		readCreation(r, c);
		readGains(r, c, from);
		const auto [it, fresh] = lines.emplace(c.id, row.line);
		if (!fresh)
			r.error("id", "'" + c.id + "' again (first on line " + std::to_string(it->second) + ")");
		if (r.rowOk() && fresh)
			rows.push_back(std::move(c));
	}
	return rows;
}

std::vector<SkillRow> parseSkills(std::string_view text, std::vector<ClassRow>& classes, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	std::vector<TsvColumn> columns(std::begin(SKILL_COLUMNS), std::end(SKILL_COLUMNS));
	for (const ClassRow& c : classes)
		columns.push_back({c.id.c_str()});
	TsvReader r(tsv, columns, errors);
	std::vector<SkillRow> rows(SKILLS);
	std::array<int, SKILLS> lines{};
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const std::optional<Skill> skill = readSkill(r, "id", r.id("id"));
		if (!skill)
			continue;
		const auto index = static_cast<size_t>(*skill);
		if (lines[index] != 0) {
			r.error(
				"id",
				"'" + std::string(SKILL_NAMES[index]) + "' again (first on line " + std::to_string(lines[index]) + ")"
			);
			continue;
		}
		SkillRow s{
			*skill,
			r.text("name"),
			static_cast<SkillGroup>(r.choice("group", SKILL_GROUP_NAMES, 0)),
			r.text("text"),
			{},
			r.id("start_item"),
			row.line
		};
		for (size_t i = 0; i < RANKS; i++)
			s.rankText[i] = r.text(RANK_TEXT_COLUMNS[i]);
		for (ClassRow& c : classes) {
			const int rank = r.choice(c.id.c_str(), RANK_NAMES, -1);
			c.maxRank[index] = rank < 0 ? std::nullopt : std::optional(static_cast<Rank>(rank));
		}
		if (r.rowOk()) {
			lines[index] = row.line;
			rows[index] = std::move(s);
		}
	}
	for (int s = 1; s < SKILLS; s++)
		if (lines[static_cast<size_t>(s)] == 0 && r.headerOk())
			errors.addFile("no row for the skill '" + std::string(SKILL_NAMES[static_cast<size_t>(s)]) + "'");
	return rows;
}

void parseSkillRanks(std::string_view text, PartyTables& tables, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"id", true}, {"name", true}, {"level", true}, {"price", true}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::array<int, RANKS> lines{};
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const int rank = r.choice("id", RANK_NAMES, -1);
		if (rank < 0)
			continue;
		const auto i = static_cast<size_t>(rank);
		if (lines[i] != 0)
			r.error("id", "'" + std::string(RANK_NAMES[i]) + "' again");
		lines[i] = row.line;
		tables.rankName[i] = r.text("name");
		tables.rankLevel[i] = r.integer("level", 1, 1000, 1);
		tables.rankPrice[i] = r.integer("price", 0, 1000000, 0); // plan rank-trainers
	}
	for (size_t i = 0; i < RANKS && r.headerOk(); i++) {
		if (lines[i] == 0)
			errors.addFile("no row for the rank '" + std::string(RANK_NAMES[i]) + "'");
		else if (i > 0 && lines[i - 1] != 0 && tables.rankLevel[i] <= tables.rankLevel[i - 1])
			errors.add(lines[i], "level: not above " + std::string(RANK_NAMES[i - 1]) + "'s");
		else if (i > 0 && lines[i - 1] != 0 && tables.rankPrice[i] <= tables.rankPrice[i - 1])
			errors.add(lines[i], "price: not above " + std::string(RANK_NAMES[i - 1]) + "'s");
	}
}

std::array<PriceRange, LESSON_KINDS> parseLessonPrices(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"kind", true}, {"lowest", true}, {"base", true}, {"highest", true}};
	constexpr int MOST = 100'000;
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::array<PriceRange, LESSON_KINDS> prices{};
	std::array<int, LESSON_KINDS> lines{};
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const int kind = r.choice("kind", LESSON_KIND_NAMES, -1);
		if (kind < 0)
			continue;
		const auto i = static_cast<size_t>(kind);
		if (lines[i] != 0)
			r.error("kind", "'" + std::string(LESSON_KIND_NAMES[i]) + "' again");
		lines[i] = row.line;
		PriceRange& p = prices[i];
		p = {r.integer("lowest", 1, MOST, 1), r.integer("base", 1, MOST, 1), r.integer("highest", 1, MOST, 1)};
		if (r.rowOk() && (p.lowest > p.base || p.base > p.highest))
			r.error("base", "not between the lowest and the highest");
	}
	for (size_t i = 0; i < LESSON_KINDS && r.headerOk(); i++)
		if (lines[i] == 0)
			errors.addFile("no row for the lesson '" + std::string(LESSON_KIND_NAMES[i]) + "'");
	return prices;
}

std::vector<AwardRow> parseAwards(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"id", true}, {"kind", true}, {"text", true}, {"info"}, {"class"}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<AwardRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		AwardRow a;
		a.line = row.line;
		a.id = r.id("id");
		const int kind = r.choice("kind", AWARD_KIND_NAMES, -1);
		a.kind = static_cast<AwardKind>(std::max(kind, 0));
		a.text = r.text("text");
		a.info = r.text("info", a.text);
		a.classId = r.id("class");
		if (a.kind == AwardKind::Promotion && a.classId.empty())
			r.error("class", "a promotion names the class it promotes to");
		if (r.rowOk() && std::ranges::contains(rows, a.id, &AwardRow::id))
			r.error("id", "'" + a.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(a));
	}
	return rows;
}

std::vector<KnowledgeRow> parseKnowledge(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"id", true}, {"kind"}, {"start"}};
	constexpr std::array<const char*, HOMELANDS + 1> START_CELLS = {"baltic", "germanic", "slavic", "all"};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<KnowledgeRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		KnowledgeRow k;
		k.line = row.line;
		k.id = r.id("id");
		// The kinds before Skill: a new skill is no knowledge.
		const std::span<const char* const> kinds(LESSON_KIND_NAMES.data(), static_cast<size_t>(LessonKind::Skill));
		if (const int kind = r.choice("kind", kinds, -1); kind >= 0)
			k.kind = static_cast<LessonKind>(kind);
		for (const std::string& word : r.ids("start")) { // plan knowledge-per-person: homelands, or all
			const auto it = std::ranges::find(START_CELLS, word);
			if (it == START_CELLS.end())
				k.startClasses.push_back(word); // a class (plan foraging-knowledge): loadPartyTables checks it
			else if (*it == std::string_view("all"))
				k.start.fill(true);
			else
				k.start[static_cast<size_t>(it - START_CELLS.begin())] = true;
		}
		if (r.rowOk() && std::ranges::contains(rows, k.id, &KnowledgeRow::id))
			r.error("id", "'" + k.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(k));
	}
	return rows;
}

std::vector<ConditionRow> parseConditions(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {
		{"id", true},
		{"name", true},
		{"severity", true},
		{"colour", true},
		{"resist"},
		{"drain"},
		{"every"},
		{"fumble"},
		{"wears"},
	};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<ConditionRow> rows(CONDITIONS);
	std::array<int, CONDITIONS> lines{};
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const int id = r.choice("id", CONDITION_NAMES, -1);
		if (id < 0)
			continue;
		const auto i = static_cast<size_t>(id);
		if (lines[i] != 0) {
			r.error("id", "'" + std::string(CONDITION_NAMES[i]) + "' again");
			continue;
		}
		lines[i] = row.line;
		ConditionRow& c = rows[i];
		c.condition = static_cast<Condition>(id);
		c.line = row.line;
		c.name = r.text("name");
		c.severity = r.integer("severity", 0, 100, 0);
		const std::string colour = r.text("colour");
		unsigned rgb = 0;
		std::istringstream in(colour.size() == 7 && colour[0] == '#' ? colour.substr(1) : "x");
		if (!(in >> std::hex >> rgb) || !in.eof())
			r.error("colour", "'" + colour + "' is not #rrggbb");
		c.colour = {
			static_cast<float>((rgb >> 16U) & 255U) / 255.f,
			static_cast<float>((rgb >> 8U) & 255U) / 255.f,
			static_cast<float>(rgb & 255U) / 255.f
		};
		c.resist = static_cast<DamageType>(r.choice("resist", DAMAGE_TYPE_NAMES, 0));
		c.drain = r.integer("drain", 0, 100, 0);
		c.every = r.integer("every", 1, 100000, 0);
		c.fumble = r.integer("fumble", 0, 100, 0);
		c.wears = r.integer("wears", 1, 100000, 0);
		if ((c.drain > 0) != (c.every > 0))
			r.error("drain", "a drain needs its `every` minutes, and only it");
	}
	for (size_t i = 0; i < CONDITIONS && r.headerOk(); i++)
		if (lines[i] == 0)
			errors.addFile("no row for the condition '" + std::string(CONDITION_NAMES[i]) + "'");
	return rows;
}

std::vector<BonusStep> parseAttributeBonus(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"from", true}, {"bonus", true}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<BonusStep> steps;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const BonusStep step{r.integer("from", 0, MAX_ATTRIBUTE, 0), r.integer("bonus", -100, 100, 0)};
		if (steps.empty() && step.from != 0)
			r.error("from", "the first step is from 0");
		else if (!steps.empty() && step.from <= steps.back().from)
			r.error("from", "not above the step before");
		else if (!steps.empty() && step.bonus < steps.back().bonus)
			r.error("bonus", "below the step before");
		if (r.rowOk())
			steps.push_back(step);
	}
	if (steps.empty() && r.headerOk())
		errors.addFile("no steps");
	return steps;
}

std::optional<size_t> utf8Letters(std::string_view text) {
	size_t letters = 0;
	const std::string copy(text); // NUL-terminated for the reader
	for (size_t at = 0; at < copy.size();) {
		const Decoded d = decodeUtf8(copy.c_str() + at);
		if (d.codePoint == 0xFFFD && d.length == 1)
			return std::nullopt;
		at += static_cast<size_t>(d.length);
		letters++;
	}
	return letters;
}

bool isNameLetter(unsigned long codePoint) {
	if (codePoint >= ' ' && codePoint < 127)
		return true;
	return std::ranges::contains(LETTER_CODE_POINTS, codePoint);
}

std::vector<PortraitRow> parsePortraits(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"portrait", true}, {"sex", true}, {"people", false}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<std::optional<PortraitRow>> found(PORTRAITS);
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const int portrait = r.integer("portrait", 0, PORTRAITS - 1, 0);
		const int sex = r.choice("sex", SEX_NAMES, -1);
		const int people = r.choice("people", HOMELAND_NAMES, -1);
		if (sex < 0 && r.rowOk())
			r.error("sex", "none");
		else if (r.rowOk() && found[static_cast<size_t>(portrait)].has_value())
			r.error("portrait", std::to_string(portrait) + " again");
		if (r.rowOk() && sex >= 0)
			found[static_cast<size_t>(portrait)] = PortraitRow{
				static_cast<Sex>(sex),
				people >= 0 ? std::optional(static_cast<Homeland>(people)) : std::nullopt
			};
	}
	std::vector<PortraitRow> rows;
	for (size_t i = 0; i < found.size() && r.headerOk(); i++) {
		if (!found[i].has_value() && errors.all().empty())
			errors.addFile("no row for portrait " + std::to_string(i));
		rows.push_back(found[i].value_or(PortraitRow{}));
	}
	return rows;
}

std::vector<int> portraitOrder(const PartyTables& tables, Homeland homeland) {
	std::vector<int> order;
	auto add = [&](auto wanted) {
		for (size_t i = 0; i < tables.portraits.size(); i++)
			if (wanted(tables.portraits[i].people))
				order.push_back(static_cast<int>(i));
	};
	add([&](std::optional<Homeland> p) { return p == homeland; });
	for (int h = 0; h < HOMELANDS; h++)
		if (static_cast<Homeland>(h) != homeland)
			add([&](std::optional<Homeland> p) { return p == static_cast<Homeland>(h); });
	add([](std::optional<Homeland> p) { return !p.has_value(); });
	return order;
}

std::vector<NameRow> parseNames(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"name", true}, {"sex", true}, {"homeland", true}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<NameRow> names;
	std::array<std::array<size_t, HOMELANDS>, 2> count{}; // by sex, then homeland
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		NameRow n;
		n.line = row.line;
		n.name = r.text("name");
		const int sex = r.choice("sex", SEX_NAMES, -1);
		if (sex < 0 && r.rowOk())
			r.error("sex", "none");
		n.sex = static_cast<Sex>(std::max(sex, 0));
		const int homeland = r.choice("homeland", HOMELAND_NAMES, -1);
		if (homeland < 0 && r.rowOk())
			r.error("homeland", "none");
		n.homeland = static_cast<Homeland>(std::max(homeland, 0));
		if (const std::optional<size_t> letters = utf8Letters(n.name); !letters.has_value())
			r.error("name", "not valid UTF-8");
		else if (*letters > NAME_LETTERS)
			r.error("name", "'" + n.name + "' has more than " + std::to_string(NAME_LETTERS) + " letters");
		else
			for (size_t at = 0; at < n.name.size();) {
				const Decoded d = decodeUtf8(n.name.c_str() + at);
				if (!isNameLetter(d.codePoint)) {
					r.error("name", "'" + n.name + "' has a letter the name field cannot type");
					break;
				}
				at += static_cast<size_t>(d.length);
			}
		// Two lanes may each leave the same row (plan append-conflicts, .gitattributes).
		if (r.rowOk() && std::ranges::any_of(names, [&n](const NameRow& o) {
				return o.name == n.name && o.sex == n.sex && o.homeland == n.homeland;
			}))
			r.error("name", "'" + n.name + "' again");
		if (r.rowOk()) {
			count[static_cast<size_t>(n.sex)][static_cast<size_t>(n.homeland)]++;
			names.push_back(std::move(n));
		}
	}
	for (size_t s = 0; s < count.size() && r.headerOk(); s++)
		for (size_t h = 0; h < count[s].size(); h++)
			if (count[s][h] <= static_cast<size_t>(PARTY_SIZE))
				errors.addFile(
					std::string("too few ") + SEX_NAMES[s] + " " + HOMELAND_NAMES[h] +
					" names: " + std::to_string(count[s][h]) + ", at least " + std::to_string(PARTY_SIZE + 1)
				);
	return names;
}

std::vector<CreationChoice> parseDefaultParty(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	const std::vector<TsvColumn> columns = defaultPartyColumns();
	TsvReader r(tsv, columns, errors);
	std::vector<CreationChoice> rows;
	int index = 0;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		CreationChoice c;
		c.line = row.line;
		c.name = r.text("name");
		c.classId = r.id("class");
		c.portrait = r.integer("portrait", 0, PORTRAITS - 1, index % PORTRAITS); // none: the row's place
		c.age = r.integer("age", 0, 200, 0); // none: the class's
		c.homeland = static_cast<Homeland>(r.choice("homeland", HOMELAND_NAMES, 0)); // none: Baltic (a Fighter's)
		for (int a = 0; a < ATTRIBUTES; a++)
			c.attributes[static_cast<size_t>(a)] =
				r.integer(ATTRIBUTE_NAMES[static_cast<size_t>(a)], 0, MAX_ATTRIBUTE, 0);
		c.picks = readSkills(r, "skills");
		for (const MapLine& words : splitMapLines(r.cell("items")))
			c.items.insert(c.items.end(), words.words.begin(), words.words.end());
		index++;
		if (r.rowOk())
			rows.push_back(std::move(c));
	}
	if (rows.size() != PARTY_SIZE && r.headerOk())
		errors.addFile(std::to_string(rows.size()) + " characters, not " + std::to_string(PARTY_SIZE));
	return rows;
}

namespace {

std::optional<std::string> readText(const std::string& path, std::vector<std::string>& errors) {
	std::ifstream in(path);
	if (!in) {
		errors.push_back("cannot read " + path);
		return std::nullopt;
	}
	std::stringstream text;
	text << in.rdbuf();
	return text.str();
}

void keep(std::vector<std::string>& all, const MapErrors& errors) {
	all.insert(all.end(), errors.all().begin(), errors.all().end());
}

// Across classes.tsv and skills.tsv: a starting skill the class can learn, a promotion's ranks not below its class's.
void checkClasses(const PartyTables& tables, MapErrors& errors) {
	for (const ClassRow& c : tables.classes) {
		for (const std::vector<Skill>* list : {&c.fixedSkills, &c.pickSkills})
			for (Skill s : *list)
				if (!c.maxRank[static_cast<size_t>(s)])
					errors.add(
						c.line,
						"skills: '" + std::string(SKILL_NAMES[static_cast<size_t>(s)]) +
							"' is not one the class can learn (skills.tsv)"
					);
		const ClassRow* from = c.tier > 1 ? tables.classRow(c.from) : nullptr;
		if (from == nullptr)
			continue;
		for (int s = 1; s < SKILLS; s++) {
			const auto i = static_cast<size_t>(s);
			const std::optional<Rank> was = from->maxRank[i], now = c.maxRank[i];
			if (was.has_value() && (!now.has_value() || now.value() < was.value()))
				errors.add(
					c.line,
					"skills.tsv: '" + std::string(SKILL_NAMES[i]) + "' ranks lower than in '" + from->id +
						"' it promotes from"
				);
		}
	}
}

} // namespace

std::optional<PartyTables> loadPartyTables(const std::string& dir, std::vector<std::string>& errors) {
	const size_t before = errors.size();
	PartyTables tables;
	const auto load = [&](const char* file, const auto& parse) {
		const std::string path = dir + "/" + file;
		const std::optional<std::string> text = readText(path, errors);
		if (!text)
			return;
		MapErrors fileErrors(path);
		parse(*text, fileErrors);
		keep(errors, fileErrors);
	};
	load("classes.tsv", [&](std::string_view t, MapErrors& e) { tables.classes = parseClasses(t, e); });
	load("skills.tsv", [&](std::string_view t, MapErrors& e) { tables.skills = parseSkills(t, tables.classes, e); });
	load("skill_ranks.tsv", [&](std::string_view t, MapErrors& e) { parseSkillRanks(t, tables, e); });
	load("lesson_prices.tsv", [&](std::string_view t, MapErrors& e) { tables.lessonPrices = parseLessonPrices(t, e); });
	load("conditions.tsv", [&](std::string_view t, MapErrors& e) { tables.conditions = parseConditions(t, e); });
	load("attribute_bonus.tsv", [&](std::string_view t, MapErrors& e) {
		tables.bonusSteps = parseAttributeBonus(t, e);
	});
	load("party_default.tsv", [&](std::string_view t, MapErrors& e) { tables.defaultParty = parseDefaultParty(t, e); });
	load("portraits.tsv", [&](std::string_view t, MapErrors& e) { tables.portraits = parsePortraits(t, e); });
	load("names.tsv", [&](std::string_view t, MapErrors& e) { tables.names = parseNames(t, e); });
	load("awards.tsv", [&](std::string_view t, MapErrors& e) { tables.awards = parseAwards(t, e); });
	load("knowledge.tsv", [&](std::string_view t, MapErrors& e) { tables.knowledge = parseKnowledge(t, e); });
	load("quests.tsv", [&](std::string_view t, MapErrors& e) { tables.quests = parseQuests(t, e); }); // village-quests
	load("shops.tsv", [&](std::string_view t, MapErrors& e) { tables.shops = parseShops(t, e); }); // village-shops
	load("hirelings.tsv", [&](std::string_view t, MapErrors& e) { tables.hirelings = parseHirelings(t, e); });
	load("fort.tsv", [&](std::string_view t, MapErrors& e) { tables.fort = parseFort(t, e); }); // plan fort-buildings
	load("bounties.tsv", [&](std::string_view t, MapErrors& e) { tables.bounties = parseBounties(t, e); });
	load("turns.tsv", [&](std::string_view t, MapErrors& e) { tables.turns = parseTurns(t, e); }); // plan saturn-signs
	if (errors.size() != before)
		return std::nullopt;
	for (CreationChoice& choice : tables.defaultParty) // the sex is the portrait's
		choice.sex = tables.portraits[static_cast<size_t>(choice.portrait)].sex;
	MapErrors classErrors(dir + "/classes.tsv");
	checkClasses(tables, classErrors);
	keep(errors, classErrors);
	MapErrors awardErrors(dir + "/awards.tsv");
	for (const AwardRow& a : tables.awards)
		if (!a.classId.empty() && tables.classRow(a.classId) == nullptr)
			awardErrors.add(a.line, "class: no class '" + a.classId + "' in classes.tsv");
		else if ((a.kind == AwardKind::Knowledge || a.kind == AwardKind::Guild) && tables.knowledgeRow(a.id) == nullptr)
			awardErrors.add(a.line, "a knowledge or guild without its row in knowledge.tsv");
	keep(errors, awardErrors);
	MapErrors knowledgeErrors(dir + "/knowledge.tsv");
	for (const KnowledgeRow& k : tables.knowledge) {
		if (const AwardRow* a = tables.award(k.id);
			a == nullptr || (a->kind != AwardKind::Knowledge && a->kind != AwardKind::Guild))
			knowledgeErrors.add(
				k.line,
				"id: no knowledge or guild award '" + k.id + "' in awards.tsv (its name and text)"
			);
		else if ((a->kind == AwardKind::Guild) != (k.kind == LessonKind::Membership))
			knowledgeErrors.add(k.line, "kind: a guild award's row, and only it, is a membership");
		for (const std::string& c : k.startClasses)
			if (const ClassRow* row = tables.classRow(c); row == nullptr || row->tier != 1)
				knowledgeErrors.add(
					k.line,
					"start: '" + c + "' is not baltic, germanic, slavic, all or a tier 1 class in classes.tsv"
				);
	}
	keep(errors, knowledgeErrors);
	MapErrors questErrors(dir + "/quests.tsv");
	for (const QuestRow& q : tables.quests)
		if (const AwardRow* a = tables.award(q.award); a == nullptr || a->kind != AwardKind::Quest)
			questErrors.add(q.line, "award: no quest award '" + q.award + "' in awards.tsv");
	for (const QuestRow& q : tables.quests) { // plan promotion-quests
		if (q.promote.empty())
			continue;
		if (const ClassRow* to = tables.classRow(q.promote); to == nullptr || to->tier != 2)
			questErrors.add(q.line, "promote: '" + q.promote + "' is not a tier 2 class in classes.tsv");
		for (const Path path : {Path::Light, Path::Dark}) { // the same row on both, or one for each (plan path-choice)
			const ClassRow* to = promotionOf(tables, q, path);
			if (to == nullptr) {
				if (q.promoteByPath)
					questErrors.add(
						q.line,
						"promote: no tier 3 class after '" + q.promote + "' on " + pathName(path) + " in classes.tsv"
					);
				continue;
			}
			if (path == Path::Dark && !q.promoteByPath)
				break;
			for (const std::string& id : {"promotion_" + to->id, "honorary_" + to->id})
				if (const AwardRow* a = tables.award(id);
					a == nullptr || a->kind != AwardKind::Promotion || a->classId != to->id)
					questErrors.add(q.line, "promote: no promotion award '" + id + "' in awards.tsv");
		}
	}
	keep(errors, questErrors);
	MapErrors turnErrors(dir + "/turns.tsv"); // plan saturn-signs
	checkTurns(tables, turnErrors);
	keep(errors, turnErrors);
	MapErrors partyErrors(dir + "/party_default.tsv");
	for (const CreationChoice& choice : tables.defaultParty)
		for (const std::string& e : creationErrors(tables, choice))
			partyErrors.add(choice.line, e);
	keep(errors, partyErrors);
	if (errors.size() != before)
		return std::nullopt;
	return tables;
}
