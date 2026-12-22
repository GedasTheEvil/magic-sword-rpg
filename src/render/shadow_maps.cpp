#include "shadow_maps.h"
#include "frame_timer.h"
#include "gl/gl_context.h"
#include "gl/gl_includes.h"
#include "gl/gl_state.h"
#include "gl/shader.h"
#include "gl/skin.h"
#include "../core/logger.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr int MAP_SIZE = 512; // texels a cube face side
constexpr float NEAR_PLANE = 0.05f; // metres round the light it sees nothing in
// Where the shadows count most, eye space: a few steps ahead of the party's eye.
constexpr std::array<float, 3> FOCUS = {0.f, -0.5f, -4.f};
constexpr float SHADOW_RANGE = 20.f; // metres from FOCUS: a light farther casts none
constexpr float SHADOW_FADE = 5.f; // its shadows fade out over the last this many
// The sun's pass: the depth pushed off by the slope and a little more, against stripes on the slopes (acne).
constexpr float SUN_OFFSET_FACTOR = 1.5f;
constexpr float SUN_OFFSET_UNITS = 4.f;

// The map pass: the distance to the light over its radius as the depth. After the version line and Skin::GLSL.
const char* const DEPTH_VERTEX = R"(
layout(location = 0) in vec4 aPos;
layout(location = 2) in vec3 aNextPos;
uniform mat4 uMvp;
uniform mat4 uModelView;
uniform float uBlend;
out vec3 vPos;
void main() {
	vec4 pos = uBlend > 0.0 ? vec4(mix(aPos.xyz, aNextPos, uBlend), 1.0) : aPos;
	if (uSkinned > 0.5) // plan skeletal-models
		pos = skinMatrix() * pos;
	vPos = vec3(uModelView * pos);
	gl_Position = uMvp * pos;
}
)";
const char* const DEPTH_FRAGMENT = R"(#version 330 core
uniform vec4 uLight; // eye space, the radius in w
in vec3 vPos;
void main() { gl_FragDepth = length(vPos - uLight.xyz) / uLight.w; }
)";
// The sun's pass: the plain depth of its orthographic view.
const char* const SUN_FRAGMENT = R"(#version 330 core
void main() {}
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

bool gCapturing = false;
std::vector<ShadowMaps::Caster> gCasters;
std::vector<float> gPalettes; // the skinned casters' bone palettes (Caster::palette), Skin::MAX_JOINTS matrices each
GLuint gProgram = 0;
GLint gMvp = -1, gModelView = -1, gBlend = -1, gSkinned = -1, gLight = -1;
bool gFailed = false;
GLuint gFbo = 0;
std::array<GLuint, ShadowMaps::MAX_SHADOWS> gMaps{};
GLuint gSunProgram = 0;
GLint gSunMvp = -1, gSunBlend = -1, gSunSkinned = -1;
GLuint gSunMap = 0; // a 2D array texture, a layer per cascade

bool ensureResources() {
	if (gProgram != 0)
		return true;
	if (gFailed)
		return false;
	gFailed = true;
	const std::string vertex = std::string("#version 330 core\n") + Skin::GLSL + DEPTH_VERTEX;
	gProgram = linkProgram("Shadow maps", vertex.c_str(), DEPTH_FRAGMENT);
	if (gProgram == 0)
		return false;
	gMvp = glGetUniformLocation(gProgram, "uMvp");
	gModelView = glGetUniformLocation(gProgram, "uModelView");
	gBlend = glGetUniformLocation(gProgram, "uBlend");
	gSkinned = glGetUniformLocation(gProgram, "uSkinned");
	gLight = glGetUniformLocation(gProgram, "uLight");
	gSunProgram = linkProgram("Sun shadow maps", vertex.c_str(), SUN_FRAGMENT);
	if (gSunProgram == 0)
		return false;
	gSunMvp = glGetUniformLocation(gSunProgram, "uMvp");
	gSunBlend = glGetUniformLocation(gSunProgram, "uBlend");
	gSunSkinned = glGetUniformLocation(gSunProgram, "uSkinned");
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
	glGenTextures(1, &gSunMap);
	glBindTexture(GL_TEXTURE_2D_ARRAY, gSunMap);
	glTexImage3D(
		GL_TEXTURE_2D_ARRAY,
		0,
		GL_DEPTH_COMPONENT24,
		SunShadow::MAP_SIZE,
		SunShadow::MAP_SIZE,
		SunShadow::CASCADES,
		0,
		GL_DEPTH_COMPONENT,
		GL_FLOAT,
		nullptr
	);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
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

// mvp, modelView, blend, skinned: the bound program's uniforms (-1: none).
struct Uniforms {
	GLint mvp, modelView, blend, skinned;
};
void drawCaster(const ShadowMaps::Caster& c, const Mat4& viewProjection, const Uniforms& u) {
	const Mat4 mvp = viewProjection * c.modelView;
	glUniformMatrix4fv(u.mvp, 1, GL_FALSE, mvp.data());
	if (u.modelView >= 0)
		glUniformMatrix4fv(u.modelView, 1, GL_FALSE, c.modelView.data());
	glUniform1f(u.blend, c.meshLayout ? 0.f : c.blend);
	Skin::set(c.palette >= 0 ? &gPalettes[static_cast<size_t>(c.palette)] : nullptr, c.joints);
	glUniform1f(u.skinned, Skin::on());
	glBindVertexArray(c.vao);
	if (c.meshLayout) {
		glDrawElements(
			GL_TRIANGLES,
			c.indices,
			GL_UNSIGNED_INT,
			std::bit_cast<const void*>(static_cast<size_t>(c.first) * sizeof(std::uint32_t))
		);
		FrameTimer::drew(c.indices);
		glBindVertexArray(0);
		return;
	}
	glBindBuffer(GL_ARRAY_BUFFER, c.vbo);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, std::bit_cast<const void*>(c.positionsA));
	if (c.blend > 0.f) {
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, std::bit_cast<const void*>(c.positionsB));
	} else
		glDisableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDrawElements(GL_TRIANGLES, c.indices, GL_UNSIGNED_INT, nullptr);
	FrameTimer::drew(c.indices);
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

