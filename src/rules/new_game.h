#ifndef NEW_GAME_H
#define NEW_GAME_H

// A new game's state (plan game-state-complete): main makes it from the command line (NewGameState) and plays it
// (Play); a loaded game is played the same way, from its saved state. GL-free; tests/unit/new_game_test.cpp.

#include "character.h"
#include "game_state.h"
#include "../world/calendar.h"
#include "../world/weather.h"
#include "../world/monster_row.h"
#include <cstdint>
#include <optional>
#include <string>

// What the command line says of a new game's start.
struct NewGameStart {
	std::string mapDir; // --map
	Camera camera; // where the party stands on it and looks (--at, --entrance, --yaw, --pitch)
	int character = -1; // --character: who is selected
	std::optional<int> minute; // --time, a script's `time`; none: START_MINUTE (fixed: FAIR_MINUTE)
	std::optional<Date> date; // a script's `date` (plan calendar): the clock's hour kept
	std::optional<SkyKind> weather; // --weather; none: the weather's own (fixed: clear)
	bool fixed = false; // a scenario run or a shot: the fair hour and a clear sky unless told
	std::uint64_t seed = 1; // the fight's random stream (a run's the same every time)
};

// The party at its start: selected (keepSelection, the --character), the clock, the sky, the start's conditions set in
// now, the fight's random stream seeded; no map visited yet.
[[nodiscard]] GameState newGameState(const PartyTables& tables, Party party, const NewGameStart& start);

#endif
