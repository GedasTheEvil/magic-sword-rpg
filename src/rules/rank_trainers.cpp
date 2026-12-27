#include "rank_trainers.h"

#include "character_stats.h"
#include "knowledge.h"
#include "../world/rule_names.h"
#include "class_row.h"
#include "party_path.h"
#include "party_tables.h"
#include "shop_row.h"
#include <algorithm>
#include <format>
#include <iterator>
#include <optional>
#include <utility>

namespace {

std::optional<Rank> classMaximum(const PartyTables& tables, const Character& c, Skill skill) {
	const ClassRow* row = tables.classRow(c.classId);
	return row != nullptr ? row->maxRank[static_cast<size_t>(skill)] : std::nullopt;
}

// "an expert", "a master": the rank's id is the word.
std::string withArticle(Rank rank) {
	return std::string(rank == Rank::Expert ? "an " : "a ") + RANK_NAMES[static_cast<size_t>(rank)];
}

} // namespace

std::vector<RankTeaching> ranksOffered(const PartyTables& tables, const Character& c, const Talk* talk) {
	std::vector<RankTeaching> offered;
	if (talk != nullptr)
		std::ranges::copy_if(talk->ranks, std::back_inserter(offered), [&](const RankTeaching& t) {
			return classMaximum(tables, c, t.skill).has_value();
		});
	return offered;
}

std::string rankId(const RankTeaching& lesson) {
	return std::format(
		"{}:{}",
		SKILL_NAMES[static_cast<size_t>(lesson.skill)],
		RANK_NAMES[static_cast<size_t>(lesson.rank)]
	);
}

int rankPrice(const PartyTables& tables, Rank rank) { return tables.rankPrice[static_cast<size_t>(rank)]; }

Path lessonPath(const RankTeaching& lesson) {
	if (lesson.skill == Skill::Light)
		return Path::Light;
	if (lesson.skill == Skill::Dark)
		return Path::Dark;
	if (lesson.skill < Skill::Fire || lesson.skill > Skill::Dark || lesson.rank < Rank::Master)
		return Path::None;
	if (lesson.rank == Rank::Master)
		return lesson.path;
	return lesson.skill < Skill::Spirit ? Path::Dark : Path::Light;
}

RankLearnCheck canLearnRank(
	const PartyTables& tables,
	const Party& party,
	int member,
	const RankTeaching& lesson,
	const ShopRow* shop
) {
	if (member < 0 || member >= PARTY_SIZE)
		return RankLearnCheck::NoOne;
	const Character& c = party.members[static_cast<size_t>(member)];
	if (!conscious(c))
		return RankLearnCheck::Unable;
	const SkillLevel known = c.baseSkill(lesson.skill); // the class's bonus counts for no rank (plan tier3-perks)
	const std::optional<Rank> max = classMaximum(tables, c, lesson.skill);
	if (!max || *max < lesson.rank)
		return RankLearnCheck::ClassCannot;
	if (known.level > 0 && known.rank >= lesson.rank)
		return RankLearnCheck::Has;
	if (shop != nullptr && !shop->guild.empty() && !knows(c, shop->guild))
		return RankLearnCheck::NotMember;
	if (known.level < 1)
		return RankLearnCheck::NotKnown;
	if (std::to_underlying(known.rank) + 1 < std::to_underlying(lesson.rank))
		return RankLearnCheck::RankBefore;
	if (const Path path = lessonPath(lesson); path != Path::None && party.path != path)
		return party.path == Path::None ? RankLearnCheck::Path : RankLearnCheck::OtherPath;
	// The class and the rank before are fine: only the level is left to refuse.
	if (canRaiseRank(tables, *tables.classRow(c.classId), lesson.skill, known) != RankCheck::Ok)
		return RankLearnCheck::Level;
	if (party.gold < rankPrice(tables, lesson.rank))
		return RankLearnCheck::Gold;
	return RankLearnCheck::Ok;
}

RankLesson learnRank(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const RankTeaching& lesson,
	const ShopRow* shop
) {
	const RankLearnCheck check = canLearnRank(partyTables, party, member, lesson, shop);
	if (check == RankLearnCheck::NoOne)
		return {check, "No one to teach"};
	Character& c = party.members[static_cast<size_t>(member)];
	if (check != RankLearnCheck::Ok)
		return {check, learnRankTitle(partyTables, c, lesson, check)};
	const int price = rankPrice(partyTables, lesson.rank);
	party.gold -= price;
	c.skills[static_cast<size_t>(lesson.skill)].rank = lesson.rank;
	updateMaxima(tables, partyTables, c);
	return {
		check,
		std::format(
			"{} becomes {} in {} for {} gold",
			c.name,
			withArticle(lesson.rank),
			partyTables.skill(lesson.skill).name,
			price
		)
	};
}

std::string
learnRankTitle(const PartyTables& tables, const Character& c, const RankTeaching& lesson, RankLearnCheck check) {
	const std::string& skill = tables.skill(lesson.skill).name;
	const auto rank = static_cast<size_t>(lesson.rank);
	switch (check) {
	case RankLearnCheck::Ok:
	case RankLearnCheck::Gold:
		return std::format("{} {} for {}", tables.rankName[rank], skill, rankPrice(tables, lesson.rank));
	case RankLearnCheck::ClassCannot:
		if (const ClassRow* row = tables.classRow(c.classId))
			return std::format("No {} is {} in {}", className(*row, c.sex), withArticle(lesson.rank), skill);
		break;
	case RankLearnCheck::Has:
		return std::format("{} is {} in {}", c.name, withArticle(c.skill(lesson.skill).rank), skill);
	case RankLearnCheck::NotMember:
		return c.name + " is not a member";
	case RankLearnCheck::NotKnown:
		return std::format("{} does not know {}", c.name, skill);
	case RankLearnCheck::RankBefore:
		return std::format("{} is no {} in {}", c.name, RANK_NAMES[rank - 1], skill);
	case RankLearnCheck::Path:
		return std::format("{} {}: not before the party chooses its path", tables.rankName[rank], skill);
	case RankLearnCheck::OtherPath:
		return std::format("{} {}: only on {}", tables.rankName[rank], skill, pathName(lessonPath(lesson)));
	case RankLearnCheck::Level:
		return std::format("{} needs {} level {}", tables.rankName[rank], skill, tables.rankLevel[rank]);
	case RankLearnCheck::Unable:
	case RankLearnCheck::NoOne:
		break;
	}
	return c.name + " cannot learn now";
}
