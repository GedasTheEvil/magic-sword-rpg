#include "night_lights.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float RAD = std::numbers::pi_v<float> / 180.f;
constexpr float DUSK = 1.f, DARK = -7.f; // the sun's height, degrees, the lights begin at and are full at
constexpr float DIM = 0.45f;
constexpr double MINUTES = 24. * 60., FADE = 3.; // a candle put out or lit, minutes

float unit(std::uint32_t h) { return static_cast<float>(h & 0xffffu) / 65535.f; }

// 0 before `from`, 1 past FADE minutes after it.
float since(double minute, double from) { return static_cast<float>(std::clamp((minute - from) / FADE, 0., 1.)); }
} // namespace

float darknessOf(const Float3& sunAt) {
	const float height = std::asin(std::clamp(sunAt[1], -1.f, 1.f)) / RAD;
	return std::clamp((DUSK - height) / (DUSK - DARK), 0.f, 1.f);
}

float lanternOf(const Daylight& day, bool torchlight) { return torchlight ? 0.f : darknessOf(day.sunAt); }

std::uint32_t houseSeed(float x, float z) {
	std::uint32_t h = static_cast<std::uint32_t>(std::lround(x * 100.f)) * 0x9e3779b9u ^
					  static_cast<std::uint32_t>(std::lround(z * 100.f)) * 0x85ebca6bu;
	h ^= h >> 15;
	h *= 0x7feb352du;
	return h ^ h >> 14;
}

float windowGlow(WindowLight kind, std::uint32_t seed, const Daylight& day) {
	if (kind == WindowLight::Dark)
		return 0.f;
	// Lit once it is dark enough for this house, a third to two thirds into the dusk; full as the night is.
	const float lit = std::clamp((darknessOf(day.sunAt) - 0.15f - 0.35f * unit(seed)) / 0.25f, 0.f, 1.f);
	if (kind == WindowLight::Dim)
		return DIM * lit;
	if (kind == WindowLight::Late)
		return lit;
	const double bed = BED_FROM + (BED_TO - BED_FROM) * unit(seed >> 8);
	const double wake = WAKE_FROM + (WAKE_TO - WAKE_FROM) * unit(seed >> 16);
	// Minutes on the clock from noon to noon, so that a bedtime past midnight is no special case.
	const double now = day.minute < MINUTES / 2. ? day.minute + MINUTES : day.minute;
	return lit * std::max(1.f - since(now, bed), since(now, wake + MINUTES));
}

FireAtNight fireAtNight(const Daylight& day) {
	const float dark = darknessOf(day.sunAt);
	return {1.f + 0.5f * dark, 1.f + 0.45f * dark};
}
