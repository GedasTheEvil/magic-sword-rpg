#include "sun_shadow.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float SUN_LOW = 0.03f; // sunDir.y where its shadows start to show (about 2 degrees up)
constexpr float SUN_FULL = 0.15f; // and where they are full (about 9 degrees)

Vec3 cross(const Vec3& a, const Vec3& b) {
	return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vec3 normalised(const Vec3& v) {
	const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	return l > 0.f ? Vec3{v.x / l, v.y / l, v.z / l} : Vec3{0.f, 1.f, 0.f};
}
} // namespace

Mat4 SunShadow::rigidInverse(const Mat4& view) {
	Mat4 r;
	for (size_t c = 0; c < 3; c++)
		for (size_t row = 0; row < 3; row++)
			r.m[c * 4 + row] = view.m[row * 4 + c]; // the rotation's transpose
	for (size_t row = 0; row < 3; row++)
		r.m[12 + row] = -(r.m[row] * view.m[12] + r.m[4 + row] * view.m[13] + r.m[8 + row] * view.m[14]);
	return r;
}

Mat4 SunShadow::sunView(const Vec3& sunDir) {
	const Vec3 back = normalised(sunDir); // the view's z: it looks down -z, away from the sun
	const Vec3 up0 = std::fabs(back.y) > 0.99f ? Vec3{0.f, 0.f, -1.f} : Vec3{0.f, 1.f, 0.f};
	const Vec3 side = normalised(cross(up0, back));
	const Vec3 up = cross(back, side);
	Mat4 v;
	const std::array<Vec3, 3> rows = {side, up, back};
	for (size_t row = 0; row < 3; row++) {
		v.m[0 + row] = rows[row].x;
		v.m[4 + row] = rows[row].y;
		v.m[8 + row] = rows[row].z;
	}
	return v;
}

SunShadow::Sphere SunShadow::sliceSphere(float tanX, float tanY, float near, float far) {
	// The middle on the axis where the near and the far corners are equally far: (1 + k^2)(near + far) / 2, k the
	// corners' spread; past the far plane the far corners alone bound it.
	const float k2 = tanX * tanX + tanY * tanY;
	const float z = std::min((1.f + k2) * (near + far) / 2.f, far);
	const float farRing2 = far * far * k2;
	return {z, std::sqrt(farRing2 + (far - z) * (far - z))};
}

SunShadow::Cascade
SunShadow::fit(const Mat4& eyeToWorld, const Vec3& sunDir, float tanX, float tanY, float near, float far, int mapSize) {
	const Sphere s = sliceSphere(tanX, tanY, near, far);
	// A whole number of centimetres: the same size frame to frame, whatever the rounding.
	const float radius = std::ceil(s.radius * 100.f) / 100.f;
	const Mat4 view = sunView(sunDir);
	const Vec4 centre = view * (eyeToWorld * Vec4{0.f, 0.f, -s.z, 1.f});
	const float texel = 2.f * radius / static_cast<float>(mapSize);
	const float cx = std::floor(centre.x / texel) * texel;
	const float cy = std::floor(centre.y / texel) * texel;
	// Depth: the sphere, and the casters up to CASTER_REACH beyond it towards the sun (+z).
	const Mat4 projection = Mat4::ortho(
		cx - radius,
		cx + radius,
		cy - radius,
		cy + radius,
		-(centre.z + radius + CASTER_REACH),
		-(centre.z - radius)
	);
	return {projection * view, texel};
}

float SunShadow::strength(float sunUp) {
	const float t = std::clamp((sunUp - SUN_LOW) / (SUN_FULL - SUN_LOW), 0.f, 1.f);
	return t * t * (3.f - 2.f * t);
}
