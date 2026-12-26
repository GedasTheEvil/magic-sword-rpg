#ifndef NATURE_PLACE_H
#define NATURE_PLACE_H

#include "region.h"

// Where in nature a point of a region lies, for what is heard there (plan nature-ambience): how much of the ground
// round it is forest, how far it stands out over the land, how near the waters and the bog are. GL-free and pure; the
// gains it makes: src/rules/soundscape_mix.h.

struct NaturePlace {
	float forest = 0.f; // 0 open ground to 1 deep in the wood
	float height = 0.f; // 0 on the land's level to 1 on a high top, open to the wind
	float river = 0.f, lake = 0.f, bog = 0.f; // 0 out of hearing to 1 at it
};

constexpr float FOREST_RING_M = 24.f; // the ground looked at round the point
constexpr float HEIGHT_RING_M = 60.f; // the land a top is measured against
constexpr float HEIGHT_FROM_M = 6.f, HEIGHT_FULL_M = 18.f; // over that ring's mean: the wind begins, blows in full
constexpr float WATER_HEARD_M = 45.f; // past a source's radius: silent

[[nodiscard]] NaturePlace naturePlace(const Region& region, float x, float z);
// Metres from the point to the sound's line (its point without a path), its radius not taken off.
[[nodiscard]] float soundDistance(const RegionSound& sound, float x, float z);

#endif
