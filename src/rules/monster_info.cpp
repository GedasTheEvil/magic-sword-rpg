#include "monster_info.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/tsv.h"
#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace {

std::string capitalised(const char* name) {
	std::string s = name;
	if (!s.empty() && s[0] >= 'a' && s[0] <= 'z')
		s[0] = static_cast<char>(s[0] - 'a' + 'A');
	return s;
}

} // namespace

const std::vector<DamageType>& resistanceOrder() {
	static const std::vector<DamageType> ORDER = {
		DamageType::Fire,
		DamageType::Air,
		DamageType::Water,
		DamageType::Earth,
		DamageType::Mind,
		DamageType::Spirit,
		DamageType::Body,
		DamageType::Light,
		DamageType::Dark,
		DamageType::Poison,
		DamageType::Physical,
	};
	return ORDER;
}

std::string resistanceText(int percent) {
	if (percent >= IMMUNE)
		return "Immune";
	if (percent < 0)
		return std::format("Weak, +{} %", -percent);
	if (percent == 0)
		return "0";
	return std::format("{} %", percent);
}

MonsterInfo monsterInfo(
	const MonsterRow& row,
	const std::string& name,
	int health,
	std::vector<std::string> effects,
	const MonsterHour& hour
) {
	const MonsterStrength now = strengthAt(row, hour);
	MonsterInfo info;
	info.name = name;
	info.health = std::max(health, 0);
	info.healthMax = std::max(row.hp, 1);
	info.effects = std::move(effects);
	info.numbers = {
		{"Hit points", std::format("{} / {}", info.health, row.hp)},
		{"Armour class", std::to_string(row.armour)},
		{"Attack", std::to_string(now.attack)},
		{"Damage", diceText(now.damage)},
		{"Spell", row.casts() ? row.shotName : "None"},
	};
	if (row.casts()) // plan monster-spells
		info.numbers.push_back(
			{"Spell damage",
			 std::format("{} {}", diceText(now.shot), DAMAGE_TYPE_NAMES[static_cast<size_t>(row.shotType)])}
		);
	else if (row.shotRange > 0.f) // plan village-guards: under its damage
		info.numbers.insert(info.numbers.end() - 1, {"Shot", diceText(now.shot)});
	if (row.stronger.when != HourOf::Never)
		info.numbers.push_back({"Stronger", hoursText(row.stronger.when)});
	if (row.weaker.when != HourOf::Never)
		info.numbers.push_back({"Weaker", hoursText(row.weaker.when)});
	for (const DamageType t : resistanceOrder())
		info.resistances.push_back(
			{capitalised(DAMAGE_TYPE_NAMES[static_cast<size_t>(t)]), resistanceText(row.resist[static_cast<size_t>(t)])}
		);
	return info;
}

std::optional<Rank> rankToKnow(const std::string& label) {
	static const std::array<std::pair<const char*, Rank>, 9> NEEDS = {{
		{"Hit points", Rank::Normal},
		{"Armour class", Rank::Normal},
		{"Attack", Rank::Expert},
		{"Damage", Rank::Expert},
		{"Shot", Rank::Expert},
		{"Spell", Rank::Expert},
		{"Spell damage", Rank::Expert},
		{"Stronger", Rank::Expert}, // plan monster-time-of-day
		{"Weaker", Rank::Expert},
	}};
	for (const auto& [name, rank] : NEEDS)
		if (label == name)
			return rank;
	return std::nullopt;
}

std::optional<Rank> identifyMonsterRank(const Party& party, int selected) {
	if (selected < 0 || selected >= PARTY_SIZE)
		return std::nullopt;
	const SkillLevel& k = party.members[static_cast<size_t>(selected)].skill(Skill::IdentifyMonster);
	return k.level > 0 ? std::optional<Rank>(k.rank) : std::nullopt;
}

void hideUnknown(MonsterInfo& info, std::optional<Rank> identify, bool effectsSeen) {
	const auto knows = [identify](Rank needed) { return identify && *identify >= needed; };
	for (MonsterInfoLine& l : info.numbers)
		if (const std::optional<Rank> needed = rankToKnow(l.label); !needed || !knows(*needed))
			l.value = "?";
	if (!knows(Rank::Master))
		for (MonsterInfoLine& l : info.resistances)
			l.value = "?";
	if (!knows(Rank::Grandmaster) && !effectsSeen) {
		info.effectsKnown = false;
		std::erase_if(info.effects, [](const std::string& e) { return e != "Dead"; });
	}
}

void hideHealth(MonsterInfo& info) {
	info.healthKnown = false;
	for (MonsterInfoLine& l : info.numbers)
		if (l.label == "Hit points")
			l.value = std::format("? / {}", info.healthMax);
}
