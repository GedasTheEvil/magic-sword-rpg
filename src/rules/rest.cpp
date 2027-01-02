#include "rest.h"
#include "../world/rule_names.h"

#include <algorithm>

bool eats(const Character& c) {
	return !c.conditions.test(static_cast<size_t>(Condition::Dead)) &&
		   !c.conditions.test(static_cast<size_t>(Condition::Stoned));
}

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

RestPlace restPlace(const MapHeader& header, bool indoor, const std::function<bool(const std::string&)>& questDone) {
	if (indoor)
		return RestPlace::Indoor;
	const HeaderValue& hostile = header.hostile;
	const bool cleared = !hostile.value.empty() && questDone(hostile.value);
	return hostile.line != 0 && !cleared ? RestPlace::Hostile : RestPlace::Normal;
}

int restFood(const Party& party, RestPlace place) {
	const int food = place == RestPlace::Indoor ? 3 : place == RestPlace::Hostile ? 2 : 1;
	return std::max(1, food - party.help.meals);
}

RestCheck canRest(const Party& party, RestPlace place, bool enemiesNear) {
	if (enemiesNear)
		return RestCheck::Enemies;
	return party.food < restFood(party, place) ? RestCheck::Food : RestCheck::Ok;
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

void eatForRest(Party& party, RestPlace place) { party.food = std::max(0, party.food - restFood(party, place)); }

void restoreHealthAndMana(Character& c) {
	if (!eats(c))
		return;
	if (c.conditions.test(static_cast<size_t>(Condition::Diseased)))
		c.health = std::max(c.health, 1); // plan party-conditions: no health, but awake
	else
		c.health = std::max(c.health, c.healthMax);
	c.mana = std::max(c.mana, c.manaMax);
	updateHealthConditions(c);
}

void restOnTheWay(Party& party) {
	for (Character& c : party.members) {
		restoreHealthAndMana(c);
		if (eats(c))
			c.conditions.reset(static_cast<size_t>(Condition::Weak));
	}
}

void rested(Party& party) {
	for (Character& c : party.members) {
		if (!eats(c))
			continue;
		restoreHealthAndMana(c);
		c.conditions.reset(static_cast<size_t>(Condition::Weak));
		c.conditions.reset(static_cast<size_t>(Condition::Afraid));
		c.conditions.reset(static_cast<size_t>(Condition::Paralysed)); // plan monster-spells
	}
}

double bedMinutes(double minutes) {
	constexpr double LATEST = 12.0 * 60.0; // dawn further off: a sleep by day, not a night
	const double dawn = nextDawn(minutes) - minutes;
	return dawn > REST_MINUTES && dawn <= LATEST ? dawn : REST_MINUTES;
}

RestCheck RestRun::start(RestButton button, Party& party, RestPlace place, double minutes, bool enemiesNear) {
	if (running() || button == RestButton::Leave)
		return RestCheck::Ok;
	const RestCheck check = button == RestButton::Rest ? canRest(party, place, enemiesNear) : canWait(enemiesNear);
	if (check != RestCheck::Ok)
		return check;
	what = button;
	switch (button) {
	case RestButton::Rest:
		eatForRest(party, place);
		left = REST_MINUTES;
		break;
	case RestButton::WaitHour:
		left = WAIT_MINUTES;
		break;
	case RestButton::WaitDawn:
		left = nextDawn(minutes) - minutes;
		break;
	case RestButton::Leave:
		break;
	}
	return RestCheck::Ok;
}

bool RestRun::pass(double minutes, double& clock, Party& party) {
	if (!running())
		return false;
	const double step = std::clamp(minutes, 0.0, left);
	clock += step;
	left -= step;
	if (left > 1e-6)
		return false;
	left = 0.0;
	if (what == RestButton::Rest)
		rested(party);
	return true;
}
