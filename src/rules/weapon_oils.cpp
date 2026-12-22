#include "weapon_oils.h"

#include <algorithm>
#include <cmath>
#include <format>

namespace {

const char* typeName(DamageType type) { return DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]; }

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
	return {oil.coat, oil.coatDamage + more, now + COAT_MINUTES + COAT_MINUTES_PER_POWER * power};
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

std::vector<std::string> expireCoats(const Tables& tables, Party& party, double now) {
	std::vector<std::string> said;
	for (Character& c : party.members) {
		const auto expire = [&](Item& item) {
			if (!item.coat.on() || item.coat.until > now)
				return;
			said.push_back(
				std::format("The {} on {}'s {} wears off", typeName(item.coat.type), c.name, itemName(tables, item))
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
		"Coats a weapon: {} damage +{} for {}",
		typeName(coat.type),
		coat.damage,
		lengthText(coat.until)
	);
}

std::string coatText(const Coat& coat, double now) {
	const std::string text = std::format("Coated: {} damage +{}", typeName(coat.type), coat.damage);
	return now < 0.0 ? text : std::format("{}, {} left", text, lengthText(coat.until - now));
}
