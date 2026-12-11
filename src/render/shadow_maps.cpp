#include "shadow_maps.h"
#include "gl/gl_context.h"
#include "gl/gl_includes.h"
#include "gl/gl_state.h"
#include "gl/shader.h"
#include "../core/logger.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {
constexpr int MAP_SIZE = 512; // texels a cube face side
constexpr float NEAR_PLANE = 1.f; // world units round the light it sees nothing in
// Where the shadows count most, eye space: about the player's chest (the camera looks at it from 70 units back).
constexpr std::array<float, 3> FOCUS = {0.f, -4.f, -92.f};
constexpr float SHADOW_RANGE = 260.f; // eye units from FOCUS: a light farther casts none (off the screen's sides)
constexpr float SHADOW_FADE = 70.f; // its shadows fade out over the last this many

// The map pass: the distance to the light over its radius as the depth.
const char* const DEPTH_VERTEX = R"(#version 330 core
layout(location = 0) in vec4 aPos;
layout(location = 2) in vec3 aNextPos;
uniform mat4 uMvp;
uniform mat4 uModelView;
uniform float uBlend;
out vec3 vPos;
void main() {
	vec4 pos = uBlend > 0.0 ? vec4(mix(aPos.xyz, aNextPos, uBlend), 1.0) : aPos;
	vPos = vec3(uModelView * pos);
	gl_Position = uMvp * pos;
}
)";
const char* const DEPTH_FRAGMENT = R"(#version 330 core
uniform vec4 uLight; // eye space, the radius in w
in vec3 vPos;
void main() { gl_FragDepth = length(vPos - uLight.xyz) / uLight.w; }
)";

// A cube face: where it looks and its up, as GL's cube map lays its faces out.
struct Face {
	std::array<float, 3> forward, up;
};
constexpr std::array<Face, 6> FACES = {{
	{{1, 0, 0}, {0, -1, 0}},
	{{-1, 0, 0}, {0, -1, 0}},
	{{0, 1, 0}, {0, 0, 1}},
	{{0, -1, 0}, {0, 0, -1}},
	{{0, 0, 1}, {0, -1, 0}},
	{{0, 0, -1}, {0, -1, 0}},
}};

bool gEnabled = false;
bool gCapturing = false;
std::vector<ShadowMaps::Caster> gCasters;
GLuint gProgram = 0;
GLint gMvp = -1, gModelView = -1, gBlend = -1, gLight = -1;
bool gFailed = false;
GLuint gFbo = 0;
std::array<GLuint, ShadowMaps::MAX_SHADOWS> gMaps{};

bool ensureResources() {
	if (gProgram != 0)
		return true;
	if (gFailed)
		return false;
	gFailed = true;
	gProgram = linkProgram("Shadow maps", DEPTH_VERTEX, DEPTH_FRAGMENT);
	if (gProgram == 0)
		return false;
	gMvp = glGetUniformLocation(gProgram, "uMvp");
	gModelView = glGetUniformLocation(gProgram, "uModelView");
	gBlend = glGetUniformLocation(gProgram, "uBlend");
	gLight = glGetUniformLocation(gProgram, "uLight");
	glGenFramebuffers(1, &gFbo);
	glGenTextures(static_cast<GLsizei>(gMaps.size()), gMaps.data());
	for (const GLuint map : gMaps) {
		glBindTexture(GL_TEXTURE_CUBE_MAP, map);
		for (int f = 0; f < 6; f++)
			glTexImage2D(
				static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f),
				0,
				GL_DEPTH_COMPONENT24,
				MAP_SIZE,
				MAP_SIZE,
				0,
				GL_DEPTH_COMPONENT,
				GL_FLOAT,
				nullptr
			);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	}
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	gFailed = false;
	LOG_INFO("graphics", "Shadow maps ready");
	return true;
}

// The view from (x, y, z) along the face: gluLookAt's rows, eye space in, the face's view out.
Mat4 faceView(const Face& face, float x, float y, float z) {
	const auto& f = face.forward;
	const auto& u0 = face.up;
	const std::array<float, 3> s =
		{f[1] * u0[2] - f[2] * u0[1], f[2] * u0[0] - f[0] * u0[2], f[0] * u0[1] - f[1] * u0[0]};
	const std::array<float, 3> u = {s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]};
	Mat4 v;
	for (int c = 0; c < 3; c++) {
		const auto col = static_cast<size_t>(c) * 4;
		v.m[col + 0] = s[static_cast<size_t>(c)];
		v.m[col + 1] = u[static_cast<size_t>(c)];
		v.m[col + 2] = -f[static_cast<size_t>(c)];
	}
	return v * Mat4::translation(-x, -y, -z);
}

// The caster's bounding sphere in the light's face view: may it show in the 90 degree frustum, out to far?
bool inFace(const Vec4& c, float r, float far) {
	const float depth = -c.z;
	constexpr float SQRT2 = 1.41421356f;
	return depth + r > NEAR_PLANE && depth - r < far && (std::fabs(c.x) - depth) / SQRT2 < r &&
		   (std::fabs(c.y) - depth) / SQRT2 < r;
}

