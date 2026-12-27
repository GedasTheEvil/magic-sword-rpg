#include "afflictions.h"

#include "damage.h"
#include "rest.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "class_row.h"
#include "party_tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>

namespace {

constexpr std::array CURED = {Condition::Weak, Condition::Poisoned, Condition::Diseased};

bool has(const Character& c, Condition condition) { return c.conditions.test(static_cast<size_t>(condition)); }

bool beyondCure(const Character& c) { return has(c, Condition::Dead) || has(c, Condition::Stoned); }

constexpr std::array WARDED =
	{Condition::Weak, Condition::Poisoned, Condition::Diseased, Condition::Paralysed, Condition::Stoned};

// Ward of the Flesh (plan magic-master-self) keeps `condition` off, one less to come; the message's end, empty: no
// ward.
std::string wardOff(Character& c, Condition condition) {
	const auto ward = std::ranges::find(c.buffs, SpellEffect::Ward, &Buff::effect);
	if (ward == c.buffs.end() || !std::ranges::contains(WARDED, condition))
		return {};
	const bool last = --ward->amount <= 0;
	if (last)
		c.buffs.erase(ward);
	return std::format(
		"; {} is warded from being {}{}",
		c.name,
		CONDITION_NAMES[static_cast<size_t>(condition)],
		last ? ", the ward is used up" : ""
	);
}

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
	if (chance <= 0 || rng.below(100) >= chance)
		return {};
	if (std::string kept = wardOff(c, gives.condition); !kept.empty())
		return kept;
	if (!setCondition(c, gives.condition, now))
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

std::string tireHasted(Party& party, double now) {
	int tired = 0;
	const Character* last = nullptr;
	for (Character& c : party.members) {
		const Buff* haste = strongestBuff(c, SpellEffect::Haste);
		if (haste == nullptr || haste->until > now || now - haste->until >= REST_MINUTES || beyondCure(c) ||
			!setCondition(c, Condition::Weak, haste->until))
			continue;
		tired++;
		last = &c;
	}
	if (tired == 0)
		return {};
	return tired == PARTY_SIZE ? "The haste leaves the party weak"
							   : std::format("The haste leaves {} weak", tired == 1 ? last->name : "them");
}

namespace {
// What the buffs of `effect` give over the full REGEN_MINUTES after `from` up to `to`: at each the strongest that still
// lasts, so when it ends inside a long step (a rest) the weaker one goes on.
int regenerated(const Character& c, SpellEffect effect, double from, double to) {
	double last = from;
	for (const Buff& b : c.buffs)
		if (b.effect == effect)
			last = std::max(last, std::min(to, b.until));
	int sum = 0;
	const auto tick = [](double minutes) { return static_cast<int>(std::floor(minutes / REGEN_MINUTES)); };
	for (int i = tick(from) + 1; i <= tick(last); i++) {
		const double at = i * REGEN_MINUTES;
		int most = 0;
		for (const Buff& b : c.buffs)
			if (b.effect == effect && b.until >= at)
				most = std::max(most, b.amount);
		sum += most;
	}
	return sum;
}
} // namespace

void regenerate(Party& party, double from, double to) {
	for (Character& c : party.members) {
		if (beyondCure(c))
			continue;
		if (const int health = regenerated(c, SpellEffect::Regen, from, to); health > 0 && c.health < c.healthMax) {
			c.health = std::min(c.health + health, c.healthMax);
			updateHealthConditions(c); // an unconscious one can wake
		}
		if (const int mana = regenerated(c, SpellEffect::RegenMana, from, to); mana > 0 && c.mana < c.manaMax)
			c.mana = std::min(c.mana + mana, c.manaMax);
	}
}

void stampDeaths(Party& party, double now) {
	constexpr auto DEAD = static_cast<size_t>(Condition::Dead);
	for (Character& c : party.members)
		if (c.conditions.test(DEAD) && c.conditionSince[DEAD] <= 0.0)
			c.conditionSince[DEAD] = now;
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
