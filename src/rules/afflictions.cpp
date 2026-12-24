#include "afflictions.h"

#include "damage.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>

namespace {

constexpr std::array CURED = {Condition::Weak, Condition::Poisoned, Condition::Diseased};

bool has(const Character& c, Condition condition) { return c.conditions.test(static_cast<size_t>(condition)); }

bool beyondCure(const Character& c) { return has(c, Condition::Dead) || has(c, Condition::Stoned); }

} // namespace

int inflictChance(const Tables& tables, const PartyTables& partyTables, const Character& c, const Inflicts& gives) {
	if (gives.condition == Condition::Good || has(c, gives.condition) || beyondCure(c))
		return 0;
	const int resist = characterResistance(tables, c, partyTables.condition(gives.condition).resist);
	return gives.percent * (100 - std::clamp(resist, 0, 100)) / 100;
}

std::string inflict(
	const Tables& tables,
	const PartyTables& partyTables,
	Character& c,
	const Inflicts& gives,
	double now,
	Rng& rng
) {
	const int chance = inflictChance(tables, partyTables, c, gives);
	if (chance <= 0 || rng.below(100) >= chance || !setCondition(c, gives.condition, now))
		return {};
	return std::format("; {} is {}", c.name, CONDITION_NAMES[static_cast<size_t>(gives.condition)]);
}

bool fumbles(const PartyTables& partyTables, const Character& c, Rng& rng) {
	int percent = 0;
	for (const ConditionRow& row : partyTables.conditions)
		if (has(c, row.condition))
			percent = std::max(percent, row.fumble);
	return percent > 0 && rng.below(100) < percent;
}

void drainConditions(const PartyTables& partyTables, Party& party, double from, double to) {
	if (to <= from)
		return;
	for (Character& c : party.members) {
		if (beyondCure(c))
			continue;
		for (const ConditionRow& row : partyTables.conditions) {
			if (!has(c, row.condition))
				continue;
			const double since = c.conditionSince[static_cast<size_t>(row.condition)];
			if (row.wears > 0 && to - since >= row.wears) // plan monster-spells
				c.conditions.reset(static_cast<size_t>(row.condition));
			if (row.drain <= 0)
				continue;
			const auto ticks = [&](double at) { return std::floor(std::max(0.0, at - since) / row.every); };
			const double lost = (ticks(to) - ticks(from)) * row.drain;
			if (lost > 0.0 && c.health > 1)
				loseHealth(c, static_cast<int>(std::min(lost, static_cast<double>(c.health - 1))));
		}
	}
}

bool needsCure(const Party& party) {
	return std::ranges::any_of(party.members, [](const Character& c) {
		return !beyondCure(c) && std::ranges::any_of(CURED, [&](Condition k) { return has(c, k); });
	});
}

bool cureParty(Party& party, int price) {
	if (!needsCure(party) || party.gold < price)
		return false;
	party.gold -= price;
	for (Character& c : party.members)
		if (!beyondCure(c))
			for (const Condition k : CURED)
				c.conditions.reset(static_cast<size_t>(k));
	return true;
}
