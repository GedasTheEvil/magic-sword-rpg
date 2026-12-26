#include "sky.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>
#include "../world/daylight.h"
#include "../world/weather.h"
#include "gl/batch.h"
#include "gl/gl_state.h"
#include "gl/matrix_stack.h"

namespace {
constexpr float RADIUS = 400.f; // inside the far clip; depth plays no part
constexpr int SEGMENTS = 32; // round the horizon
// The bands' heights in degrees, dense near the horizon where the gradient is steep; the first ones below it.
constexpr float BANDS[] = {-90.f, -10.f, 0.f, 2.f, 5.f, 10.f, 18.f, 30.f, 45.f, 65.f, 90.f};
constexpr float DEG = std::numbers::pi_v<float> / 180.f;

// The sky's bodies (plan time-of-day): their angular radius (larger than life, as games draw them) and colours.
constexpr float SUN_RADIUS_DEG = 1.8f, MOON_RADIUS_DEG = 1.4f;
constexpr Float3 SUN_HIGH = {1.f, 0.97f, 0.86f}, SUN_LOW = {1.f, 0.55f, 0.28f}, MOON_FACE = {0.86f, 0.88f, 0.95f};
constexpr int STARS = 450;
constexpr float STAR_SIZE = 0.75f; // metres at RADIUS: a pixel or two

struct Star {
	Float3 at; // unit, above the horizon
	float bright; // 0.4 to 1
};

// The same sky every night: a fixed scatter above the horizon.
const std::vector<Star>& stars() {
	static const std::vector<Star> ALL = [] {
		std::vector<Star> out;
		std::uint32_t seed = 0x5ca77e2u;
		auto next = [&] {
			seed = seed * 1664525u + 1013904223u;
			return static_cast<float>(seed >> 8) / static_cast<float>(1u << 24);
		};
		while (out.size() < STARS) {
			const float azimuth = next() * 360.f, up = next(); // up: the sine of the height, even over the dome
			if (up < 0.05f)
				continue;
			out.push_back({sunDirection(azimuth, std::asin(up) / DEG), 0.4f + 0.6f * next() * next()});
		}
		return out;
	}();
	return ALL;
}

Float3 mixed(const Float3& a, const Float3& b, float t) {
	return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}

// Two unit vectors across `at`: the plane a disc or a star lies in.
void across(const Float3& at, Float3& u, Float3& v) {
	const Float3 up = std::abs(at[1]) > 0.95f ? Float3{1.f, 0.f, 0.f} : Float3{0.f, 1.f, 0.f};
	u = {up[1] * at[2] - up[2] * at[1], up[2] * at[0] - up[0] * at[2], up[0] * at[1] - up[1] * at[0]};
	const float len = std::hypot(u[0], u[1], u[2]);
	u = {u[0] / len, u[1] / len, u[2] / len};
	v = {at[1] * u[2] - at[2] * u[1], at[2] * u[0] - at[0] * u[2], at[0] * u[1] - at[1] * u[0]};
}

void disc(Batch& b, const Float3& at, float radiusDeg, const Float3& c) {
	Float3 u{}, v{};
	across(at, u, v);
	const float r = RADIUS * std::tan(radiusDeg * DEG);
	b.begin(Primitive::TriangleFan);
	b.colour(c[0], c[1], c[2]);
	b.vertex(at[0] * RADIUS, at[1] * RADIUS, at[2] * RADIUS);
	for (int s = 0; s <= 20; s++) {
		const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(s) / 20.f;
		const float cu = std::cos(a) * r, sv = std::sin(a) * r;
		b.vertex(
			at[0] * RADIUS + u[0] * cu + v[0] * sv,
			at[1] * RADIUS + u[1] * cu + v[1] * sv,
			at[2] * RADIUS + u[2] * cu + v[2] * sv
		);
	}
	b.end();
}

// The stars, each mixed into the sky behind it by the night's share: they come out as the dusk deepens.
void drawStars(Batch& b, const Daylight& day) {
	b.begin(Primitive::Triangles);
	for (const Star& s : stars()) {
		const Float3 c = mixed(skyColour(day, s.at[1]), {1.f, 1.f, 0.95f}, day.stars * s.bright);
		b.colour(c[0], c[1], c[2]);
		Float3 u{}, v{};
		across(s.at, u, v);
		const float k = STAR_SIZE * (0.6f + 0.4f * s.bright);
		auto corner = [&](float a, float bb) {
			b.vertex(
				s.at[0] * RADIUS + (u[0] * a + v[0] * bb) * k,
				s.at[1] * RADIUS + (u[1] * a + v[1] * bb) * k,
				s.at[2] * RADIUS + (u[2] * a + v[2] * bb) * k
			);
		};
		corner(-1.f, -1.f);
		corner(1.f, -1.f);
		corner(1.f, 1.f);
		corner(-1.f, -1.f);
		corner(1.f, 1.f);
		corner(-1.f, 1.f);
	}
	b.end();
}

// The clouds (plan weather-sunlight): each puff a soft disc, opaque in the middle and fading to its rim, squashed
// upright as it sinks towards the horizon, in the clouds' light.
void drawClouds(Batch& b, const Clouds& clouds) {
	constexpr int RIM = 18;
	constexpr float INNER = 0.55f; // the opaque core's share of the radius
	for (const Puff& p : clouds.puffs) {
		if (p.alpha <= 0.f)
			continue;
		Float3 u{}, v{};
		across(p.at, u, v);
		const float r = RADIUS * std::tan(p.radiusDeg * DEG);
		const Float3 c = {clouds.light[0] * p.shade, clouds.light[1] * p.shade, clouds.light[2] * p.shade};
		auto ring = [&](float a, float share, float alpha) {
			const float cu = std::cos(a) * r * share, sv = std::sin(a) * r * share * p.flatten;
			b.colour(c[0], c[1], c[2], alpha);
			b.vertex(
				p.at[0] * RADIUS + u[0] * cu + v[0] * sv,
				p.at[1] * RADIUS + u[1] * cu + v[1] * sv,
				p.at[2] * RADIUS + u[2] * cu + v[2] * sv
			);
		};
		b.begin(Primitive::TriangleFan);
		b.colour(c[0], c[1], c[2], p.alpha);
		b.vertex(p.at[0] * RADIUS, p.at[1] * RADIUS, p.at[2] * RADIUS);
		for (int s = 0; s <= RIM; s++)
			ring(2.f * std::numbers::pi_v<float> * static_cast<float>(s) / RIM, INNER, p.alpha * 0.85f);
		b.end();
		b.begin(Primitive::QuadStrip);
		for (int s = 0; s <= RIM; s++) {
			const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(s) / RIM;
			ring(a, INNER, p.alpha * 0.85f);
			ring(a, 1.f, 0.f);
		}
		b.end();
	}
	b.colour(1.f, 1.f, 1.f, 1.f);
}

} // namespace

