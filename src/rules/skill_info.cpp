#include "skill_info.h"
#include "character.h"
#include "class_row.h"
#include "party_tables.h"
#include <algorithm>
#include <format>
#include <string_view>

namespace {

bool reaches(const ClassRow& row, Skill skill, Rank rank) {
	const std::optional<Rank> max = row.maxRank[static_cast<size_t>(skill)];
	return max.has_value() && *max >= rank;
}

// Whether `row` promotes from the class `id`, directly or over a tier between.
bool promotesFrom(const PartyTables& tables, const ClassRow& row, std::string_view id) {
	for (const ClassRow* r = &row; r != nullptr && r->tier > 1; r = tables.classRow(r->from))
		if (r->from == id)
			return true;
	return false;
}

} // namespace

RankReach rankReach(const PartyTables& tables, const Character& c, Skill skill, Rank rank, Path path) {
	const ClassRow* own = tables.classRow(c.classId);
	if (own == nullptr)
		return RankReach::Never;
	if (reaches(*own, skill, rank))
		return RankReach::Open;
	const bool later = std::ranges::any_of(tables.classes, [&](const ClassRow& row) {
		const bool closed = path != Path::None && row.path != Path::None && row.path != path; // the other path's
		return !closed && reaches(row, skill, rank) && promotesFrom(tables, row, own->id);
	});
	return later ? RankReach::Promotion : RankReach::Never;
}

SkillInfoBox skillInfoBox(const PartyTables& tables, const Character& c, Skill skill, Path path) {
	constexpr std::array<const char*, RANKS> LABELS = {"Normal", "Expert", "Master", "Grand"}; // MM8's
	const SkillRow& row = tables.skill(skill);
	SkillInfoBox box{.name = row.name, .description = row.text, .ranks = {}, .bonus = {}};
	for (size_t i = 0; i < box.ranks.size(); i++)
		box.ranks[i] = {LABELS[i], row.rankText[i], rankReach(tables, c, skill, static_cast<Rank>(i), path)};
	if (const int bonus = c.skill(skill).level - c.baseSkill(skill).level; bonus != 0)
		box.bonus = std::format("Bonus: {:+}", bonus);
	return box;
}

std::optional<SkillInfoBox>
lessonInfo(const PartyTables& tables, const Character& c, const TalkOption& option, Path path) {
	if (option.kind != TalkOption::Kind::Skill && option.kind != TalkOption::Kind::Rank)
		return std::nullopt;
	const std::string_view id = std::string_view(option.id).substr(0, option.id.find(':')); // a rank's: "fire:expert"
	const auto at = std::ranges::find(SKILL_NAMES, id);
	if (at == SKILL_NAMES.end())
		return std::nullopt;
	return skillInfoBox(tables, c, static_cast<Skill>(at - SKILL_NAMES.begin()), path);
}