void drawCaster(const ShadowMaps::Caster& c, const Mat4& viewProjection) {
	const Mat4 mvp = viewProjection * c.modelView;
	glUniformMatrix4fv(gMvp, 1, GL_FALSE, mvp.data());
	glUniformMatrix4fv(gModelView, 1, GL_FALSE, c.modelView.data());
	glUniform1f(gBlend, c.blend);
	glBindVertexArray(c.vao);
	glBindBuffer(GL_ARRAY_BUFFER, c.vbo);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, std::bit_cast<const void*>(c.positionsA));
	if (c.blend > 0.f) {
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, std::bit_cast<const void*>(c.positionsB));
	} else
		glDisableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDrawElements(GL_TRIANGLES, c.indices, GL_UNSIGNED_INT, nullptr);
	glBindVertexArray(0);
}

// The eye-space middle and radius of a caster's sphere (the modelview's largest scale).
struct Sphere {
	Vec4 centre;
	float radius;
};
Sphere sphereOf(const ShadowMaps::Caster& c) {
	const Mat4& m = c.modelView;
	float scale = 0.f;
	for (int col = 0; col < 3; col++)
		scale = std::max(scale, std::hypot(m.at(0, col), m.at(1, col), m.at(2, col)));
	return {m * Vec4{c.centre[0], c.centre[1], c.centre[2], 1.f}, c.radius * scale};
}

void renderMap(GLuint map, const float* light, const std::vector<Sphere>& spheres) {
	const float far = light[3];
	const Mat4 projection = Mat4::perspective(90.0, 1.0, NEAR_PLANE, far);
	glUniform4f(gLight, light[0], light[1], light[2], far);
	for (size_t f = 0; f < FACES.size(); f++) {
		glFramebufferTexture2D(
			GL_FRAMEBUFFER,
			GL_DEPTH_ATTACHMENT,
			static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f),
			map,
			0
		);
		glClear(GL_DEPTH_BUFFER_BIT);
		const Mat4 view = faceView(FACES[f], light[0], light[1], light[2]);
		const Mat4 viewProjection = projection * view;
		for (size_t i = 0; i < gCasters.size(); i++)
			if (inFace(view * spheres[i].centre, spheres[i].radius, far))
				drawCaster(gCasters[i], viewProjection);
	}
}
} // namespace

void ShadowMaps::setEnabled(bool on) { gEnabled = on; }
bool ShadowMaps::enabled() { return gEnabled; }

void ShadowMaps::beginCapture() {
	gCasters.clear();
	gCapturing = gEnabled;
}
void ShadowMaps::endCapture() { gCapturing = false; }
bool ShadowMaps::capturing() { return gCapturing; }

void ShadowMaps::capture(const Caster& caster) {
	if (gCapturing && caster.indices > 0)
		gCasters.push_back(caster);
}

int ShadowMaps::render(const float* lights, const float* shadow, int count, Slot* slots) {
	if (!gEnabled || gCasters.empty() || !glContextCurrent() || !ensureResources()) {
		gCasters.clear();
		return 0;
	}
	// The casting lights nearest the view's middle.
	struct Pick {
		int light;
		float dist;
	};
	std::vector<Pick> picks;
	for (int i = 0; i < count; i++) {
		const float* l = lights + static_cast<size_t>(i) * 4;
		const float d = std::hypot(l[0] - FOCUS[0], l[1] - FOCUS[1], l[2] - FOCUS[2]);
		if (shadow[i] > 0.f && d < SHADOW_RANGE)
			picks.push_back({i, d});
	}
	std::ranges::sort(picks, {}, &Pick::dist);
	const int used = std::min(static_cast<int>(picks.size()), MAX_SHADOWS);
	if (used == 0) {
		gCasters.clear();
		return 0;
	}
	std::vector<Sphere> spheres;
	spheres.reserve(gCasters.size());
	for (const Caster& c : gCasters)
		spheres.push_back(sphereOf(c));

	GLint drawFbo = 0, readFbo = 0, program = 0, depthFunc = GL_LEQUAL;
	glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
	std::array<GLint, 4> viewport{};
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFbo);
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	glGetIntegerv(GL_VIEWPORT, viewport.data());
	std::array<GLboolean, 4> colourMask{};
	glGetBooleanv(GL_COLOR_WRITEMASK, colourMask.data());
	const GlState saved = GlState::read();

	glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glViewport(0, 0, MAP_SIZE, MAP_SIZE);
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE); // the models are two-sided
	glUseProgram(gProgram);
	for (int s = 0; s < used; s++) {
		const Pick& p = picks[static_cast<size_t>(s)];
		renderMap(gMaps[static_cast<size_t>(s)], lights + static_cast<size_t>(p.light) * 4, spheres);
		const float fade = std::clamp((SHADOW_RANGE - p.dist) / SHADOW_FADE, 0.f, 1.f);
		slots[s] = {p.light, fade * shadow[p.light]};
	}
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_CUBE_MAP_POSITIVE_X, 0, 0);

	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(drawFbo));
	glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(readFbo));
	glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
	glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);
	glDepthFunc(static_cast<GLenum>(depthFunc));
	glUseProgram(static_cast<GLuint>(program));
	saved.apply();
	for (int s = 0; s < MAX_SHADOWS; s++) {
		glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + FIRST_UNIT + s));
		glBindTexture(GL_TEXTURE_CUBE_MAP, gMaps[static_cast<size_t>(s)]);
	}
	glActiveTexture(GL_TEXTURE0);
	gCasters.clear();
	return used;
}
