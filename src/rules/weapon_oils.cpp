#include "weapon_oils.h"
#include "afflictions.h"

#include "../world/monsters.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <optional>

namespace {

const char* coatName(const Coat& coat) {
	return coat.drain ? "wasting" : DAMAGE_TYPE_NAMES[static_cast<size_t>(coat.type)];
}

// "poison damage +4", "a hit drains 2 health every 3 s for 30 s".
std::string effectText(const Coat& coat) {
	if (coat.drain)
		return std::format(
			"a hit drains {} health every {:.0f} s for {:.0f} s",
			coat.damage,
			MonsterTuning::WASTE_TICK,
			MonsterTuning::WASTE_SECONDS
		);
	return std::format("{} damage +{}", coatName(coat), coat.damage);
}

// "45 min", "2 h", "2 h 40 min"; a part of a minute counts as one.
std::string lengthText(double minutes) {
	const int all = std::max(static_cast<int>(std::ceil(minutes)), 0);
	const int hours = all / 60, rest = all % 60;
	if (hours == 0)
		return std::format("{} min", rest);
	return rest == 0 ? std::format("{} h", hours) : std::format("{} h {} min", hours, rest);
}

bool isWeapon(const ItemRow& row) { return row.kind == ItemKind::Melee || row.kind == ItemKind::Ranged; }

} // namespace

bool oils(const ItemRow& held, const ItemRow& target) { return held.coatDamage > 0 && isWeapon(target); }

Coat coatOf(const ItemRow& oil, int power, double now) {
	const int more = oil.coatPerPower > 0 ? power / oil.coatPerPower : 0;
	return {oil.coat, oil.coatDamage + more, now + COAT_MINUTES + COAT_MINUTES_PER_POWER * power, oil.coatDrain};
}

Coating coatWeapon(const Tables& tables, const Character& who, Item& weapon, const Item& oil, double now) {
	const ItemRow* row = tables.item(oil.id);
	const ItemRow* target = tables.item(weapon.id);
	if (row == nullptr || target == nullptr || !oils(*row, *target))
		return {};
	const std::string name = itemName(tables, weapon);
	if (!conscious(who))
		return {false, std::format("{} cannot do that now", who.name)};
	if (weapon.broken)
		return {false, std::format("The {} is broken: mend it first", name)};
	weapon.coat = coatOf(*row, oil.power, now);
	return {true, std::format("{} coats the {} with the {}", who.name, name, itemName(tables, oil))};
}

bool hardens(const ItemRow& held, const ItemRow& target) {
	return held.potion == PotionEffect::Harden &&
		   (isWeapon(target) || target.kind == ItemKind::Armour || target.kind == ItemKind::Jewellery);
}

Coating hardenItem(const Tables& tables, const Character& who, Item& item, const Item& oil) {
	const ItemRow* row = tables.item(oil.id);
	const ItemRow* target = tables.item(item.id);
	if (row == nullptr || target == nullptr || !hardens(*row, *target))
		return {};
	const std::string name = itemName(tables, item);
	if (!conscious(who))
		return {false, std::format("{} cannot do that now", who.name)};
	if (item.broken)
		return {false, std::format("The {} is broken: mend it first", name)};
	if (item.hardened)
		return {false, std::format("The {} is hardened already", name)};
	item.hardened = true;
	return {true, std::format("{} hardens the {} with the {}", who.name, name, itemName(tables, oil))};
}

std::vector<std::string> expireCoats(const Tables& tables, Party& party, double now) {
	std::vector<std::string> said;
	for (Character& c : party.members) {
		const auto expire = [&](Item& item) {
			if (!item.coat.on() || item.coat.until > now)
				return;
			said.push_back(
				std::format("The {} on {}'s {} wears off", coatName(item.coat), c.name, itemName(tables, item))
			);
			item.coat = {};
		};
		std::ranges::for_each(c.doll, expire);
		for (const PlacedItem& p : c.inventory.items())
			expire(c.inventory.at(p.x, p.y)->item);
	}
	return said;
}

std::string oilText(const ItemRow& oil, int power) {
	const Coat coat = coatOf(oil, power, 0.0);
	return std::format(
		"Coats a weapon: {}{} {}",
		effectText(coat),
		coat.drain ? "; lasts" : " for",
		lengthText(coat.until)
	);
}

std::string coatText(const Coat& coat, double now) {
	const std::string text = "Coated: " + effectText(coat);
	return now < 0.0 ? text : std::format("{}, {} left", text, lengthText(coat.until - now));
}

std::string potionText(const ItemRow& potion, int power) {
	const std::vector<Buff> buffs = potionBuffs(potion, power, 0.0);
	if (buffs.empty())
		return {};
	const Buff& buff = buffs.front();
	std::string what;
	switch (potion.potion) {
	case PotionEffect::Regen:
	case PotionEffect::RegenMana: // plan alchemy-grey
		return std::format(
			"+{} {} every {} minutes for {}",
			buff.amount,
			potion.potion == PotionEffect::Regen ? "health" : "mana",
			REGEN_MINUTES,
			lengthText(buff.until)
		);
	case PotionEffect::Attack:
		what = "attack";
		break;
	case PotionEffect::Damage:
		what = "damage";
		break;
	case PotionEffect::Armour:
		what = "armour class";
		break;
	case PotionEffect::Resist:
		what = DAMAGE_TYPE_NAMES[static_cast<size_t>(potion.resist)];
		if (potion.resistToo)
			what += std::string(" and ") + DAMAGE_TYPE_NAMES[static_cast<size_t>(*potion.resistToo)];
		what += " resistance";
		break;
	default:
		what = "might";
	}
	what[0] = static_cast<char>(what[0] - 'a' + 'A');
	return std::format("{} +{} for {}", what, buff.amount, lengthText(buff.until));
}
