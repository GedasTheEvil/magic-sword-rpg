#include "daylight.h"

#include "calendar.h"
#include "game_time.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float DEG = std::numbers::pi_v<float> / 180.f;
constexpr float HAZE_AT_FAR = 0.985f; // the share at the far clip: its edge lost in the sky

// The sky by the sun's height: night, twilight, the sun on the horizon, low and warm, the full day (outdoor-lighting's
// fair day). Between two, a straight blend.
struct Look {
	float elevation;
	Float3 sun, ambient, zenith, horizon;
	float hazeStart; // the near ground stays clear; at night the dark closes in
};
constexpr Look LOOKS[] = {
	{-12.f, {}, {0.1f, 0.12f, 0.2f}, {0.015f, 0.025f, 0.07f}, {0.05f, 0.07f, 0.13f}, 45.f},
	{-6.f, {}, {0.13f, 0.13f, 0.2f}, {0.05f, 0.07f, 0.18f}, {0.3f, 0.2f, 0.28f}, 70.f},
	{0.f, {0.85f, 0.38f, 0.18f}, {0.2f, 0.17f, 0.22f}, {0.2f, 0.25f, 0.45f}, {0.92f, 0.48f, 0.28f}, 100.f},
	{4.f, {1.f, 0.66f, 0.4f}, {0.28f, 0.27f, 0.32f}, {0.27f, 0.4f, 0.7f}, {0.92f, 0.68f, 0.5f}, 115.f},
	{12.f, {0.95f, 0.88f, 0.74f}, {0.34f, 0.38f, 0.46f}, {0.3f, 0.5f, 0.85f}, {0.72f, 0.8f, 0.88f}, 120.f},
};
// The sun's light goes out this far under the horizon; the moon's comes in over the next degrees.
constexpr float SUN_GONE = -5.f, MOON_FULL = -12.f;
constexpr Float3 MOON = {0.2f, 0.24f, 0.38f};

Float3 blend(const Float3& a, const Float3& b, float t) {
	return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}

Float3 scaled(const Float3& a, float k) { return {a[0] * k, a[1] * k, a[2] * k}; }

} // namespace

Float3 sunDirection(float azimuthDeg, float elevationDeg) {
	const float a = azimuthDeg * DEG, e = elevationDeg * DEG;
	return {std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)};
}

float hazeAt(float distance, float start, float density) {
	return 1.f - std::exp(-density * std::max(distance - start, 0.f));
}

float hazeDensity(float start, float distance, float share) {
	if (distance <= start)
		return 0.f;
	return -std::log(1.f - std::clamp(share, 0.f, 0.9999f)) / (distance - start);
}

float mistAt(float distance, float eyeHeight, float pointHeight, float density) {
	float rise = (pointHeight - eyeHeight) / MIST_FALL;
	if (std::abs(rise) < 0.01f)
		rise = 0.01f;
	const float mean = std::exp(-eyeHeight / MIST_FALL) * (1.f - std::exp(-rise)) / rise; // the density along the way
	return 1.f - std::exp(-density * mean * std::max(distance - MIST_START, 0.f));
}

float mistToSky(float up, float eyeHeight, float density) {
	// Up, all of the layer over the eye; down, what lies between the eye and its foot.
	const float over = std::exp(-eyeHeight / MIST_FALL);
	const float depth = up >= 0.f ? over : std::max(1.f - over, over);
	return 1.f - std::exp(-density * MIST_FALL * depth / std::max(std::abs(up), 0.01f));
}

Float3 skyColour(const Daylight& day, float up) {
	// The horizon's pale band stays narrow: the blue deepens fast over the first degrees.
	const float t = std::sqrt(std::clamp(up, 0.f, 1.f));
	Float3 c{};
	for (size_t i = 0; i < c.size(); i++)
		c[i] = day.horizon[i] + (day.zenith[i] - day.horizon[i]) * t;
	return c;
}

Daylight dayAt(int dayOfYear, double minuteOfDay, float farClip) {
	const float e = sunElevation(dayOfYear, minuteOfDay), az = sunAzimuth(dayOfYear, minuteOfDay);
	Daylight d;
	d.minute = minuteOfDay;
	d.sunAt = sunDirection(az, e);
	d.moonAt = sunDirection(az + 180.f, -e); // across the sky from the sun: up all night, highest at midnight
	const Look* lo = &LOOKS[0];
	const Look* hi = &LOOKS[0];
	float t = 0.f;
	if (e >= LOOKS[std::size(LOOKS) - 1].elevation)
		lo = hi = &LOOKS[std::size(LOOKS) - 1];
	else if (e > LOOKS[0].elevation)
		for (size_t i = 0; i + 1 < std::size(LOOKS); i++)
			if (e <= LOOKS[i + 1].elevation) {
				lo = &LOOKS[i];
				hi = &LOOKS[i + 1];
				t = (e - lo->elevation) / (hi->elevation - lo->elevation);
				break;
			}
	d.ambient = blend(lo->ambient, hi->ambient, t);
	d.zenith = blend(lo->zenith, hi->zenith, t);
	d.horizon = blend(lo->horizon, hi->horizon, t);
	d.fogStart = lo->hazeStart + (hi->hazeStart - lo->hazeStart) * t;
	d.fogDensity = hazeDensity(d.fogStart, farClip, HAZE_AT_FAR);
	if (e >= SUN_GONE) { // the sun lights, fading out as it sinks under the horizon
		d.sunDir = sunDirection(az, std::max(e, 0.f));
		d.sun = e >= 0.f ? blend(lo->sun, hi->sun, t) : scaled(LOOKS[2].sun, (e - SUN_GONE) / -SUN_GONE);
	} else { // the moon's cold light, coming in as the dusk deepens
		d.sunDir = d.moonAt;
		d.sun = scaled(MOON, std::clamp((e - SUN_GONE) / (MOON_FULL - SUN_GONE), 0.f, 1.f));
	}
	d.stars = std::clamp((-e - 4.f) / 8.f, 0.f, 1.f);
	return d;
}

Daylight fairDay(float farClip) { return dayAt(dayOfYear(1), FAIR_MINUTE, farClip); }
