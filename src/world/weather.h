#ifndef WEATHER_H
#define WEATHER_H

#include "daylight.h"
#include "game_time.h"
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

// The weather (plan weather-sunlight): visual only, no effect on play. A sky state per few game hours, picked from the
// date and the hour by a seeded hash (the same day always has the same sky); clouds drift over the dome with the day's
// wind and dim the sun as they cross it; overcast greys the whole sky. Looking at the sun washes the view white
// (glare). GL-free; the clouds' sprites and the glare's wash: render/sky.*, game/exploration.cpp.

// Rain and Snow (plan rain): an overcast sky that falls; snow in the winter months, rain else.
// Mist (plan morning-mist) is never hashed: a forced clear day whose morning is misty.
enum class SkyKind : std::uint8_t { Clear, Few, Cloudy, Overcast, Rain, Snow, Mist };

constexpr int WEATHER_BLOCK_HOURS = 3; // a sky state lasts this long
constexpr double WEATHER_FADE_MINUTES = 10.; // game minutes from one sky state into the next
constexpr int MAX_CLOUDS = 32; // a cloudy sky's
constexpr float RAIN_SHARE = 0.6f;

// "clear", "few", "cloudy", "overcast", "rain", "snow", "mist"; none for anything else.
[[nodiscard]] std::optional<SkyKind> skyKindNamed(std::string_view name);
// The sky state of game day `day` (1 the first) in its `block` (0 from midnight, WEATHER_BLOCK_HOURS each): clear 35%,
// few clouds 35%, cloudy 20%, overcast 10%; of the overcast hours RAIN_SHARE fall (plan rain), as snow in winter.
[[nodiscard]] SkyKind skyKindAt(int day, int block);

// Morning mist (plan morning-mist): whether game day `day` has one (hashed; half the autumn mornings, two in five in
// spring, one in five in summer, one in seven in winter), and its strength by the hour, 0 to 1: gathering over the hour
// before sunrise, full until an hour after it, gone two hours after it.
[[nodiscard]] bool mistyMorning(int day);
[[nodiscard]] float mistByHour(int dayOfYear, double minuteOfDay);
constexpr float MIST_DENSITY = 0.034f; // per metre at the water, at full strength

// The sky now: how many cloud sprites show (the last one fading in or out), the overcast's share, the day's wind.
struct Weather {
	float clouds = 0.f; // 0 to MAX_CLOUDS
	float overcast = 0.f; // 0 to 1
	float falling = 0.f; // rain or snow falling, 0 to 1 (plan rain)
	bool snow = false; // what falls is snow
	float mist = 0.f; // the morning mist's strength, 0 to 1; rain and snow wash it out
	float windDeg = 0.f; // the way the clouds drift, a compass bearing
	float drift = 0.f; // game minutes the clouds have drifted since midnight
	std::uint32_t seed = 0; // the day's cloud layout
};
// `forced`: that state all day (--weather, a script's `weather`); else the hashed one, faded from the block before.
[[nodiscard]] Weather weatherAt(const GameTime& time, std::optional<SkyKind> forced);

// A soft puff of cloud on the sky dome: a cloud is a few of them.
struct Puff {
	Float3 at{}; // unit, towards it
	float radiusDeg = 0.f; // its angular radius across
	float flatten = 1.f; // its height over its width: low puffs are seen aslant
	float alpha = 0.f; // 0 to 1: faded in, near the edge of the cloud field, under overcast
	float shade = 1.f; // its grey, 1 white
};

// What the weather does to the sky and the light this frame.
struct Clouds {
	std::vector<Puff> puffs;
	Float3 light{}; // the clouds' colour, lit by the day's sun and sky (orange at dusk, dark at night)
	float overcast = 0.f;
	float falling = 0.f; // rain or snow, 0 to 1 (plan rain)
	bool snow = false;
	float mist = 0.f; // the morning mist's strength, 0 to 1
	float windDeg = 0.f; // the way it drifts
	float cover = 0.f; // how much of the sun a cloud covers, 0 to 1 (the largest)
	float sunlight = 1.f; // what reaches the ground of the sun's light: sun *= this
};

// The puffs of the weather's clouds, drifted.
[[nodiscard]] std::vector<Puff> puffsOf(const Weather& weather);
// How much of the sun at `sunAt` the puffs cover: per puff, its angular distance against its radius (a soft edge),
// times its alpha; the largest.
[[nodiscard]] float sunCover(const std::vector<Puff>& puffs, const Float3& sunAt);
// The sun's share left: 1 - 0.7 * cover under clouds, times 0.3 under a full overcast.
[[nodiscard]] float sunlightOf(float cover, float overcast);
// The weather over the clear `day`: the puffs, their colour, the cover and the sunlight.
[[nodiscard]] Clouds cloudsOver(const Weather& weather, const Daylight& day);
// The day as the weather leaves it: the sun dimmed by the sunlight; under overcast the sky a flat grey of the day's
// light, no stars, the haze greyer and nearer; nearer still while rain or snow falls (plan rain); the morning mist,
// white in the sky's light. The ambient stays.
void dimDay(Daylight& day, const Clouds& clouds);

// The glare's strength, 0 to GLARE_MAX: steep as the view turns to the sun (0 beyond GLARE_ANGLE_DEG off the view's
// axis), times the sun's height (`sunUp` the sine of its elevation: 0 under the horizon, weak at dawn and dusk). The
// caller multiplies what the clouds leave and how much of the sun is in the open.
constexpr float GLARE_ANGLE_DEG = 35.f, GLARE_MAX = 0.92f;
[[nodiscard]] float glareOf(float offAxisDeg, float sunUp);
// The glare's share the clouds leave: the sunlight under a cloud, none under overcast.
[[nodiscard]] float glareLeft(const Clouds& clouds);

#endif
