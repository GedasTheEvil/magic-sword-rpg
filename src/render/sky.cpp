#include "sky.h"

#include <cmath>
#include <numbers>
#include "../world/daylight.h"
#include "gl/batch.h"
#include "gl/gl_state.h"
#include "gl/matrix_stack.h"

namespace {
constexpr float RADIUS = 400.f; // inside the far clip; depth plays no part
constexpr int SEGMENTS = 32; // round the horizon
// The bands' heights in degrees, dense near the horizon where the gradient is steep; the first ones below it.
constexpr float BANDS[] = {-90.f, -10.f, 0.f, 2.f, 5.f, 10.f, 18.f, 30.f, 45.f, 65.f, 90.f};
} // namespace

void Sky::draw(const Daylight& day, float x, float y, float z) {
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
	constexpr float DEG = std::numbers::pi_v<float> / 180.f;
	for (size_t b = 0; b + 1 < std::size(BANDS); b++) {
		dome.begin(Primitive::QuadStrip);
		for (int s = 0; s <= SEGMENTS; s++) {
			const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(s) / SEGMENTS;
			for (const float el : {BANDS[b], BANDS[b + 1]}) {
				const float up = std::sin(el * DEG), round = std::cos(el * DEG);
				const Float3 c = skyColour(day, up);
				dome.colour(c[0], c[1], c[2]);
				dome.vertex(RADIUS * round * std::sin(a), RADIUS * up, -RADIUS * round * std::cos(a));
			}
		}
		dome.end();
	}
	gMv.pop();
	saved.apply();
}
