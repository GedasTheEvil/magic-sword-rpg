#ifndef PARTY_MOVE_H
#define PARTY_MOVE_H

// The party's walk each frame (plan first-person-movement; out of main.cpp, plan architecture-game-state): the keys
// held, the body's move on the map's ground, the eye after a step up, the footsteps, jump and landing sounds.

#include "world_scene.h"
#include "../audio/sound.h"
#include "../world/region.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_scancode.h>
#include <array>
#include <optional>

// The sounds of the party's movement; none load with --no-sound (or a shot).
struct MoveSounds {
	// steps[kind][foot]: media/sounds/steps/<kind>_<1|2>.wav (tools/audio/footsteps.py), by SurfaceKind, the last
	// the wading step.
	std::array<std::array<Sound, 2>, SURFACE_KINDS + 1> steps;
	Sound jump, landSoft, landHard;
	int foot = 0; // the left and the right in turn
};

// A landing from high enough to hurt (plan fall-damage): the caller applies the damage (hurtByFall).
struct HardLanding {
	float metres = 0.f;
	bool water = false; // into water that breaks the fall
};

void LoadMoveSounds(MoveSounds& sounds);
// The walk, strafe and jump keys (plan turn-mode: held back outside the party's walk phase; turning and looking are
// free).
constexpr std::array<SDL_Scancode, 7> WALK_KEYS = {
	SDL_SCANCODE_W,
	SDL_SCANCODE_S,
	SDL_SCANCODE_UP,
	SDL_SCANCODE_DOWN,
	SDL_SCANCODE_A,
	SDL_SCANCODE_D,
	SDL_SCANCODE_X
};
// One update of the party: the keys, the body's move, the eye after a step, the sounds.
// `alwaysRun`: the Options' Always run (plan always-run): Shift walks instead.
// `featherFall`: Feather Fall holds (plan magic-normal-spells): a fall that would hurt lands softly, none returned.
[[nodiscard]] std::optional<HardLanding> Move(
	const World& world,
	const Tables& tables,
	Camera& cam,
	MoveSounds& sounds,
	const bool* keys,
	float seconds,
	bool featherFall = false,
	bool waterWalk = false, // the spell carries the party over deep water (plan water-walk)
	bool alwaysRun = false
);

#endif
