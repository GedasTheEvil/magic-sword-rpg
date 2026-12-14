#ifndef SHADOW_MAPS_H
#define SHADOW_MAPS_H

#include <cstddef>
#include <array>
#include "gl/mat4.h"
#include "sun_shadow.h"

// Realistic shadows (dungeon-crawl's plan model-shadows; here plan realistic-shadows, always on): a cube map of the
// distances to the models round each of the nearest lights that cast (LightDef::shadow), and outdoors the sun's
// cascades (sun_shadow.h) of the models and the ground, sampled by the world shader. World units are metres.
//
// Per frame, before Lighting::commit: beginCapture() -> draw the models (their Show records them, nothing is drawn),
// the ground's chunks (capture with meshLayout) -> endCapture(). commit() then renders the sun's maps (renderSun) and
// the lights' (render), and the world shader darkens what a caster hides from each.
namespace ShadowMaps {

constexpr int MAX_SHADOWS = 6; // lights with a map at once
constexpr int FIRST_UNIT = 1; // the maps' texture units: FIRST_UNIT .. FIRST_UNIT + MAX_SHADOWS - 1
constexpr int SUN_UNIT = FIRST_UNIT + MAX_SHADOWS; // the sun's cascades, one array texture

void beginCapture();
void endCapture();
[[nodiscard]] bool capturing();

// A model's draw, as AnimatedModel::draw would issue it: its vertex array, the buffer and the offsets of its key
// frames' positions, the blend toward the next one, its index count, the modelview (eye space) and its bounding sphere
// in model space. A mesh (meshLayout: the ground's chunk) keeps its vertex array's own position attribute and draws
// `indices` from index `first`; sunOnly: it casts in the sun's maps alone (the ground, as the walls indoors, hides no
// lamp). A skinned model (plan skeletal-models) draws its bind pose's positions moved by its bone palette (capture's).
struct Caster {
	unsigned vao = 0, vbo = 0;
	size_t positionsA = 0, positionsB = 0;
	float blend = 0.f;
	int indices = 0;
	int first = 0;
	bool meshLayout = false;
	bool sunOnly = false;
	Mat4 modelView;
	float centre[3] = {0.f, 0.f, 0.f};
	float radius = 0.f;
	int palette = -1; // capture's copy of a skinned model's palette (-1: none), joints matrices
	int joints = 0;
};
// While capturing; a skinned model gives its bone palette (joints column-major matrices), kept for the passes.
void capture(const Caster& caster, const float* palette = nullptr, int joints = 0);

// A light with a map: its index in the committed lights, how strongly its shadows show (fading out with distance).
struct Slot {
	int light = -1;
	float strength = 0.f;
};
// The sun's maps of a frame: per cascade the eye space to its map (texture coordinates 0..1 and the depth), the
// metres a texel covers, the view depth it ends at; how strongly they show (0: none, nothing to sample).
struct SunMaps {
	int cascades = 0;
	std::array<Mat4, SunShadow::CASCADES> eyeToMap{};
	std::array<float, SunShadow::CASCADES> texel{};
	std::array<float, SunShadow::CASCADES> ends{};
	float strength = 0.f;
};
// The sun from sunDir (world, towards it, unit) over the view: eyeToWorld the camera's inverse view, tanX and tanY half
// the view's width and height at depth 1, near its near plane. Renders the cascades of the captured casters and binds
// them to SUN_UNIT. Keeps the casters (render clears them): call it first.
SunMaps renderSun(const Vec3& sunDir, const Mat4& eyeToWorld, float tanX, float tanY, float near);

// The lights' eye positions and radii (x, y, z, radius each), their shadows' darkness (LightDef::shadow); renders the
// maps of the nearest ones round the view's middle, binds them to their units and returns how many (slots filled).
// Clears the captured models.
int render(const float* lights, const float* shadow, int count, Slot* slots);

} // namespace ShadowMaps

#endif
