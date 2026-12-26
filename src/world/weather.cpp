#include "weather.h"

#include "calendar.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace {
constexpr float DEG = std::numbers::pi_v<float> / 180.f;
constexpr int BLOCKS_PER_DAY = 24 / WEATHER_BLOCK_HOURS;
constexpr double BLOCK_MINUTES = WEATHER_BLOCK_HOURS * 60.;

// The clouds lie on a flat field this high over the eye, FIELD wide round it, wrapping as they drift; seen from under
// it, the far ones sink towards the horizon and shrink.
constexpr float HEIGHT = 1000.f, FIELD = 8000.f, EDGE = 0.12f * FIELD; // they fade in over EDGE from the field's edge
constexpr float SPEED = 40.f; // per game minute: a puff crosses the sun in a few real seconds
constexpr int FEW_CLOUDS = 14;
constexpr float SUNLIGHT_UNDER_CLOUD = 0.3f, SUNLIGHT_OVERCAST = 0.3f;

struct Look {
	float clouds, overcast, falling;
};
constexpr std::array<Look, 7> LOOKS = {
	{{0.f, 0.f, 0.f},
	 {FEW_CLOUDS, 0.f, 0.f},
	 {MAX_CLOUDS, 0.f, 0.f},
	 {MAX_CLOUDS, 1.f, 0.f},
	 {MAX_CLOUDS, 1.f, 1.f},
	 {MAX_CLOUDS, 1.f, 1.f},
	 {0.f, 0.f, 0.f}}
};

std::uint32_t mix(std::uint32_t x) {
	x ^= x >> 16;
	x *= 0x7feb352du;
	x ^= x >> 15;
	x *= 0x846ca68bu;
	x ^= x >> 16;
	return x;
}

float unit(std::uint32_t h) { return static_cast<float>(h >> 8) / static_cast<float>(1u << 24); }

const Look& lookOf(SkyKind kind) { return LOOKS[static_cast<size_t>(kind)]; }

// The sky state of the block `index` blocks after day 1's midnight.
SkyKind kindOfBlock(long long index) {
	const long long day = index >= 0 ? index / BLOCKS_PER_DAY : (index - BLOCKS_PER_DAY + 1) / BLOCKS_PER_DAY;
	return skyKindAt(static_cast<int>(day) + 1, static_cast<int>(index - day * BLOCKS_PER_DAY));
}

Float3 scaled(const Float3& a, float k) { return {a[0] * k, a[1] * k, a[2] * k}; }

Float3 blend(const Float3& a, const Float3& b, float t) {
	return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}

float wrapped(float v) { return v - FIELD * std::floor(v / FIELD) - FIELD / 2.f; }

} // namespace

std::optional<SkyKind> skyKindNamed(std::string_view name) {
	constexpr std::array<std::string_view, 7> NAMES = {"clear", "few", "cloudy", "overcast", "rain", "snow", "mist"};
	for (size_t i = 0; i < NAMES.size(); i++)
		if (name == NAMES[i])
			return static_cast<SkyKind>(i);
	return std::nullopt;
}

SkyKind skyKindAt(int day, int block) {
	const std::uint32_t h = mix(
		mix(static_cast<std::uint32_t>(day) * 0x9e3779b9u) ^ static_cast<std::uint32_t>(block) * 0x85ebca6bu
	);
	const float u = unit(h);
	if (u < 0.35f)
		return SkyKind::Clear;
	if (u < 0.7f)
		return SkyKind::Few;
	if (u < 0.9f)
		return SkyKind::Cloudy;
	if (unit(mix(h)) >= RAIN_SHARE)
		return SkyKind::Overcast;
	return seasonOf(dateOf(day).month) == Season::Winter ? SkyKind::Snow : SkyKind::Rain;
}

