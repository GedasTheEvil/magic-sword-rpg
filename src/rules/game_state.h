#ifndef GAME_STATE_H
#define GAME_STATE_H

// The game's state, gathered in one place (plan architecture-game-state): the party, where it stands and looks, the
// map it is on, the clock, its fall, what it left behind on each map (plan game-state-complete: all of the game's
// mutable state, nothing of it kept elsewhere). A save game holds it (plan save-load, save_game.h: what is saved and
// what starts anew); main keeps one, the scenario runner and the HUD read it. GL-free.

#include "character.h"
#include "chests.h"
#include "fight_state.h"
#include "forage.h"
#include "fruit_trees.h"
#include "portrait.h"
#include "traps.h"
#include "turn_mode.h"
#include "../core/rng.h"
#include "../world/game_time.h"
#include "../world/map_state.h"
#include "../world/movement.h"
#include "../world/weather.h"
#include "../world/monster_row.h"
#include <optional>
#include <string>

// The party (its body, src/world/movement.h) and where it looks.
struct Camera {
	Body body;
	float yawDeg = 0.f; // 0: looking north (-z), anticlockwise from above
	float pitchDeg = 0.f;
	float eyeLag = 0.f; // below 0 after a step up: the eye follows the feet smoothly
	bool freeLook = false; // the mouse turns the view; otherwise it is a pointer

	[[nodiscard]] float eye() const { return body.eye() + eyeLag; }
};

struct GameState {
	Party party;
	int selected = 0; // the one who acts (plan party-ui)
	std::string mapDir; // where the party is (plan map-links: a trip changes it)
	std::string faction; // whose land that map is (its header's; plan reputation), set as it is entered; not saved
	int tax = 0; // that map's, percent on every lesson's price (plan lesson-prices), set and not saved as the faction
	Camera cam;
	GameTime time; // the game's clock (plan time-of-day)
	std::optional<SkyKind> sky; // the sky state forced all day (plan weather-sunlight: --weather, runs and shots clear)
	HurtFaces hurtFaces; // when each member last lost health: the portraits' hurt face (plan portraits)
	float downFor = -1.f; // seconds since the whole party went down (plan monster-combat): the fade; -1 up
	bool waking = false; // the trip to the village after it
	FightState fight; // the monsters of the map the party is on, the missiles, the recoveries
	FruitTreeState fruitTrees; // the map's fruit trees, what was picked of them (plan map-items)
	ForageState forage; // the map's forage spots, the ones picked there (plan foraging)
	ChestState chests; // the map's treasure chests, the ones opened there (plan dungeon-chests)
	TrapState traps; // the map's traps and secret doors (plan traps-secret-doors)
	// Per map, by name, what stays of it (map_state.h): its kills, picks, explored grid, movers. The map the party is
	// on writes its part on leaving (StoreMap, exploration.h): until then fight, forage and the movers hold it.
	MapStates maps;
	TurnMode turn; // plan turn-mode: on or off, the round's phase
	Rng talkRng{7}; // a talk's pool line's pick (plan village-npcs)
	Rng brewRng{13}; // an explosion's damage (plan alchemy-base); not saved: a load rolls anew
	// The clock's minutes up to which the conditions' drains are taken (plan party-conditions, drainParty); -1: from
	// now. Not saved: a load starts at its clock.
	double drainedTo = -1.0;
	// Where the party last stood on the ground of a region, or waded (plan water-walk): the water washes it back there
	// when Water Walk ends over deep water. None indoors, on another map, in an older save.
	struct Shore {
		std::string map;
		float x = 0.f, z = 0.f;
	};
	std::optional<Shore> shore;
	double waterWarned = -1.0; // the end (Buff::until) of the Water Walk whose nearness was said; not saved
	double played = 0.0; // real seconds played (plan save-load): the menu held no time; a save's slot shows it
};

#endif
