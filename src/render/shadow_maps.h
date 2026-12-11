#ifndef SHADOW_MAPS_H
#define SHADOW_MAPS_H

#include <cstddef>
#include "gl/mat4.h"

// Realistic shadows (plan model-shadows, Options > Graphics > Shadows: Realistic): a cube map of the distances to the
// models round each of the nearest lights that cast (LightDef::shadow), sampled by the world shader.
//
// Per frame, before Lighting::commit: beginCapture() -> draw the models (their Show records them, nothing is drawn) ->
// endCapture(). commit() then picks the lights and renders their maps (render), and the world shader darkens what a
// model hides from each. Off (setEnabled(false)): no capture, no map, the shader samples none.
namespace ShadowMaps {

constexpr int MAX_SHADOWS = 6; // lights with a map at once
constexpr int FIRST_UNIT = 1; // the maps' texture units: FIRST_UNIT .. FIRST_UNIT + MAX_SHADOWS - 1

void setEnabled(bool on);
[[nodiscard]] bool enabled();

void beginCapture();
void endCapture();
[[nodiscard]] bool capturing();

// A model's draw, as AnimatedModel::draw would issue it: its vertex array, the buffer and the offsets of its key
// frames' positions, the blend toward the next one, its index count, the modelview (eye space) and its bounding sphere
// in model space.
struct Caster {
	unsigned vao = 0, vbo = 0;
	size_t positionsA = 0, positionsB = 0;
	float blend = 0.f;
	int indices = 0;
	Mat4 modelView;
	float centre[3] = {0.f, 0.f, 0.f};
	float radius = 0.f;
};
void capture(const Caster& caster); // while capturing

// A light with a map: its index in the committed lights, how strongly its shadows show (fading out with distance).
struct Slot {
	int light = -1;
	float strength = 0.f;
};
// The lights' eye positions and radii (x, y, z, radius each), their shadows' darkness (LightDef::shadow); renders the
// maps of the nearest ones round the view's middle, binds them to their units and returns how many (slots filled).
// Clears the captured models.
int render(const float* lights, const float* shadow, int count, Slot* slots);

} // namespace ShadowMaps

#endif
