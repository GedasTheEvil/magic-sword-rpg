#ifndef GAME_STATE_H
#define GAME_STATE_H

// The game's state, gathered in one place (plan architecture-game-state): the party, where it stands and looks, the
// map it is on, the clock, its fall. What a save game will hold (a later plan); main keeps one, the scenario runner
// and the HUD read it. GL-free.

#include "character.h"
#include "fight_state.h"
#include "forage.h"
#include "portrait.h"
#include "../world/explored.h"
#include "../world/game_time.h"
#include "../world/movement.h"
#include "../world/weather.h"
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
	Camera cam;
	GameTime time; // the game's clock (plan time-of-day)
	std::optional<SkyKind> sky; // the sky state forced all day (plan weather-sunlight: --weather, runs and shots clear)
	HurtFaces hurtFaces; // when each member last lost health: the portraits' hurt face (plan portraits)
	float downFor = -1.f; // seconds since the whole party went down (plan monster-combat): the fade; -1 up
	bool waking = false; // the trip to the village after it
	FightState fight; // the monsters of the map, the kills remembered per map, the missiles, the recoveries
	ForageState forage; // the map's forage spots, the ones picked per map (plan foraging)
	MapMemory maps; // what the party has seen of each map, the regions visited (plans map-screen, cartography)
};

#endif