// Which casters cast in the light's map, true for each that does; false: none (no map needed). Not the ground
// (sunOnly), nor one out of its reach, nor the light's own model: a torch or a brazier holds its light within its
// sphere, and its bracket or bowl would black out the wall or the floor round it.
bool castersOf(const float* light, const std::vector<Sphere>& spheres, std::vector<bool>& cast) {
	cast.assign(gCasters.size(), false);
	bool any = false;
	for (size_t i = 0; i < gCasters.size(); i++) {
		const Vec4& c = spheres[i].centre;
		const float d = std::hypot(c.x - light[0], c.y - light[1], c.z - light[2]);
		cast[i] = !gCasters[i].sunOnly && d > spheres[i].radius && d - spheres[i].radius < light[3];
		any = any || cast[i];
	}
	return any;
}

void renderMap(GLuint map, const float* light, const std::vector<Sphere>& spheres, const std::vector<bool>& cast) {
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
			if (cast[i] && inFace(view * spheres[i].centre, spheres[i].radius, far))
				drawCaster(gCasters[i], viewProjection, {gMvp, gModelView, gBlend, gSkinned});
	}
}

// The draw state a map pass changes, read before it and put back after.
struct Saved {
	GLint drawFbo = 0, readFbo = 0, program = 0, depthFunc = GL_LEQUAL;
	std::array<GLint, 4> viewport{};
	std::array<GLboolean, 4> colourMask{};
	GlState state;

	static Saved read() {
		Saved s;
		glGetIntegerv(GL_DEPTH_FUNC, &s.depthFunc);
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s.drawFbo);
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s.readFbo);
		glGetIntegerv(GL_CURRENT_PROGRAM, &s.program);
		glGetIntegerv(GL_VIEWPORT, s.viewport.data());
		glGetBooleanv(GL_COLOR_WRITEMASK, s.colourMask.data());
		s.state = GlState::read();
		return s;
	}
	void apply() const {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(drawFbo));
		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(readFbo));
		glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
		glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);
		glDepthFunc(static_cast<GLenum>(depthFunc));
		glUseProgram(static_cast<GLuint>(program));
		state.apply();
	}
};

// Into the maps' framebuffer, depth only, size x size.
void beginPass(int size, GLuint program) {
	glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glViewport(0, 0, size, size);
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE); // the models are two-sided
	glUseProgram(program);
}

// The caster's sphere in a cascade's clip space (an orthographic one: the same scale everywhere): may it cast into it?
bool inCascade(const Mat4& eyeToClip, const Sphere& s, float texel) {
	const Vec4 c = eyeToClip * s.centre;
	const float r = s.radius / (texel * static_cast<float>(SunShadow::MAP_SIZE) / 2.f);
	return std::fabs(c.x) < 1.f + r && std::fabs(c.y) < 1.f + r && c.z < 1.f + r * std::fabs(eyeToClip.at(2, 2)) &&
		   c.z > -1.f - r * std::fabs(eyeToClip.at(2, 2));
}
} // namespace

void ShadowMaps::beginCapture() {
	gCasters.clear();
	gPalettes.clear();
	gCapturing = true;
}
void ShadowMaps::endCapture() { gCapturing = false; }
bool ShadowMaps::capturing() { return gCapturing; }

void ShadowMaps::capture(const Caster& caster, const float* palette, int joints) {
	if (!gCapturing || caster.indices <= 0)
		return;
	gCasters.push_back(caster);
	if (palette == nullptr || joints <= 0)
		return;
	gCasters.back().palette = static_cast<int>(gPalettes.size());
	gCasters.back().joints = std::min(joints, Skin::MAX_JOINTS);
	gPalettes.insert(gPalettes.end(), palette, palette + static_cast<ptrdiff_t>(gCasters.back().joints) * 16);
}

