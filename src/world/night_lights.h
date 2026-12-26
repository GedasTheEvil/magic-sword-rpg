#ifndef NIGHT_LIGHTS_H
#define NIGHT_LIGHTS_H

#include "daylight.h"
#include "decor_row.h"
#include <cstdint>

// The lights of the night (plan night-lights): the party's own lantern, the houses' lit windows, the fires brighter in
// the dark. All follow the sun under the horizon, none by day. GL-free; drawn by game/world_scene.cpp,
// game/exploration.cpp (ownLights) and the lit shader's window glow (Lighting::setWindowGlow).

// How dark it is, 0 while the sun is up to 1 with it well under the horizon. sunAt: Daylight::sunAt.
[[nodiscard]] float darknessOf(const Float3& sunAt);

// The lantern's strength outdoors, 0 to 1; none under Torchlight (`torchlight`), which is brighter and reaches farther.
[[nodiscard]] float lanternOf(const Daylight& day, bool torchlight);
constexpr float LANTERN_RADIUS = 10.f; // metres; Torchlight's least is 15

// A house's own number from its place: which of them goes to bed when.
[[nodiscard]] std::uint32_t houseSeed(float x, float z);

// The glow of a house's windows, 0 to 1 (plan night-lights; decor.tsv's `windows`): each house lights up at its own
// moment of the dusk; a home goes dark at its bedtime, BED_FROM to BED_TO minutes after midnight, and lights up again
// before a dark dawn; `late` burns all night, `dim` too, candles.
constexpr double BED_FROM = 22.5 * 60., BED_TO = 24.5 * 60.;
constexpr double WAKE_FROM = 5. * 60., WAKE_TO = 6.5 * 60.;
[[nodiscard]] float windowGlow(WindowLight kind, std::uint32_t seed, const Daylight& day);

// What a fire's light grows by in the dark: its strength and its reach.
struct FireAtNight {
	float strength = 1.f, reach = 1.f;
};
[[nodiscard]] FireAtNight fireAtNight(const Daylight& day);

#endif
