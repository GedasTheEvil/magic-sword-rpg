#include "travel.h"

#include "rest.h"
#include <algorithm>
#include <format>

namespace {
std::string daysText(int days) { return std::format("{} day{}", days, days == 1 ? "" : "s"); }
} // namespace

int roadFood(const Party& party, int days) { return days * restFood(party); }

std::string travelQuestion(const Party& party, const std::string& place, int days) {
	const int food = roadFood(party, days);
	std::string text = std::format("Travel to {}? It takes {} and {} food.", place, daysText(days), food);
	if (party.food < food)
		text += std::format(" You have {}: the party will arrive weak.", party.food);
	return text;
}

std::string coachTitle(const CoachRoute& route, const std::string& place) {
	return std::format("Coach to {}: {}, {} gold", place, daysText(route.days), route.gold);
}

std::string makeJourney(Party& party, GameTime& time, const Trip& trip) {
	if (trip.days <= 0)
		return {};
	time.passDays(trip.days);
	if (trip.byCoach()) {
		party.gold = std::max(0, party.gold - trip.fare);
		return daysText(trip.days) + " by coach";
	}
	const int food = roadFood(party, trip.days);
	const bool hungry = party.food < food;
	party.food = std::max(0, party.food - food);
	if (!hungry)
		return daysText(trip.days) + " on the road";
	for (Character& c : party.members)
		if (eats(c))
			setCondition(c, Condition::Weak, time.minutes);
	return daysText(trip.days) + " on the road, the food ran out: the party is weak";
}
