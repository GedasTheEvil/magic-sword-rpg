#ifndef PARTY_MOVE_H
#define PARTY_MOVE_H

// The party's walk each frame (plan first-person-movement; out of main.cpp, plan architecture-game-state): the keys
// held, the body's move on the map's ground, the eye after a step up, the footsteps, jump and landing sounds.

#include "world_scene.h"
#include "../audio/sound.h"
#include "../world/region.h"
#include <array>

// The sounds of the party's movement; none load with --no-sound (or a shot).
struct MoveSounds {
	// steps[kind][foot]: media/sounds/steps/<kind>_<1|2>.wav (tools/audio/footsteps.py), by SurfaceKind, the last
	// the wading step.
	std::array<std::array<Sound, 2>, SURFACE_KINDS + 1> steps;
	Sound jump, landSoft, landHard;
	int foot = 0; // the left and the right in turn
};

void LoadMoveSounds(MoveSounds& sounds);
// A walk, strafe or jump key held (plan turn-mode: a step is a character's action; turning and looking are free).
[[nodiscard]] bool Walking(const bool* keys);
// One update of the party: the keys, the body's move, the eye after a step, the sounds.
// `featherFall`: Feather Fall holds (plan magic-normal-spells): a fall that would hurt lands softly.
void Move(
	const World& world,
	const Tables& tables,
	Camera& cam,
	MoveSounds& sounds,
	const bool* keys,
	float seconds,
	bool featherFall = false
);

#endif
