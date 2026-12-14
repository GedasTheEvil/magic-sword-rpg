// The sun's shadow cascades (plan realistic-shadows): the view's slices, their fit from the sun, the snap to texels.
#include "../../external/doctest/doctest.h"
#include "../../src/render/sun_shadow.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr float TAN_Y = 0.7002f; // tan(35 degrees): the game's 70 degree view
constexpr float TAN_X = TAN_Y * 16.f / 9.f;

// A camera at (x, y, z) turned yawDeg round y and pitched pitchDeg: its world-to-eye view, as DrawScene builds it.
Mat4 cameraView(float x, float y, float z, float yawDeg, float pitchDeg) {
	return Mat4::rotation(-pitchDeg, 1.f, 0.f, 0.f) * Mat4::rotation(-yawDeg, 0.f, 1.f, 0.f) *
		   Mat4::translation(-x, -y, -z);
}

Vec4 eyePoint(float x, float y, float z) { return {x, y, z, 1.f}; }

// The slice's eight corners, eye space.
std::array<Vec4, 8> corners(float near, float far) {
	std::array<Vec4, 8> out{};
	size_t i = 0;
	for (const float d : {near, far})
		for (const float sx : {-1.f, 1.f})
			for (const float sy : {-1.f, 1.f})
				out[i++] = eyePoint(sx * d * TAN_X, sy * d * TAN_Y, -d);
	return out;
}
} // namespace

TEST_CASE("rigidInverse: undoes the camera's view") {
	const Mat4 view = cameraView(120.f, 3.f, 260.f, 37.f, -12.f);
	const Mat4 both = SunShadow::rigidInverse(view) * view;
	for (int r = 0; r < 4; r++)
		for (int c = 0; c < 4; c++)
			CHECK(both.at(r, c) == doctest::Approx(r == c ? 1.f : 0.f).epsilon(1e-4));
}

TEST_CASE("sunView: looks away from the sun, the sun's way is its +z") {
	const Vec3 sun = {-0.4f, 0.6f, 0.69282f};
	const Mat4 v = SunShadow::sunView(sun);
	const Vec4 toSun = v * Vec4{sun.x, sun.y, sun.z, 0.f};
	CHECK(toSun.x == doctest::Approx(0.f).epsilon(1e-5));
	CHECK(toSun.y == doctest::Approx(0.f).epsilon(1e-5));
	CHECK(toSun.z == doctest::Approx(1.f).epsilon(1e-4));
	// The sun straight up: still a view (no zero axis).
	const Vec4 up = SunShadow::sunView({0.f, 1.f, 0.f}) * Vec4{0.f, 1.f, 0.f, 0.f};
	CHECK(up.z == doctest::Approx(1.f));
}

TEST_CASE("sliceSphere: holds the slice's corners, the same size however near") {
	for (const auto& [near, far] : {std::array{0.1f, 12.f}, std::array{12.f, 40.f}, std::array{40.f, 120.f}}) {
		const SunShadow::Sphere s = SunShadow::sliceSphere(TAN_X, TAN_Y, near, far);
		for (const Vec4& c : corners(near, far))
			CHECK(std::hypot(c.x, c.y, c.z + s.z) <= s.radius * 1.0001f);
	}
}

TEST_CASE("fit: the slice lies in the cascade's map, from any camera") {
	const Vec3 sun = {-0.45f, 0.62f, 0.64f};
	for (const float yaw : {0.f, 75.f, 190.f, 300.f}) {
		const Mat4 eyeToWorld = SunShadow::rigidInverse(cameraView(150.f, 4.f, 262.f, yaw, -10.f));
		const SunShadow::Cascade k = SunShadow::fit(eyeToWorld, sun, TAN_X, TAN_Y, 12.f, 40.f);
		for (const Vec4& c : corners(12.f, 40.f)) {
			const Vec4 p = k.worldToClip * (eyeToWorld * c);
			CHECK(std::fabs(p.x) <= 1.f);
			CHECK(std::fabs(p.y) <= 1.f);
			CHECK(std::fabs(p.z) <= 1.f);
		}
		// A caster up the sun's way, past the slice, is still in the depth range.
		const Vec4 mid = eyeToWorld * eyePoint(0.f, 0.f, -26.f);
		const float up = 50.f;
		const Vec4 high = k.worldToClip * Vec4{mid.x + sun.x * up, mid.y + sun.y * up, mid.z + sun.z * up, 1.f};
		CHECK(high.z > -1.f);
	}
}

TEST_CASE("fit: the map moves by whole texels as the party walks: the shadows stay put") {
	const Vec3 sun = {-0.45f, 0.62f, 0.64f};
	const Vec4 post = {151.3f, 2.f, 240.7f, 1.f}; // a fixed point in the world, near the view
	float firstFraction = -1.f;
	for (int step = 0; step < 6; step++) {
		const float z = 262.f - 0.37f * static_cast<float>(step);
		const Mat4 eyeToWorld = SunShadow::rigidInverse(cameraView(150.f, 4.f, z, 8.f * static_cast<float>(step), 0.f));
		const SunShadow::Cascade k = SunShadow::fit(eyeToWorld, sun, TAN_X, TAN_Y, 0.1f, 12.f);
		const Vec4 p = k.worldToClip * post;
		// Where the post falls within its texel: the same every frame.
		const float texels = (p.x + 1.f) / 2.f * static_cast<float>(SunShadow::MAP_SIZE);
		const float fraction = texels - std::floor(texels);
		if (firstFraction < 0.f)
			firstFraction = fraction;
		const float drift = std::fabs(fraction - firstFraction);
		CHECK(std::min(drift, 1.f - drift) < 0.01f);
		CHECK(
			k.texel ==
			doctest::Approx(2.f * SunShadow::sliceSphere(TAN_X, TAN_Y, 0.1f, 12.f).radius / 1024.f).epsilon(0.01)
		);
	}
}

TEST_CASE("strength: none at night, full once the sun is up") {
	CHECK(SunShadow::strength(-0.3f) == 0.f);
	CHECK(SunShadow::strength(0.f) == 0.f);
	CHECK(SunShadow::strength(0.08f) > 0.f);
	CHECK(SunShadow::strength(0.08f) < 1.f);
	CHECK(SunShadow::strength(0.5f) == 1.f);
}

TEST_CASE("cascades: each ends past the last") {
	for (size_t k = 1; k < SunShadow::SPLITS.size(); k++)
		CHECK(SunShadow::SPLITS[k] > SunShadow::SPLITS[k - 1]);
	CHECK(SunShadow::SPLITS.back() > SunShadow::FADE);
}
