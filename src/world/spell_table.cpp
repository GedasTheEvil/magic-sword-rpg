// The spells table (plan magic-normal-spells, design.md Magic): content/tables/spells.tsv into SpellRow (tables.h).

#include "tables.h"
#include "tsv.h"
#include "spell_row.h"
#include "rule_names.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr TsvColumn SPELL_COLUMNS[] = {
	{"id", true},
	{"name", true},
	{"school", true},
	{"rank"},
	{"mana", true},
	{"recovery", true},
	{"target", true},
	{"party_from"},
	{"effect", true},
	{"condition"},
	{"amount"},
	{"size"},
	{"length"},
	{"text", true},
	{"icon"},
};

// The cell's words: one for every rank, or one a rank; none (empty) when it is neither.
std::vector<std::string> rankWords(std::string_view cell) {
	std::istringstream in{std::string(cell)};
	std::vector<std::string> words;
	for (std::string w; in >> w;)
		words.push_back(w);
	if (words.size() == 1)
		words.assign(RANKS, words[0]);
	if (words.size() != static_cast<size_t>(RANKS))
		words.clear();
	return words;
}

// `text` split at ':' into its parts.
std::vector<std::string_view> parts(std::string_view text) {
	std::vector<std::string_view> out;
	size_t from = 0;
	for (size_t at = text.find(':'); at != std::string_view::npos; at = text.find(':', from)) {
		out.push_back(text.substr(from, at - from));
		from = at + 1;
	}
	out.push_back(text.substr(from));
	return out;
}

std::optional<int> whole(std::string_view text) {
	int value = 0;
	const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (ec != std::errc{} || end != text.data() + text.size())
		return std::nullopt;
	return value;
}

std::optional<float> real(std::string_view text) {
	float value = 0.f;
	const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (ec != std::errc{} || end != text.data() + text.size())
		return std::nullopt;
	return value;
}

// Whether a spell of this effect may bring a monster condition beside its damage (plan monster-conditions): those that
// roll their damage monster by monster, or fly at one.
bool mayAfflict(SpellEffect effect) {
	return effect == SpellEffect::Afflict || effect == SpellEffect::AfflictAll || effect == SpellEffect::Bolt ||
		   effect == SpellEffect::Burst || effect == SpellEffect::Ring || effect == SpellEffect::Cone ||
		   effect == SpellEffect::Tremor;
}

// The cell `condition`: a cure's the character's condition it cures (plan fight-damage-paths); an affliction's or a
// damage spell's the monster's condition it brings (plan monster-conditions).
void readCondition(TsvReader& r, SpellRow& s) {
	if (mayAfflict(s.effect)) {
		const int brings = r.choice("condition", MONSTER_CONDITION_IDS, -1);
		if (brings >= static_cast<int>(MonsterCondition::Slowed))
			s.afflicts = static_cast<MonsterCondition>(brings);
		else if (brings >= 0)
			r.error("condition", "no spell brings this one");
		else if (s.effect == SpellEffect::Afflict || s.effect == SpellEffect::AfflictAll)
			r.error("condition", "an affliction needs the monster condition it brings");
		return;
	}
	const int condition = r.choice("condition", CONDITION_NAMES, -1);
	if (s.effect == SpellEffect::Cure && condition <= 0)
		r.error("condition", "a cure needs the condition it cures (not good)");
	else if (s.effect != SpellEffect::Cure && condition >= 0)
		r.error("condition", "only for a cure, or a spell that hurts monsters");
	else if (condition > 0)
		s.condition = static_cast<Condition>(condition);
}

constexpr const char* RANK_CELL = "four values apart by spaces (normal expert master grandmaster), or one for all";

} // namespace

std::optional<SpellAmount> parseSpellAmount(std::string_view text) {
	if (text == "-")
		return SpellAmount{};
	const std::vector<std::string_view> p = parts(text);
	if (p.size() > 3)
		return std::nullopt;
	SpellAmount a;
	a.set = true;
	const std::optional<Dice> base = parseDice(p[0]);
	if (!base || base->min() < 0)
		return std::nullopt;
	a.base = *base;
	if (p.size() > 1) {
		const std::optional<Dice> perLevel = parseDice(p[1]);
		if (!perLevel || perLevel->min() < 0)
			return std::nullopt;
		a.perLevel = *perLevel;
	}
	if (p.size() > 2) {
		const std::optional<int> percent = whole(p[2]);
		if (!percent || *percent < 0 || *percent > 100)
			return std::nullopt;
		a.percent = *percent;
	}
	return a;
}

