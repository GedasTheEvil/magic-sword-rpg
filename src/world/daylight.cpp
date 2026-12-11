#include "daylight.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float DEG = std::numbers::pi_v<float> / 180.f;
// The fair day's sun: bearing and height (an afternoon in the south-west), its warm light and the blue sky's.
constexpr float SUN_AZIMUTH = 215.f;
constexpr float SUN_ELEVATION = 38.f;
constexpr Float3 SUN = {0.95f, 0.88f, 0.74f};
constexpr Float3 SKY_LIGHT = {0.34f, 0.38f, 0.46f};
constexpr Float3 ZENITH = {0.3f, 0.5f, 0.85f};
constexpr Float3 HORIZON = {0.72f, 0.8f, 0.88f};
constexpr float HAZE_START = 120.f; // the near ground stays clear
constexpr float HAZE_AT_FAR = 0.985f; // the share at the far clip: its edge lost in the sky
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

Float3 skyColour(const Daylight& day, float up) {
	// The horizon's pale band stays narrow: the blue deepens fast over the first degrees.
	const float t = std::sqrt(std::clamp(up, 0.f, 1.f));
	Float3 c{};
	for (size_t i = 0; i < c.size(); i++)
		c[i] = day.horizon[i] + (day.zenith[i] - day.horizon[i]) * t;
	return c;
}

Daylight fairDay(float farClip) {
	Daylight d;
	d.sunDir = sunDirection(SUN_AZIMUTH, SUN_ELEVATION);
	d.sun = SUN;
	d.ambient = SKY_LIGHT;
	d.zenith = ZENITH;
	d.horizon = HORIZON;
	d.fogStart = HAZE_START;
	d.fogDensity = hazeDensity(HAZE_START, farClip, HAZE_AT_FAR);
	return d;
}
