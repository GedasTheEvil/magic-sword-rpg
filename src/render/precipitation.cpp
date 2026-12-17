#include "precipitation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include "../world/weather.h"
#include "gl/batch.h"
#include "gl/gl_state.h"
#include "gl/matrix_stack.h"

namespace {
constexpr float HALF = 14.f; // the box's half width round the eye
constexpr float ABOVE = 10.f, BELOW = 4.f; // its top over the eye and its floor under it
constexpr float HEIGHT = ABOVE + BELOW;

struct Fall {
	int count; // at full strength
	float down, wind; // metres a second
	float alpha;
};
constexpr Fall RAIN = {4500, 9.f, 3.f, 0.6f}, SNOW = {2200, 1.1f, 0.7f, 0.85f};
constexpr float STREAK_SECONDS = 0.08f; // a rain streak: its drop's path over this long
constexpr float FLAKE = 0.035f; // a flake's half size, corner to middle
constexpr float SWAY = 0.35f; // a flake's sideways swing

std::uint32_t mix(std::uint32_t x) {
	x ^= x >> 16;
	x *= 0x7feb352du;
	x ^= x >> 15;
	x *= 0x846ca68bu;
	x ^= x >> 16;
	return x;
}

float unit(std::uint32_t h) { return static_cast<float>(h >> 8) / static_cast<float>(1u << 24); }

// `v` relative to `centre`, wrapped into [-span / 2, span / 2).
float wrapAround(float v, float centre, float span) {
	const float r = v - centre;
	return r - span * std::floor(r / span + 0.5f);
}

} // namespace

void Precipitation::draw(const Clouds& clouds, float x, float y, float z, float seconds) {
	if (clouds.falling <= 0.f)
		return;
	const Fall& fall = clouds.snow ? SNOW : RAIN;
	const int count = static_cast<int>(static_cast<float>(fall.count) * clouds.falling);
	const float bearing = clouds.windDeg * std::numbers::pi_v<float> / 180.f;
	const float wx = std::sin(bearing) * fall.wind, wz = -std::cos(bearing) * fall.wind;
	const float t = std::fmod(seconds, 3600.f);
	const Float3 c = clouds.light;
	static Batch drops;
	drops.style.kind = DefaultShader::Kind::Colour;
	const GlState saved = GlState::read();
	GlState pass = saved;
	pass.depthTest = true;
	pass.depthWrite = false;
	pass.blend = true;
	pass.blendSrc = GL_SRC_ALPHA;
	pass.blendDst = GL_ONE_MINUS_SRC_ALPHA;
	pass.cull = false;
	pass.apply();
	// The camera's right and up in the world: the flakes face the eye.
	const Mat4& mv = gMv.top();
	const Float3 right = {mv.at(0, 0), mv.at(0, 1), mv.at(0, 2)}, up = {mv.at(1, 0), mv.at(1, 1), mv.at(1, 2)};
	drops.begin(clouds.snow ? Primitive::Triangles : Primitive::Lines);
	for (int i = 0; i < count; i++) {
		std::uint32_t h = mix(static_cast<std::uint32_t>(i + 1) * 0x9e3779b9u);
		auto next = [&] {
			h = mix(h + 0x85ebca6bu);
			return unit(h);
		};
		const float bx = next() * 2.f * HALF, bz = next() * 2.f * HALF, by = next() * HEIGHT;
		float px = bx + wx * t, pz = bz + wz * t;
		if (clouds.snow) { // a flake swings as it drifts
			const float phase = next() * 2.f * std::numbers::pi_v<float>;
			px += std::sin(t * 0.9f + phase) * SWAY;
			pz += std::cos(t * 0.7f + phase) * SWAY;
		}
		const float dx = wrapAround(px, x, 2.f * HALF), dz = wrapAround(pz, z, 2.f * HALF);
		const float dy = wrapAround(by - fall.down * t, y + (ABOVE - BELOW) / 2.f, HEIGHT) + (ABOVE - BELOW) / 2.f;
		const float wx0 = x + dx, wy0 = y + dy, wz0 = z + dz;
		// Faded near the box's sides, so the wrap shows no edge, and right at the eye (a blot, not a drop).
		const float edge = std::min(HALF - std::max(std::abs(dx), std::abs(dz)), 3.f) / 3.f;
		const float near = std::clamp(std::hypot(dx, dy, dz) - 0.6f, 0.f, 1.f);
		const float a = fall.alpha * edge * near;
		if (!clouds.snow) {
			drops.colour(c[0], c[1], c[2], 0.f);
			drops.vertex(wx0 - wx * STREAK_SECONDS, wy0 + fall.down * STREAK_SECONDS, wz0 - wz * STREAK_SECONDS);
			drops.colour(c[0], c[1], c[2], a);
			drops.vertex(wx0, wy0, wz0);
			continue;
		}
		drops.colour(c[0], c[1], c[2], a);
		auto corner = [&](float sr, float su) {
			drops.vertex(
				wx0 + (right[0] * sr + up[0] * su) * FLAKE,
				wy0 + (right[1] * sr + up[1] * su) * FLAKE,
				wz0 + (right[2] * sr + up[2] * su) * FLAKE
			);
		};
		corner(0.f, -1.f); // a small diamond
		corner(1.f, 0.f);
		corner(0.f, 1.f);
		corner(0.f, -1.f);
		corner(0.f, 1.f);
		corner(-1.f, 0.f);
	}
	drops.end();
	drops.colour(1.f, 1.f, 1.f, 1.f);
	saved.apply();
}