std::optional<SpellLength> parseSpellLength(std::string_view text) {
	if (text == "-")
		return SpellLength{};
	const std::vector<std::string_view> p = parts(text);
	if (p.size() != 2)
		return std::nullopt;
	const std::optional<int> minutes = whole(p[0]), perLevel = whole(p[1]);
	if (!minutes || !perLevel || *minutes < 0 || *perLevel < 0 || *minutes + *perLevel == 0)
		return std::nullopt;
	return SpellLength{true, *minutes, *perLevel};
}

std::vector<SpellRow> parseSpells(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, SPELL_COLUMNS, errors);
	std::vector<SpellRow> rows;
	std::map<std::string, int> seen;
	std::map<Skill, int> perSchool; // the spellbook's grid holds SPELLBOOK_SLOTS of a school
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		SpellRow s;
		s.line = row.line;
		s.id = r.id("id");
		s.name = r.text("name");
		const int school = r.choice("school", SKILL_NAMES, 0);
		s.school = static_cast<Skill>(school);
		if (school > 0 && (schoolIndex(s.school) < 0 || schoolIndex(s.school) >= MAGIC_SCHOOLS))
			r.error("school", "'" + std::string(SKILL_NAMES[static_cast<size_t>(school)]) + "' is not a magic school");
		s.rank = static_cast<Rank>(r.choice("rank", RANK_NAMES, 0));
		s.mana = r.integer("mana", 0, 1000, 0);
		const std::vector<std::string> recovery = rankWords(r.cell("recovery"));
		if (recovery.empty())
			r.error("recovery", RANK_CELL);
		for (size_t k = 0; k < recovery.size(); k++) {
			const std::optional<float> seconds = real(recovery[k]);
			if (!seconds || *seconds <= 0.f || *seconds > 60.f)
				r.error("recovery", "'" + recovery[k] + "' is not seconds above 0");
			else
				s.recovery[k] = *seconds;
		}
		s.target = static_cast<SpellTarget>(r.choice("target", SPELL_TARGET_NAMES, 0));
		if (const int from = r.choice("party_from", RANK_NAMES, -1); from >= 0) {
			s.partyFrom = static_cast<Rank>(from);
			if (s.target != SpellTarget::Character)
				r.error("party_from", "only for a character spell");
		}
		s.effect = static_cast<SpellEffect>(r.choice("effect", SPELL_EFFECT_NAMES, 0));
		readCondition(r, s);
		if (r.has("amount")) {
			const std::vector<std::string> words = rankWords(r.cell("amount"));
			if (words.empty())
				r.error("amount", RANK_CELL);
			for (size_t k = 0; k < words.size(); k++)
				if (const std::optional<SpellAmount> a = parseSpellAmount(words[k]))
					s.amount[k] = *a;
				else
					r.error("amount", "'" + words[k] + "' is not BASE:PER_LEVEL[:PERCENT] (dice, 0 or more) or -");
		}
		if (r.has("size")) {
			const std::vector<std::string> words = rankWords(r.cell("size"));
			if (words.empty())
				r.error("size", RANK_CELL);
			for (size_t k = 0; k < words.size(); k++) {
				if (words[k] == "-")
					continue;
				if (const std::optional<float> size = real(words[k]); size && *size > 0.f)
					s.size[k] = size;
				else
					r.error("size", "'" + words[k] + "' is not a number above 0 or -");
			}
		}
		if (r.has("length")) {
			const std::vector<std::string> words = rankWords(r.cell("length"));
			if (words.empty())
				r.error("length", RANK_CELL);
			for (size_t k = 0; k < words.size(); k++)
				if (const std::optional<SpellLength> l = parseSpellLength(words[k]))
					s.length[k] = *l;
				else
					r.error("length", "'" + words[k] + "' is not MINUTES:PER_LEVEL (game minutes) or -");
		}
		if (s.afflicts) // plan monster-conditions: how long, at every rank it is cast at
			for (size_t k = static_cast<size_t>(s.rank); k < s.length.size(); k++)
				if (!s.length[k].set)
					r.error("length", "a spell that brings a condition needs its length from its rank up");
		s.text = r.text("text");
		s.icon = r.id("icon", s.id);
		if (!r.rowOk())
			continue;
		if (const auto [it, fresh] = seen.emplace(s.id, s.line); !fresh) {
			r.error("id", "'" + s.id + "' again (first on line " + std::to_string(it->second) + ")");
			continue;
		}
		if (++perSchool[s.school] > SPELLBOOK_SLOTS) {
			r.error(
				"school",
				std::format(
					"more than {} spells of this school: the spellbook's grid holds {}",
					SPELLBOOK_SLOTS,
					SPELLBOOK_SLOTS
				)
			);
			continue;
		}
		rows.push_back(std::move(s));
	}
	return rows;
}