void Sky::draw(const Daylight& day, const Clouds& clouds, float x, float y, float z, float eyeHeight) {
	static Batch dome;
	dome.style.kind = DefaultShader::Kind::Colour;
	const GlState saved = GlState::read();
	GlState pass = saved;
	pass.depthTest = false;
	pass.depthWrite = false;
	pass.blend = false;
	pass.cull = false;
	pass.apply();
	gMv.push();
	gMv.translate(x, y, z);
	for (size_t b = 0; b + 1 < std::size(BANDS); b++) {
		dome.begin(Primitive::QuadStrip);
		for (int s = 0; s <= SEGMENTS; s++) {
			const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(s) / SEGMENTS;
			for (const float el : {BANDS[b], BANDS[b + 1]}) {
				const float up = std::sin(el * DEG), round = std::cos(el * DEG);
				const Float3 c = mixed(skyColour(day, up), day.mistColour, mistToSky(up, eyeHeight, day.mist));
				dome.colour(c[0], c[1], c[2]);
				dome.vertex(RADIUS * round * std::sin(a), RADIUS * up, -RADIUS * round * std::cos(a));
			}
		}
		dome.end();
	}
	if (day.stars > 0.f)
		drawStars(dome, day);
	// The moon: pale in the day sky, bright at night; the sun, warmer as it sinks. Under the horizon the ground hides
	// them (the dome's lower half is the horizon's colour); the overcast hides them in its grey.
	const float open = 1.f - clouds.overcast;
	if (day.moonAt[1] > -0.03f && open > 0.f)
		disc(
			dome,
			day.moonAt,
			MOON_RADIUS_DEG,
			mixed(skyColour(day, day.moonAt[1]), MOON_FACE, (0.3f + 0.7f * day.stars) * open)
		);
	if (day.sunAt[1] > -0.03f && open > 0.f)
		disc(
			dome,
			day.sunAt,
			SUN_RADIUS_DEG,
			mixed(
				skyColour(day, day.sunAt[1]),
				mixed(SUN_LOW, SUN_HIGH, std::clamp(day.sunAt[1] * 4.f, 0.f, 1.f)),
				open
			)
		);
	if (!clouds.puffs.empty()) {
		pass.blend = true;
		pass.blendSrc = GL_SRC_ALPHA;
		pass.blendDst = GL_ONE_MINUS_SRC_ALPHA;
		pass.apply();
		drawClouds(dome, clouds);
	}
	gMv.pop();
	saved.apply();
}