bool mistyMorning(int day) {
	const float u = unit(mix(static_cast<std::uint32_t>(day) * 0x9e3779b9u ^ 0x6d157aceu));
	switch (seasonOf(dateOf(day).month)) {
	case Season::Spring:
		return u < 0.4f;
	case Season::Summer:
		return u < 0.2f;
	case Season::Autumn:
		return u < 0.5f;
	case Season::Winter:
		break;
	}
	return u < 0.15f;
}

float mistByHour(int dayOfYear, double minuteOfDay) {
	const double after = minuteOfDay - sunrise(dayOfYear); // minutes since the sun came up
	const double in = std::clamp((after + 75.) / 60., 0., 1.), out = std::clamp((120. - after) / 60., 0., 1.);
	return static_cast<float>(std::min(in, out));
}

Weather weatherAt(const GameTime& time, std::optional<SkyKind> forced) {
	Weather w;
	const int day = time.day();
	w.seed = mix(static_cast<std::uint32_t>(day) ^ 0x5eedc10du);
	w.windDeg = unit(mix(w.seed)) * 360.f;
	w.drift = static_cast<float>(time.minuteOfDay());
	Look look{};
	if (forced) {
		look = lookOf(*forced);
		w.snow = *forced == SkyKind::Snow;
	} else {
		const auto block = static_cast<long long>(std::floor(time.minutes / BLOCK_MINUTES));
		const SkyKind nowKind = kindOfBlock(block), beforeKind = kindOfBlock(block - 1);
		const Look& now = lookOf(nowKind);
		const Look& before = lookOf(beforeKind);
		const auto t = static_cast<float>(
			std::clamp((time.minutes - static_cast<double>(block) * BLOCK_MINUTES) / WEATHER_FADE_MINUTES, 0., 1.)
		);
		auto between = [t](float a, float b) { return a + (b - a) * t; };
		look = {
			between(before.clouds, now.clouds),
			between(before.overcast, now.overcast),
			between(before.falling, now.falling)
		};
		w.snow = nowKind == SkyKind::Snow || (now.falling == 0.f && beforeKind == SkyKind::Snow);
	}
	if (forced ? *forced == SkyKind::Mist : mistyMorning(day))
		w.mist = mistByHour(dayOfYear(day), time.minuteOfDay()) * (1.f - look.falling);
	w.clouds = look.clouds;
	w.overcast = look.overcast;
	w.falling = look.falling;
	return w;
}

std::vector<Puff> puffsOf(const Weather& weather) {
	std::vector<Puff> out;
	const float windX = std::sin(weather.windDeg * DEG), windZ = -std::cos(weather.windDeg * DEG);
	// A cloudy sky's clouds grow larger and greyer than a few clouds'.
	const float heavy = std::clamp((weather.clouds - FEW_CLOUDS) / (MAX_CLOUDS - FEW_CLOUDS), 0.f, 1.f);
	const float size = 1.f + 0.6f * heavy;
	for (int k = 0; k < MAX_CLOUDS && static_cast<float>(k) < weather.clouds; k++) {
		std::uint32_t h = mix(weather.seed ^ (static_cast<std::uint32_t>(k + 1) * 0x27d4eb2fu));
		auto next = [&] {
			h = mix(h + 0x9e3779b9u);
			return unit(h);
		};
		const float shown = std::clamp(weather.clouds - static_cast<float>(k), 0.f, 1.f) * (1.f - weather.overcast);
		const float cx = wrapped(next() * FIELD + windX * SPEED * weather.drift);
		const float cz = wrapped(next() * FIELD + windZ * SPEED * weather.drift);
		const float radius = (250.f + 300.f * next()) * size;
		const int puffs = 4 + static_cast<int>(next() * 3.f);
		for (int p = 0; p < puffs; p++) {
			const float along = (next() * 2.f - 1.f) * 0.9f * radius, aside = (next() * 2.f - 1.f) * 0.35f * radius;
			const float px = cx + windX * along - windZ * aside, pz = cz + windZ * along + windX * aside;
			const float len = std::hypot(px, HEIGHT, pz);
			const float edge = std::clamp((FIELD / 2.f - std::max(std::abs(cx), std::abs(cz))) / EDGE, 0.f, 1.f);
			Puff puff;
			puff.at = {px / len, HEIGHT / len, pz / len};
			puff.radiusDeg = std::atan(radius * (0.45f + 0.25f * next()) / len) / DEG;
			puff.flatten = std::max(HEIGHT / len, 0.2f);
			puff.alpha = shown * edge;
			puff.shade = (0.82f + 0.18f * next()) * (1.f - 0.15f * heavy);
			out.push_back(puff);
		}
	}
	return out;
}

