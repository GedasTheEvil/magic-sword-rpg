#include "combat.h"
#include "character_stats.h"
#include "item.h"
#include "weapon_ranks.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tsv.h"
#include <algorithm>
#include <optional>
#include <vector>

namespace {

const ItemRow* worn(const Tables& tables, const Character& c, Slot slot, ItemKind kind) {
	const ItemRow* row = workingRow(tables, c.doll[static_cast<size_t>(slot)]); // a broken one: the fist
	return row != nullptr && row->kind == kind ? row : nullptr;
}

constexpr Dice FIST{1, 3, 0};

std::optional<DamageType> enchantmentDamage(Effect effect) {
	switch (effect) {
	case Effect::DamageFire:
		return DamageType::Fire;
	case Effect::DamageAir:
		return DamageType::Air;
	case Effect::DamageWater:
		return DamageType::Water;
	case Effect::DamageEarth:
		return DamageType::Earth;
	default:
		return std::nullopt;
	}
}

} // namespace

int breakWorn(Character& c, int chance, Rng& rng) {
	if (chance <= 0 || !rng.percent(chance))
		return -1;
	std::vector<int> whole;
	for (int p = 0; p < DOLL_POSITIONS; p++)
		if (const Item& item = c.doll[static_cast<size_t>(p)]; !item.empty() && !item.broken)
			whole.push_back(p);
	if (whole.empty())
		return -1;
	const int p = whole[static_cast<size_t>(rng.below(static_cast<int>(whole.size())))];
	Item& item = c.doll[static_cast<size_t>(p)];
	if (item.hardened && rng.percent(HARDENED_SAVES))
		return -1;
	item.broken = true;
	return p;
}

int dealtDamage(const Character& c, int amount) {
	if (amount <= 0 || !c.conditions.test(static_cast<size_t>(Condition::Weak)))
		return amount;
	return std::max(1, amount / 2);
}

float hitChance(int attack, int armourClass) {
	const float a = 5.f + 2.f * static_cast<float>(std::max(attack, 0));
	const float chance = a / (a + static_cast<float>(std::max(armourClass, 0)));
	return std::clamp(chance, CombatTuning::MIN_HIT, CombatTuning::MAX_HIT);
}

bool rollHit(int attack, int armourClass, Rng& rng) { return rng.chance(hitChance(attack, armourClass)); }

int rollDice(const Dice& dice, Rng& rng) {
	int total = dice.bonus;
	for (int i = 0; i < dice.count; i++)
		total += rng.range(1, std::max(dice.sides, 1));
	return total;
}

Blow chooseBlow(const Tables& tables, const Character& c, float distance, float reach) {
	const bool afraid = c.conditions.test(static_cast<size_t>(Condition::Afraid)); // plan party-conditions: no blow
	if (!afraid && distance <= std::max(CombatTuning::MELEE_REACH, reach))
		return Blow::Melee;
	if (distance <= CombatTuning::SHOT_RANGE && worn(tables, c, Slot::Ranged, ItemKind::Ranged) != nullptr)
		return Blow::Shot;
	return Blow::None;
}

int blowAttack(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow) {
	if (blow == Blow::None)
		return 0;
	return (blow == Blow::Melee ? meleeAttack(tables, partyTables, c) : rangedAttack(tables, partyTables, c)).bonus();
}

int blowArmour(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow, int armour) {
	if (blow == Blow::None)
		return armour;
	const Attack a = blow == Blow::Melee ? meleeAttack(tables, partyTables, c) : rangedAttack(tables, partyTables, c);
	return piercedArmour(armour, a.pierce);
}

int rollBlowDamage(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow, Rng& rng) {
	if (blow == Blow::Shot) {
		const ItemRow* bow = worn(tables, c, Slot::Ranged, ItemKind::Ranged);
		if (bow == nullptr)
			return 0;
		const Attack a = rangedAttack(tables, partyTables, c);
		return dealtDamage(c, std::max(1, rollDice(bow->damage, rng) + a.damageBonus()));
	}
	if (blow != Blow::Melee)
		return 0;
	const ItemRow* main = worn(tables, c, Slot::MainHand, ItemKind::Melee);
	const ItemRow* off = worn(tables, c, Slot::OffHand, ItemKind::Melee);
	int damage = rollDice(main != nullptr ? main->damage : FIST, rng);
	if (off != nullptr)
		damage += rollDice(off->damage, rng);
	const Attack a = meleeAttack(tables, partyTables, c);
	return dealtDamage(c, std::max(1, damage + a.damageBonus()));
}

