#include "bathhouse.h"

#include "rest.h"
#include "../world/rule_names.h"
#include <algorithm>
#include <format>
#include <array>

namespace {

bool has(const Character& c, Condition condition) { return c.conditions.test(static_cast<size_t>(condition)); }

// The health the bath leaves them with.
int steamedHealth(const Character& c) {
	return has(c, Condition::Diseased) ? std::max(c.health, 1) : std::max(c.health, c.healthMax);
}

} // namespace

bool needsSteam(const Party& party) {
	return std::ranges::any_of(party.members, [](const Character& c) {
		return eats(c) && (has(c, Condition::Weak) || c.health < steamedHealth(c));
	});
}

SteamCheck canSteam(const Party& party, int price) {
	if (!needsSteam(party))
		return SteamCheck::Well;
	return party.gold < price ? SteamCheck::Gold : SteamCheck::Ok;
}

SteamCheck steamParty(Party& party, int price) {
	const SteamCheck check = canSteam(party, price);
	if (check != SteamCheck::Ok)
		return check;
	party.gold -= price;
	for (Character& c : party.members) {
		if (!eats(c))
			continue;
		c.health = steamedHealth(c);
		c.conditions.reset(static_cast<size_t>(Condition::Weak));
		updateHealthConditions(c);
	}
	return check;
}

std::string steamTitle(int price, SteamCheck check) {
	return check == SteamCheck::Well ? "Nobody needs a steam bath" : std::format("Take a steam bath for {}", price);
}
