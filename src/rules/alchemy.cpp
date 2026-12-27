#include "alchemy.h"
#include "combat.h"
#include "damage.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/tsv.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>

bool mixable(const ItemRow& held, const ItemRow& target) {
	const bool brewable = held.kind == ItemKind::Reagent || held.kind == ItemKind::Potion;
	return brewable && (target.kind == ItemKind::Potion || target.id == EMPTY_BOTTLE);
}

std::optional<Rank> mixTier(const Tables& tables, std::string_view id) {
	const ItemRow* row = tables.item(id);
	if (row == nullptr || row->kind != ItemKind::Potion)
		return std::nullopt;
	std::optional<Rank> tier;
	for (const AlchemyRow& mix : tables.alchemy)
		if (mix.result == id) {
			if (!mix.rank)
				return std::nullopt; // a basic colour
			tier = std::min(tier.value_or(*mix.rank), *mix.rank);
		}
	return tier.value_or(Rank::Normal);
}

Dice explosionDice(std::optional<Rank> tier) {
	return tier ? EXPLOSION_DICE[static_cast<size_t>(*tier)] : EXPLOSION_NONE;
}

int brewPower(const Tables& tables, const Character& brewer, const Item& held, const Item& target) {
	const int alchemy = skillPower(brewer.skill(Skill::Alchemy));
	for (const Item* input : {&held, &target})
		if (const ItemRow* row = tables.item(input->id); row != nullptr && row->kind == ItemKind::Reagent)
			return alchemy + row->power;
	return std::max(alchemy, (held.power + target.power) / 2);
}

Brew brew(const Tables& tables, Character& brewer, const Item& held, const Item& target, Rng& rng) {
	if (!conscious(brewer))
		return {.text = std::format("{} cannot brew now", brewer.name)};
	if (held.id == target.id) { // the same potion in two bottles (the user, 2026-12-26)
		const ItemRow* row = tables.item(held.id);
		return {.text = std::format("Both are the {}: nothing to brew", row != nullptr ? row->name : held.id)};
	}
	const SkillLevel alchemy = brewer.skill(Skill::Alchemy);
	const AlchemyRow* mix = tables.mix(held.id, target.id);
	const bool ranked = mix != nullptr && (!mix->rank || (alchemy.level > 0 && alchemy.rank >= *mix->rank));
	const ItemRow* result = mix != nullptr ? tables.item(mix->result) : nullptr;
	if (ranked && result != nullptr) {
		Item made{.id = result->id, .power = brewPower(tables, brewer, held, target)};
		return {BrewOutcome::Brewed, made, 0, std::format("{} brews the {}", brewer.name, result->name)};
	}
	const std::optional<Rank> a = mixTier(tables, held.id), b = mixTier(tables, target.id);
	const std::optional<Rank> tier = !a ? b : !b ? a : std::max(*a, *b);
	const int damage = damageCharacter(tables, brewer, DamageType::Physical, rollDice(explosionDice(tier), rng));
	return {
		BrewOutcome::Exploded,
		{},
		damage,
		std::format("The mixture explodes! {} takes {} damage", brewer.name, damage),
		tier
	};
}

bool keepsBottle(const Character& c) {
	const SkillLevel alchemy = c.skill(Skill::Alchemy);
	return alchemy.level > 0 && alchemy.rank >= Rank::Expert;
}
