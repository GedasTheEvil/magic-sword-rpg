#ifndef TRAVEL_H
#define TRAVEL_H

#include "character.h"
#include "../world/game_time.h"
#include "../world/links.h"
#include "../world/map_state.h"
#include "../world/tables_fwd.h"
#include <string>
#include <vector>

// What a journey between regions costs (plan coach, design.md Links): on foot each day eats 1 food (the party's food
// is days, plan food-as-days); a party short of food is never refused, its food goes to 0 and it arrives weak. A
// stable's coach takes gold and no food. The nights of a journey rest the party (plan travel-training-heal): full
// health and mana, and weak goes unless the food ran out; other conditions stay. GL-free; tests/unit/travel_test.cpp.
struct GameState;

// The days a journey of `days` takes on foot: a hired guide's fewer (plan hirelings), at least one.
[[nodiscard]] int roadDays(const Party& party, int days);
// The travel prompt for a road of `days` (roadDays of it): "Travel to Kernavė? It takes 5 days and 5 food.", and what
// comes of too little.
[[nodiscard]] std::string travelQuestion(const Party& party, const std::string& place, int days);
// A coach's tile: "Coach to Kernavė: 1 day, 30 gold".
[[nodiscard]] std::string coachTitle(const CoachRoute& route, const std::string& place);

// The days the trip takes this party.
[[nodiscard]] int journeyDays(const Party& party, const Trip& trip);

// The journey made, once the party stands at its end: the days on the clock, the conditions' drains of them taken
// (drainParty, before the heal, so they do not undo it), the party rested (restOnTheWay, rest.h), the coach's fare from
// the purse, or the food eaten on foot; short of it, everyone who eats is weak. What the message line says of the way
// ("5 days on the road"; empty: no days, and nothing is healed).
std::string makeJourney(const PartyTables& partyTables, GameState& g, const Trip& trip);

// Way Home (plan magic-master): the towns with a coach stop in the regions the party has been to, in the stables' order
// (buildings.tsv; one a quest opens, once it is done: `done`): no days, no food, no fare. `here`: the map's directory,
// the others beside it.
struct HomeTown {
	std::string place; // its region's shown name
	Trip trip; // to the stable's door
};
[[nodiscard]] std::vector<HomeTown>
homeTowns(const Tables& tables, const MapStates& maps, const std::string& here, const QuestDone& done = {});

#endif