ShadowMaps::SunMaps
ShadowMaps::renderSun(const Vec3& sunDir, const Mat4& eyeToWorld, float tanX, float tanY, float near) {
	const FrameTimer::Scope timed(Perf::Pass::SunShadows);
	SunMaps out;
	out.strength = SunShadow::strength(sunDir.y);
	if (out.strength <= 0.f || gCasters.empty() || !glContextCurrent() || !ensureResources()) {
		out.strength = 0.f;
		return out;
	}
	std::vector<Sphere> spheres;
	spheres.reserve(gCasters.size());
	for (const Caster& c : gCasters)
		spheres.push_back(sphereOf(c));
	const Saved saved = Saved::read();
	beginPass(SunShadow::MAP_SIZE, gSunProgram);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(SUN_OFFSET_FACTOR, SUN_OFFSET_UNITS);
	// Clip space to the map's texture coordinates and depth, 0..1.
	Mat4 toMap = Mat4::scaling(0.5f, 0.5f, 0.5f);
	toMap = Mat4::translation(0.5f, 0.5f, 0.5f) * toMap;
	float from = near;
	for (int k = 0; k < SunShadow::CASCADES; k++) {
		const auto ki = static_cast<size_t>(k);
		const float to = SunShadow::SPLITS[ki];
		const SunShadow::Cascade cascade = SunShadow::fit(eyeToWorld, sunDir, tanX, tanY, from, to);
		const Mat4 eyeToClip = cascade.worldToClip * eyeToWorld;
		glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, gSunMap, 0, k);
		glClear(GL_DEPTH_BUFFER_BIT);
		for (size_t i = 0; i < gCasters.size(); i++)
			if (inCascade(eyeToClip, spheres[i], cascade.texel))
				drawCaster(gCasters[i], eyeToClip, {gSunMvp, -1, gSunBlend, gSunSkinned});
		out.eyeToMap[ki] = toMap * eyeToClip;
		out.texel[ki] = cascade.texel;
		out.ends[ki] = to;
		from = to;
	}
	out.cascades = SunShadow::CASCADES;
	Skin::set(nullptr, 0);
	glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, 0, 0, 0);
	glPolygonOffset(0.f, 0.f);
	glDisable(GL_POLYGON_OFFSET_FILL);
	saved.apply();
	glActiveTexture(GL_TEXTURE0 + ShadowMaps::SUN_UNIT);
	glBindTexture(GL_TEXTURE_2D_ARRAY, gSunMap);
	glActiveTexture(GL_TEXTURE0);
	return out;
}

int ShadowMaps::render(const float* lights, const float* shadow, int count, Slot* slots) {
	const FrameTimer::Scope timed(Perf::Pass::LightShadows);
	if (gCasters.empty() || !glContextCurrent() || !ensureResources()) {
		gCasters.clear();
		return 0;
	}
	std::vector<Sphere> spheres;
	spheres.reserve(gCasters.size());
	for (const Caster& c : gCasters)
		spheres.push_back(sphereOf(c));
	// The casting lights nearest the view's middle that have a caster in reach.
	struct Pick {
		int light;
		float dist;
		std::vector<bool> cast;
	};
	std::vector<Pick> picks;
	for (int i = 0; i < count; i++) {
		const float* l = lights + static_cast<size_t>(i) * 4;
		const float d = std::hypot(l[0] - FOCUS[0], l[1] - FOCUS[1], l[2] - FOCUS[2]);
		std::vector<bool> cast;
		if (shadow[i] > 0.f && d < SHADOW_RANGE && castersOf(l, spheres, cast))
			picks.push_back({i, d, std::move(cast)});
	}
	std::ranges::sort(picks, {}, &Pick::dist);
	const int used = std::min(static_cast<int>(picks.size()), MAX_SHADOWS);
	if (used == 0) {
		gCasters.clear();
		return 0;
	}

	const Saved saved = Saved::read();
	beginPass(MAP_SIZE, gProgram);
	for (int s = 0; s < used; s++) {
		const Pick& p = picks[static_cast<size_t>(s)];
		renderMap(gMaps[static_cast<size_t>(s)], lights + static_cast<size_t>(p.light) * 4, spheres, p.cast);
		const float fade = std::clamp((SHADOW_RANGE - p.dist) / SHADOW_FADE, 0.f, 1.f);
		slots[s] = {p.light, fade * shadow[p.light]};
	}
	Skin::set(nullptr, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_CUBE_MAP_POSITIVE_X, 0, 0);
	saved.apply();
	for (int s = 0; s < MAX_SHADOWS; s++) {
		glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + FIRST_UNIT + s));
		glBindTexture(GL_TEXTURE_CUBE_MAP, gMaps[static_cast<size_t>(s)]);
	}
	glActiveTexture(GL_TEXTURE0);
	gCasters.clear();
	return used;
}
