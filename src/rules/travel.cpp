#include "travel.h"

#include "rest.h"
#include "world_update.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>

namespace {
std::string daysText(int days) { return std::format("{} day{}", days, days == 1 ? "" : "s"); }
} // namespace

int roadDays(const Party& party, int days) { return std::max(std::min(days, 1), days - party.help.days); }

std::string travelQuestion(const Party& party, const std::string& place, int days) {
	days = roadDays(party, days);
	std::string text = std::format("Travel to {}? It takes {} and {} food.", place, daysText(days), days);
	if (party.food < days)
		text += std::format(" You have {}: the party will arrive weak.", party.food);
	return text;
}

std::string coachTitle(const CoachRoute& route, const std::string& place) {
	return std::format("Coach to {}: {}, {} gold", place, daysText(route.days), route.gold);
}

std::vector<HomeTown>
homeTowns(const Tables& tables, const MapStates& maps, const std::string& here, const QuestDone& done) {
	std::vector<HomeTown> out;
	for (const BuildingRow& b : tables.buildings)
		for (const CoachRoute& route : b.coaches) { // each stable is the end of another one's ride
			const auto known = [&](const HomeTown& t) { return t.trip.map == route.region; };
			if (exploredGrid(maps, route.region) == nullptr || !wayOpen(route.needs, done) ||
				std::ranges::any_of(out, known))
				continue;
			Trip trip;
			trip.map = route.region;
			trip.stable = route.stable;
			out.push_back({mapTitle(siblingMap(here, route.region)), std::move(trip)});
		}
	return out;
}

int journeyDays(const Party& party, const Trip& trip) {
	if (trip.days <= 0)
		return 0;
	return trip.byCoach() ? trip.days : roadDays(party, trip.days);
}

std::string makeJourney(const PartyTables& partyTables, GameState& g, const Trip& trip) {
	if (trip.days <= 0)
		return {};
	Party& party = g.party;
	const int days = journeyDays(party, trip);
	g.time.passDays(days);
	drainParty(partyTables, g); // plan travel-training-heal: the road's drains come before the heal
	restOnTheWay(party);
	if (trip.byCoach()) {
		party.gold = std::max(0, party.gold - trip.fare);
		return daysText(trip.days) + " by coach";
	}
	const bool hungry = party.food < days;
	party.food = std::max(0, party.food - days);
	if (!hungry)
		return daysText(days) + " on the road";
	for (Character& c : party.members)
		if (eats(c))
			setCondition(c, Condition::Weak, g.time.minutes);
	return daysText(days) + " on the road, the food ran out: the party is weak";
}
