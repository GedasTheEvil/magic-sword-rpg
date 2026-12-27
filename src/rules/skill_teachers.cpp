#include "skill_teachers.h"

#include "character_stats.h"
#include "knowledge.h"
#include "shops.h"
#include "../core/paths.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "class_row.h"
#include "party_tables.h"
#include "shop_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>
#include <iterator>

std::vector<Skill> skillsTaught(const Tables& tables, const Talk* talk, const ShopRow* shop) {
	std::vector<Skill> taught;
	if (talk != nullptr)
		for (const SkillTeaching& t : talk->skills)
			taught.push_back(t.skill);
	if (!taught.empty() || shop == nullptr)
		return taught;
	for (const auto& [id, n] : shop->stock)
		if (const ItemRow* item = tables.item(id);
			item != nullptr && item->skill != Skill::None && !std::ranges::contains(taught, item->skill))
			taught.push_back(item->skill);
	return taught;
}

std::vector<Skill> skillsOffered(const PartyTables& tables, const Character& c, const std::vector<Skill>& taught) {
	std::vector<Skill> offered;
	const ClassRow* row = tables.classRow(c.classId);
	std::ranges::copy_if(taught, std::back_inserter(offered), [&](Skill s) {
		return row != nullptr && row->maxRank[static_cast<size_t>(s)].has_value();
	});
	return offered;
}

int learnerPrice(const PartyTables& tables, const Character& c, Skill skill, int reputation) {
	return askingPrice(tables.skill(skill).learnPrice, priceTerms(c, Tongue::Shared, reputation));
}

SkillLearnCheck canLearnSkill(
	const PartyTables& tables,
	const Party& party,
	int member,
	Skill skill,
	const ShopRow* shop,
	int reputation
) {
	if (member < 0 || member >= PARTY_SIZE)
		return SkillLearnCheck::NoOne;
	const Character& c = party.members[static_cast<size_t>(member)];
	if (!conscious(c))
		return SkillLearnCheck::Unable;
	if (skillsOffered(tables, c, {skill}).empty())
		return SkillLearnCheck::ClassCannot;
	if (c.skill(skill).level > 0)
		return SkillLearnCheck::Known;
	if (shop != nullptr && !shop->guild.empty() && !knows(c, shop->guild))
		return SkillLearnCheck::NotMember;
	if (party.gold < learnerPrice(tables, c, skill, reputation))
		return SkillLearnCheck::Gold;
	return SkillLearnCheck::Ok;
}

SkillLesson learnSkill(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	Skill skill,
	const ShopRow* shop,
	int reputation
) {
	const SkillLearnCheck check = canLearnSkill(partyTables, party, member, skill, shop, reputation);
	if (check == SkillLearnCheck::NoOne)
		return {check, "No one to teach"};
	Character& c = party.members[static_cast<size_t>(member)];
	const std::string& name = partyTables.skill(skill).name;
	const int price = learnerPrice(partyTables, c, skill, reputation);
	switch (check) {
	case SkillLearnCheck::Ok:
		party.gold -= price;
		giveSkill(partyTables, c, skill, Rank::Normal);
		updateMaxima(tables, partyTables, c);
		return {check, std::format("{} learns {} for {} gold", c.name, name, price)};
	case SkillLearnCheck::Unable:
		return {check, std::format("{} cannot learn now", c.name)};
	case SkillLearnCheck::ClassCannot:
		return {check, std::format("{} cannot learn {}", c.name, name)};
	case SkillLearnCheck::Known:
		return {check, std::format("{} knows {} already", c.name, name)};
	case SkillLearnCheck::NotMember:
		return {check, notMemberText(partyTables, *shop, c)};
	case SkillLearnCheck::Gold:
		return {check, std::format("Learning {} costs {} gold: the party has {}", name, price, party.gold)};
	case SkillLearnCheck::NoOne:
		break;
	}
	return {};
}

std::string
learnSkillTitle(const PartyTables& tables, const Character& c, Skill skill, SkillLearnCheck check, int reputation) {
	const std::string& name = tables.skill(skill).name;
	switch (check) {
	case SkillLearnCheck::Ok:
	case SkillLearnCheck::Gold:
		return std::format("Learn {} for {}", name, learnerPrice(tables, c, skill, reputation));
	case SkillLearnCheck::Known:
		return std::format("{} knows {}", c.name, name);
	case SkillLearnCheck::NotMember:
		return c.name + " is not a member";
	case SkillLearnCheck::Unable:
		return c.name + " cannot learn now";
	case SkillLearnCheck::ClassCannot:
	case SkillLearnCheck::NoOne:
		break;
	}
	return std::format("{} cannot learn {}", c.name, name);
}

void checkSkillTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	for (const auto& [id, t] : talk)
		for (const SkillTeaching& teach : t.skills)
			if (tables.skill(teach.skill).learnPrice < 1)
				errors.push_back(
					std::format(
						"{}:{}: learn: '{}' has no learn_price in skills.tsv",
						Paths::find(talkDir, id + ".txt"),
						teach.line,
						SKILL_NAMES[static_cast<size_t>(teach.skill)]
					)
				);
}
