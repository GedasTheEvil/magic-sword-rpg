#include "temple.h"

#include <algorithm>
#include <format>
#include <array>

bool needsHealing(const Party& party) {
	return std::ranges::any_of(party.members, [](const Character& c) {
		return c.health < c.healthMax || c.conditions.any();
	});
}

HealCheck canHeal(const Party& party, int price) {
	if (!needsHealing(party))
		return HealCheck::Healthy;
	return party.gold < price ? HealCheck::Gold : HealCheck::Ok;
}

HealCheck healParty(Party& party, int price) {
	const HealCheck check = canHeal(party, price);
	if (check != HealCheck::Ok)
		return check;
	party.gold -= price;
	for (Character& c : party.members) {
		c.conditions.reset();
		c.health = std::max(c.health, c.healthMax);
	}
	return check;
}

std::string healTitle(int price, HealCheck check) {
	return check == HealCheck::Healthy ? "Nobody needs healing" : std::format("Heal the party for {}", price);
}

bool donate(Party& party, int price) {
	if (party.gold < price)
		return false;
	party.gold -= price;
	return true;
}

std::string donateTitle(int price) { return std::format("Donate {}", price); }
