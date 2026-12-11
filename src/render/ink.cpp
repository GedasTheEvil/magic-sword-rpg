#include "ink.h"
#include "gl/gl_state.h"
#include "../model/figures.h"
#include "motion_fx.h"
#include "gl/batch.h"
#include "gl/shader.h"

#include "gl/gl_includes.h"
#include "../core/logger.h"

namespace {
const char* const VERTEX_SRC = R"(
#version 330 core
layout(location = 0) in vec2 aPos; // drawScreenQuad's corners, clip space
out vec2 vUv;
void main() {
	vUv = aPos * 0.5 + 0.5;
	gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

// Depth is turned into w = 1 / eye distance, which is affine across any flat surface on screen: its second
// difference is zero on a plane and jumps on a crease, whatever the viewing angle. Silhouettes are a big
// relative distance step to a neighbour, drawn only on the nearer side so the line hugs the front object.
const char* const FRAGMENT_SRC = R"(
#version 330 core
uniform sampler2D uColor;
uniform sampler2D uDepth;
uniform vec2 uPixel; // one pixel in uv
uniform float uWidth; // line half width in pixels
uniform float uNear;
uniform float uFar;
in vec2 vUv;
out vec4 fragColour;
float w(vec2 uv) {
	float d = texture(uDepth, uv).r;
	return (uFar - d * (uFar - uNear)) / (uNear * uFar);
}
float edgeAt(vec2 uv) {
	vec2 dirs[4];
	dirs[0] = vec2(1.0, 0.0);
	dirs[1] = vec2(0.0, 1.0);
	dirs[2] = vec2(0.7, 0.7);
	dirs[3] = vec2(0.7, -0.7);
	float wc = w(uv);
	float silhouette = 0.0;
	float nearer = 0.0; // a neighbour in front: this pixel is the far side of someone else's outline
	float crease = 0.0;
	for (int i = 0; i < 4; i++) {
		vec2 o = dirs[i] * uPixel * uWidth;
		float wa = w(uv + o);
		float wb = w(uv - o);
		// w shrinks with distance: wc / wn - 1 is how much further the neighbour is, relative to this pixel
		silhouette = max(silhouette, max(wc / wa, wc / wb) - 1.0);
		nearer = max(nearer, max(wa / wc, wb / wc) - 1.0);
		crease = max(crease, abs(wa + wb - 2.0 * wc) / wc);
	}
	float edge = smoothstep(0.04, 0.08, silhouette);
	if (nearer < 0.04)
		edge = max(edge, smoothstep(0.004, 0.012, crease));
	return edge;
}
void main() {
	vec3 col = texture(uColor, vUv).rgb;
	// four sub-pixel taps smooth the stair steps of a per-pixel depth test
	vec2 q = uPixel * 0.35;
	float edge = 0.25 * (edgeAt(vUv + vec2(-q.x, -q.y)) + edgeAt(vUv + vec2(q.x, -q.y)) +
						 edgeAt(vUv + vec2(-q.x, q.y)) + edgeAt(vUv + vec2(q.x, q.y)));
	fragColour = vec4(mix(col, col * vec3(0.1, 0.08, 0.12), edge * 0.92), 1.0);
}
)";

GLuint gProgram = 0;
GLint gLocPixel = -1, gLocWidth = -1, gLocNear = -1, gLocFar = -1;
GLuint gFbo = 0, gColorTex = 0, gDepthTex = 0;
GLuint gBlurFbo = 0,
	   gBlurTex = 0; // the blurred colour, when toon mode blurs before the lines (plan sprint-toon-blur-and-extras)
GLint gOuterFbo = 0; // what was bound at begin(): the screen, or the motion effects' target
int gWidth = 0, gHeight = 0;
bool gFailed = false;
bool gActive = false;
bool gToon = false;

bool buildProgram() {
	GLuint program = linkProgram("Ink", VERTEX_SRC, FRAGMENT_SRC);
	if (program == 0)
		return false;
	gProgram = program;
	gLocPixel = glGetUniformLocation(program, "uPixel");
	gLocWidth = glGetUniformLocation(program, "uWidth");
	gLocNear = glGetUniformLocation(program, "uNear");
	gLocFar = glGetUniformLocation(program, "uFar");
	glUseProgram(program);
	glUniform1i(glGetUniformLocation(program, "uColor"), 0);
	glUniform1i(glGetUniformLocation(program, "uDepth"), 1);
	glUseProgram(0);
	return true;
}

GLuint makeTexture(GLint internal, GLenum format, GLenum type, int width, int height) {
	GLuint tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, type, nullptr);
	return tex;
}