std::vector<DamagePart> rollEnchantmentDamage(const Tables& tables, const Character& c, Blow blow, Rng& rng) {
	std::vector<DamagePart> parts;
	auto add = [&](Slot slot, ItemKind kind) {
		if (worn(tables, c, slot, kind) == nullptr)
			return;
		const Item& weapon = c.doll[static_cast<size_t>(slot)];
		if (const EnchantmentRow* e = activeEnchantment(tables, weapon))
			if (const std::optional<DamageType> type = enchantmentDamage(e->effect))
				parts.push_back({*type, dealtDamage(c, std::max(0, rollDice(e->amount, rng)))});
		if (weapon.coat.on()) // plan weapon-oils
			parts.push_back({weapon.coat.type, dealtDamage(c, weapon.coat.damage), weapon.coat.drain});
	};
	if (blow == Blow::Shot)
		add(Slot::Ranged, ItemKind::Ranged);
	else if (blow == Blow::Melee) {
		add(Slot::MainHand, ItemKind::Melee);
		add(Slot::OffHand, ItemKind::Melee);
	}
	return parts;
}

float recoverySeconds(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow) {
	float base = CombatTuning::UNARMED_RECOVERY;
	bool armed = false;
	int rank = 0; // plan weapon-armour-ranks
	if (blow == Blow::Shot) {
		if (const ItemRow* bow = worn(tables, c, Slot::Ranged, ItemKind::Ranged)) {
			base = bow->recovery;
			armed = true;
			rank = weaponRanks(bow->skill, c.skill(bow->skill)).speed;
		}
	} else if (const ItemRow* main = worn(tables, c, Slot::MainHand, ItemKind::Melee)) {
		base = main->recovery;
		armed = true;
		rank = weaponRanks(main->skill, c.skill(main->skill)).speed;
	}
	if (const ItemRow* off = worn(tables, c, Slot::OffHand, ItemKind::Melee); off != nullptr && blow != Blow::Shot)
		base = std::max(base, off->recovery);
	const int speed = attributeBonus(partyTables, currentAttribute(tables, c, Attribute::Speed)) +
					  armsmasterSpeed(c, armed) + rank + buffAmount(c, SpellEffect::Haste); // plan magic-expert-effects
	const float share = std::max(
		CombatTuning::MIN_RECOVERY,
		1.f - CombatTuning::SPEED_POINT * static_cast<float>(speed)
	);
	return base * share;
}

int resistedDamage(int damage, int percent) {
	return std::max(0, damage * (IMMUNE - std::clamp(percent, WEAKEST, IMMUNE)) / IMMUNE);
}

int resistedDamage(const MonsterRow& row, DamageType type, int damage) {
	return resistedDamage(damage, row.resist[static_cast<size_t>(type)]);
}

bool immune(const MonsterRow& row, DamageType type) { return row.resist[static_cast<size_t>(type)] >= IMMUNE; }

float monsterRecovery(const MonsterRow& row) {
	if (row.speed <= 0.f)
		return CombatTuning::MONSTER_RECOVERY_MAX;
	return std::clamp(
		CombatTuning::MONSTER_PACE / row.speed,
		CombatTuning::MONSTER_RECOVERY_MIN,
		CombatTuning::MONSTER_RECOVERY_MAX
	);
}

bool ableToFight(const PartyTables& tables, const Character& c) {
	return canAct(tables, c) && !c.conditions.test(static_cast<size_t>(Condition::Paralysed));
}

std::array<int, PARTY_SIZE> shareExperience(const PartyTables& tables, Party& party, int xp) {
	std::array<int, PARTY_SIZE> shares{};
	const auto able = std::ranges::count_if(party.members, [&](const Character& c) { return ableToFight(tables, c); });
	if (able == 0 || xp <= 0)
		return shares;
	const int share = xp / static_cast<int>(able);
	for (size_t i = 0; i < party.members.size(); i++)
		if (ableToFight(tables, party.members[i])) {
			shares[i] = giveExperience(party.members[i], share); // plan passive-skills: Learning, after the split
		}
	return shares;
}

int pickVictim(const PartyTables& tables, const Party& party, Rng& rng) {
	std::vector<int> able;
	for (int i = 0; i < PARTY_SIZE; i++)
		if (ableToFight(tables, party.members[static_cast<size_t>(i)]))
			able.push_back(i);
	return able.empty() ? -1 : able[static_cast<size_t>(rng.below(static_cast<int>(able.size())))];
}

bool partyDown(const PartyTables& tables, const Party& party) {
	return std::ranges::none_of(party.members, [&](const Character& c) { return ableToFight(tables, c); });
}

void wakeParty(Party& party) {
	for (Character& c : party.members) {
		c.health = 1;
		for (const Condition k :
			 {Condition::Dead, Condition::Stoned, Condition::Paralysed}) // or it is down again at once
			c.conditions.reset(static_cast<size_t>(k));
		updateHealthConditions(c);
	}
	party.gold /= 2;
}
