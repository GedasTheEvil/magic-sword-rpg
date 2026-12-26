#include "nature_place.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr int RING_POINTS = 12;

// The mean of `of(x, z)` over a ring round the point.
template <typename Of> float ringMean(float x, float z, float radius, Of of) {
	float sum = 0.f;
	for (int i = 0; i < RING_POINTS; i++) {
		const float turn = 2.f * std::numbers::pi_v<float> * static_cast<float>(i) / RING_POINTS;
		sum += of(x + radius * std::cos(turn), z + radius * std::sin(turn));
	}
	return sum / RING_POINTS;
}

float segmentDistance(float x, float z, std::pair<float, float> a, std::pair<float, float> b) {
	const float dx = b.first - a.first, dz = b.second - a.second;
	const float length2 = dx * dx + dz * dz;
	const float t =
		length2 > 0.f ? std::clamp(((x - a.first) * dx + (z - a.second) * dz) / length2, 0.f, 1.f) : 0.f;
	return std::hypot(x - a.first - t * dx, z - a.second - t * dz);
}
} // namespace

float soundDistance(const RegionSound& sound, float x, float z) {
	std::pair from{sound.x, sound.z};
	float nearest = std::hypot(x - sound.x, z - sound.z);
	for (const std::pair<float, float>& to : sound.path) {
		nearest = std::min(nearest, segmentDistance(x, z, from, to));
		from = to;
	}
	return nearest;
}

NaturePlace naturePlace(const Region& region, float x, float z) {
	NaturePlace place;
	const auto wooded = [&](float px, float pz) { return region.surfaceAt(px, pz) == SurfaceKind::Forest ? 1.f : 0.f; };
	place.forest = 0.2f * wooded(x, z) + 0.4f * ringMean(x, z, FOREST_RING_M / 2.f, wooded) +
				   0.4f * ringMean(x, z, FOREST_RING_M, wooded);
	const auto ground = [&](float px, float pz) { return region.heightAt(px, pz); };
	const float over = region.heightAt(x, z) - ringMean(x, z, HEIGHT_RING_M, ground);
	place.height = std::clamp((over - HEIGHT_FROM_M) / (HEIGHT_FULL_M - HEIGHT_FROM_M), 0.f, 1.f);
	for (const RegionSound& sound : region.text.sounds) {
		const float past = std::max(soundDistance(sound, x, z) - sound.radius, 0.f);
		const float near = std::clamp(1.f - past / WATER_HEARD_M, 0.f, 1.f);
		float& heard = sound.kind == NatureSound::River ? place.river
					   : sound.kind == NatureSound::Lake ? place.lake
														 : place.bog;
		heard = std::max(heard, near * near);
	}
	return place;
}
