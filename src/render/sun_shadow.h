#ifndef SUN_SHADOW_H
#define SUN_SHADOW_H

#include <array>
#include "gl/mat4.h"

// The sun's shadow map (plan realistic-shadows), its GL-free part: the cascades over the view's depth and each one's
// orthographic view from the sun. A cascade covers the bounding sphere of its slice of the view frustum, so its size
// stays the same as the view turns, and its middle snaps to whole texels of a sun view anchored in the world, so the
// shadows stay put (no crawl, no flicker) as the party walks and turns. World units are metres.
namespace SunShadow {

constexpr int CASCADES = 3;
constexpr int MAP_SIZE = 1024; // texels a cascade's side
// The view depth each cascade ends at (the first starts at the near plane): fine near the party, coarse far away.
constexpr std::array<float, CASCADES> SPLITS = {12.f, 40.f, 120.f};
constexpr float FADE = 20.f; // the last cascade's shadows fade out over its last this many metres
// Metres above a cascade's sphere, towards the sun, a caster may stand and still throw its shadow into it.
constexpr float CASTER_REACH = 80.f;

// The inverse of a rigid view (rotations and a translation; the camera's world-to-eye): eye to world.
[[nodiscard]] Mat4 rigidInverse(const Mat4& view);

// The world-to-sun view: its z towards the sun, anchored at the world's origin. sunDir: unit, towards the sun.
[[nodiscard]] Mat4 sunView(const Vec3& sunDir);

// The bounding sphere of the view frustum's slice from depth near to far, in eye space: its middle on the view's axis
// at -z, its radius. tanX, tanY: half the view's width and height at depth 1.
struct Sphere {
	float z = 0.f, radius = 0.f;
};
[[nodiscard]] Sphere sliceSphere(float tanX, float tanY, float near, float far);

// A cascade: world to its map's clip space (-1..1 each axis, depth -1 at the sun's side), and the metres a texel
// covers.
struct Cascade {
	Mat4 worldToClip;
	float texel = 0.f;
};
[[nodiscard]] Cascade
fit(const Mat4& eyeToWorld, const Vec3& sunDir, float tanX, float tanY, float near, float far, int mapSize = MAP_SIZE);

// How strongly the sun casts at this height of its direction (sunDir's y, -1..1): none at and below the horizon, full
// once it is a little up.
[[nodiscard]] float strength(float sunUp);

} // namespace SunShadow

#endif