float sunCover(const std::vector<Puff>& puffs, const Float3& sunAt) {
	float cover = 0.f;
	for (const Puff& p : puffs) {
		const float cosine = std::clamp(p.at[0] * sunAt[0] + p.at[1] * sunAt[1] + p.at[2] * sunAt[2], -1.f, 1.f);
		const float apart = std::acos(cosine) / DEG;
		cover = std::max(cover, std::clamp((p.radiusDeg - apart) / (0.4f * p.radiusDeg), 0.f, 1.f) * p.alpha);
	}
	return cover;
}

float sunlightOf(float cover, float overcast) {
	return (1.f - (1.f - SUNLIGHT_UNDER_CLOUD) * cover) * (1.f - (1.f - SUNLIGHT_OVERCAST) * overcast);
}

Clouds cloudsOver(const Weather& weather, const Daylight& day) {
	Clouds c;
	c.puffs = puffsOf(weather);
	for (size_t i = 0; i < 3; i++)
		c.light[i] = std::clamp(day.ambient[i] * 1.1f + day.sun[i] * 0.6f, 0.f, 1.f);
	c.overcast = weather.overcast;
	c.falling = weather.falling;
	c.snow = weather.snow;
	c.mist = weather.mist;
	c.windDeg = weather.windDeg;
	c.cover = day.sunAt[1] > 0.f ? sunCover(c.puffs, day.sunAt) : 0.f;
	c.sunlight = sunlightOf(c.cover, c.overcast);
	return c;
}

void dimDay(Daylight& day, const Clouds& clouds) {
	const float o = clouds.overcast;
	if (o > 0.f) {
		// The overcast's grey: the day's light, mostly drained of its colour, a touch of blue.
		Float3 grey{};
		for (size_t i = 0; i < 3; i++)
			grey[i] = day.ambient[i] * 1.2f + day.sun[i] * 0.35f;
		const float lum = (grey[0] + grey[1] + grey[2]) / 3.f;
		grey = blend(grey, {lum, lum, lum * 1.06f}, 0.75f);
		day.zenith = blend(day.zenith, scaled(grey, 0.92f), o);
		day.horizon = blend(day.horizon, grey, o);
		day.fogStart *= 1.f - 0.4f * o - 0.25f * clouds.falling;
		day.stars *= 1.f - o;
	}
	day.sun = scaled(day.sun, clouds.sunlight);
	if (clouds.mist > 0.f) { // lit by the sky at the horizon, most of its red drained
		const float lum = std::min((day.horizon[0] + day.horizon[1] + day.horizon[2]) / 3.f * 1.15f, 0.9f);
		day.mist = MIST_DENSITY * clouds.mist;
		day.mistColour = blend(day.horizon, {lum, lum * 1.01f, lum * 1.04f}, 0.78f);
	}
}

float glareOf(float offAxisDeg, float sunUp) {
	const float near = std::clamp(1.f - offAxisDeg / GLARE_ANGLE_DEG, 0.f, 1.f);
	return GLARE_MAX * near * near * std::clamp(sunUp * 3.f, 0.f, 1.f);
}

float glareLeft(const Clouds& clouds) {
	return (1.f - (1.f - SUNLIGHT_UNDER_CLOUD) * clouds.cover) * (1.f - clouds.overcast);
}