void releaseTarget() {
	glDeleteFramebuffers(1, &gFbo);
	glDeleteTextures(1, &gColorTex);
	glDeleteTextures(1, &gDepthTex);
	glDeleteFramebuffers(1, &gBlurFbo);
	glDeleteTextures(1, &gBlurTex);
	gFbo = gColorTex = gDepthTex = gBlurFbo = gBlurTex = 0;
}

// (Re)built on a window size change.
bool ensureTarget(int width, int height) {
	if (gFbo != 0 && width == gWidth && height == gHeight)
		return true;
	releaseTarget();
	gColorTex = makeTexture(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, width, height);
	gDepthTex = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, width, height);
	glBindTexture(GL_TEXTURE_2D, 0);
	glGenFramebuffers(1, &gFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gColorTex, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, gDepthTex, 0);
	bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	gBlurTex = makeTexture(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, width, height);
	glBindTexture(GL_TEXTURE_2D, 0);
	glGenFramebuffers(1, &gBlurFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, gBlurFbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gBlurTex, 0);
	ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	if (!ok) {
		LOG_ERROR("graphics", "Ink framebuffer incomplete, toon outlines off");
		releaseTarget();
		return false;
	}
	gWidth = width;
	gHeight = height;
	return true;
}

// Lazy, so it runs with a current GL context. On failure toon mode draws without outlines.
bool ensureReady(int width, int height) {
	if (gFailed)
		return false;
	if (gProgram == 0 && !buildProgram()) {
		gFailed = true;
		return false;
	}
	if (!ensureTarget(width, height)) {
		gFailed = true;
		return false;
	}
	return true;
}
} // namespace

bool Ink::toon() { return gToon; }

void Ink::setToon(bool on) {
	gToon = on;
	Figures::SetToon(on);
}

void Ink::begin(float zNear, float zFar, int width, int height) {
	gActive = gToon && width > 0 && height > 0 && ensureReady(width, height);
	if (!gActive)
		return;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &gOuterFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, gFbo);
	glUseProgram(gProgram);
	glUniform2f(gLocPixel, 1.f / static_cast<float>(width), 1.f / static_cast<float>(height));
	glUniform1f(gLocWidth, 2.f * static_cast<float>(height) / 720.f); // the same share of the screen at any size
	glUniform1f(gLocNear, zNear);
	glUniform1f(gLocFar, zFar);
	glUseProgram(0);
}

float Ink::figureScale() { return Figures::Scale(); }

float Ink::heldWeaponScale() { return gToon ? 1.5f : 1.f; }

void Ink::end() {
	if (!gActive)
		return;
	gActive = false;
	const GlState saved = GlState::read();
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	GLuint colour = gColorTex;
	if (MotionFx::blurInInk()) { // toon mode, blur before the lines: they stay sharp over the streaked picture
		glBindFramebuffer(GL_FRAMEBUFFER, gBlurFbo);
		MotionFx::blurPass(gColorTex);
		colour = gBlurTex;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(gOuterFbo));
	glClear(GL_DEPTH_BUFFER_BIT); // the scene's depth went to the target: the HUD must not test against stale depth
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, gDepthTex);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, colour);
	glUseProgram(gProgram);
	drawScreenQuad();
	glUseProgram(0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	saved.apply();
}
