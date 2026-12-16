#include "monster_info.h"
#include <algorithm>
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
	if (percent <= 0)
		return "0";
	return std::format("{} %", percent);
}

MonsterInfo monsterInfo(const MonsterRow& row, const std::string& name, int health, std::vector<std::string> effects) {
	MonsterInfo info;
	info.name = name;
	info.health = std::max(health, 0);
	info.healthMax = std::max(row.hp, 1);
	info.effects = std::move(effects);
	info.numbers = {
		{"Hit points", std::format("{} / {}", info.health, row.hp)},
		{"Armour class", std::to_string(row.armour)},
		{"Attack", std::to_string(row.attack)},
		{"Damage", diceText(row.damage)},
		{"Spell", "None"}, // plan monster-spells
	};
	for (const DamageType t : resistanceOrder())
		info.resistances.push_back(
			{capitalised(DAMAGE_TYPE_NAMES[static_cast<size_t>(t)]), resistanceText(row.resist[static_cast<size_t>(t)])}
		);
	return info;
}

void hideHealth(MonsterInfo& info) {
	info.healthKnown = false;
	for (MonsterInfoLine& l : info.numbers)
		if (l.label == "Hit points")
			l.value = std::format("? / {}", info.healthMax);
}
