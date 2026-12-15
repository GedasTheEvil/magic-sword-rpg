#include "rest.h"

#include <algorithm>

namespace {
bool sleeps(const Character& c) {
	return !c.conditions.test(static_cast<size_t>(Condition::Dead)) &&
		   !c.conditions.test(static_cast<size_t>(Condition::Stoned));
}
} // namespace

std::vector<RestButton> restButtons(bool calendar) {
	if (calendar)
		return {RestButton::Rest, RestButton::WaitHour, RestButton::WaitDawn, RestButton::Leave};
	return {RestButton::Rest, RestButton::Leave};
}

const char* restButtonName(RestButton button) {
	switch (button) {
	case RestButton::Rest:
		return "Rest 8 hours";
	case RestButton::WaitHour:
		return "Wait 1 hour";
	case RestButton::WaitDawn:
		return "Wait until dawn";
	case RestButton::Leave:
		break;
	}
	return "Leave";
}

int restFood(const Party& party) { return static_cast<int>(std::ranges::count_if(party.members, sleeps)); }

RestCheck canRest(const Party& party, bool enemiesNear) {
	if (enemiesNear)
		return RestCheck::Enemies;
	return party.food < restFood(party) ? RestCheck::Food : RestCheck::Ok;
}

RestCheck canWait(bool enemiesNear) { return enemiesNear ? RestCheck::Enemies : RestCheck::Ok; }

std::string restRefusal(RestCheck check) {
	switch (check) {
	case RestCheck::Food:
		return "Not enough food.";
	case RestCheck::Enemies:
		return "There are enemies nearby.";
	case RestCheck::Ok:
		break;
	}
	return {};
}

void eatForRest(Party& party) { party.food = std::max(0, party.food - restFood(party)); }

void rested(Party& party) {
	for (Character& c : party.members) {
		if (!sleeps(c))
			continue;
		c.health = c.healthMax;
		c.mana = c.manaMax;
		c.conditions.reset(static_cast<size_t>(Condition::Weak));
		c.conditions.reset(static_cast<size_t>(Condition::Afraid));
		updateHealthConditions(c);
	}
}
