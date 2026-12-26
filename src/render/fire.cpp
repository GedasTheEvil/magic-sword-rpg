#include "fire.h"

#include "lighting.h"
#include "gl/batch.h"
#include "gl/gl_includes.h"
#include "gl/matrix_stack.h"
#include "textures.h"
#include "../core/timer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>

namespace {

constexpr int MAX_PARTICLES = 128;
constexpr int SPRITE_SIZE = 32;
constexpr float SMOKE_FROM = 0.55f; // life fraction where a particle counts as smoke (drawn in the first pass)

struct Particle {
	float x, y, z, size, p;
	float r, g, b, a; // premultiplied colour, alpha = a * (1 - add)
};

constexpr std::array<FireKey, 7> FLAME_KEYS = {{
	{0.00f, 1.00f, 0.92f, 0.55f, 0.00f, 1.f}, // born white-yellow, fades in
	{0.06f, 1.00f, 0.85f, 0.35f, 0.90f, 1.f}, // yellow
	{0.25f, 1.00f, 0.52f, 0.12f, 0.85f, 1.f}, // orange
	{0.45f, 0.85f, 0.18f, 0.05f, 0.70f, 0.8f}, // red
	{0.62f, 0.28f, 0.14f, 0.10f, 0.50f, 0.3f}, // embers turning to smoke
	{0.80f, 0.16f, 0.15f, 0.15f, 0.35f, 0.f}, // dark grey
	{1.00f, 0.12f, 0.12f, 0.12f, 0.00f, 0.f}, // gone
}};

// Smoke alone (FireStyle::flames false): pale, thin, blended over from birth on.
constexpr std::array<FireKey, 4> SMOKE_KEYS = {{
	{0.00f, 0.80f, 0.81f, 0.83f, 0.00f, 0.f},
	{0.15f, 0.80f, 0.81f, 0.83f, 0.50f, 0.f},
	{0.55f, 0.84f, 0.85f, 0.87f, 0.30f, 0.f},
	{1.00f, 0.88f, 0.89f, 0.91f, 0.00f, 0.f},
}};

Texture gSprite; // mipmapped: a far flame's sprite is a few pixels (plan mipmap-audit)
bool gSpriteMade = false;
// The sprites' quads: the default texture program, with the scene's haze.
Batch gBatch;

std::uint32_t mix(std::uint32_t h) { // lowbias32 integer hash
	h ^= h >> 16;
	h *= 0x7feb352dU;
	h ^= h >> 15;
	h *= 0x846ca68bU;
	h ^= h >> 16;
	return h;
}

float unit01(std::uint32_t h) { return static_cast<float>(h & 0xffffU) / 65535.f; }

// Soft round sprite, premultiplied (rgb = alpha = falloff) so the blend works for flame and smoke alike.
void ensureSprite() {
	if (gSpriteMade)
		return;
	std::array<unsigned char, static_cast<size_t>(SPRITE_SIZE * SPRITE_SIZE * 4)> px{};
	for (int y = 0; y < SPRITE_SIZE; y++)
		for (int x = 0; x < SPRITE_SIZE; x++) {
			const float dx = (static_cast<float>(x) + 0.5f) / SPRITE_SIZE * 2.f - 1.f;
			const float dy = (static_cast<float>(y) + 0.5f) / SPRITE_SIZE * 2.f - 1.f;
			const float k = std::fmax(0.f, 1.f - (dx * dx + dy * dy));
			const auto v = static_cast<unsigned char>(255.f * k * k);
			unsigned char* o = &px[static_cast<size_t>(y * SPRITE_SIZE + x) * 4];
			o[0] = o[1] = o[2] = o[3] = v;
		}
	gSprite.LoadPixels(px.data(), SPRITE_SIZE, SPRITE_SIZE, TexFilter::Mipmapped);
	gSprite.ClampToEdge();
	gSpriteMade = true;
}

void colourAt(std::span<const FireKey> keys, float p, float smoke, Particle& out) {
	size_t k = 1;
	while (k < keys.size() - 1 && keys[k].p < p)
		k++;
	const FireKey& lo = keys[k - 1];
	const FireKey& hi = keys[k];
	const float f = std::clamp((p - lo.p) / (hi.p - lo.p), 0.f, 1.f);
	const float add = lo.add + (hi.add - lo.add) * f;
	const float a = (lo.a + (hi.a - lo.a) * f) * (smoke + (1.f - smoke) * add);
	out.r = (lo.r + (hi.r - lo.r) * f) * a;
	out.g = (lo.g + (hi.g - lo.g) * f) * a;
	out.b = (lo.b + (hi.b - lo.b) * f) * a;
	out.a = a * (1.f - add);
}

int simulate(const FireStyle& style, std::uint32_t seed, std::array<Particle, MAX_PARTICLES>& out) {
	const auto t = static_cast<float>(GameClock::now());
	const int n = std::min(style.count, MAX_PARTICLES);
	const std::span<const FireKey> keys = style.flames ? std::span<const FireKey>(FLAME_KEYS) : SMOKE_KEYS;
	for (int i = 0; i < n; i++) {
		// Life and phase are fixed per particle, so its age advances smoothly; the rest re-rolls every cycle.
		const std::uint32_t base = mix(seed ^ mix(static_cast<std::uint32_t>(i) + 0x9e3779b9U));
		const float life = style.lifeMs * (0.7f + 0.6f * unit01(base));
		const float u = t / life + unit01(base >> 16);
		const float cycle = std::floor(u);
		const float p = u - cycle;
		std::uint32_t h = mix(base ^ static_cast<std::uint32_t>(cycle));

		const float ang = unit01(h) * 6.2831853f;
		const float rad = style.spawnRadius * std::sqrt(unit01(h >> 16));
		h = mix(h);
		// Flame tongues narrow as they rise.
		const float converge = style.flames ? 1.f - 0.6f * std::fmin(1.f, p / 0.45f) : 1.f;
		const float drift = style.sway * p * p;
		const float swayPhase = unit01(h) * 6.2831853f;

		Particle& q = out[static_cast<size_t>(i)];
		q.p = p;
		q.x = std::cos(ang) * rad * converge + drift * std::sin(t * 0.0021f + swayPhase);
		q.y = style.height * p * (0.7f + 0.3f * p);
		q.z = std::sin(ang) * rad * converge * 0.6f + drift * 0.5f * std::cos(t * 0.0017f + swayPhase);
		// Flame shrinks, smoke spreads.
		const float grow = !style.flames ? 0.5f + p : p < 0.5f ? 1.f - 0.5f * p : 0.75f + 1.6f * (p - 0.5f);
		q.size = style.size * grow * (0.75f + 0.5f * unit01(h >> 16));
		colourAt(keys, p, style.smoke, q);
	}
	return n;
}

} // namespace

void Fire::glow(float x, float y, float z, float size, float r, float g, float b, std::uint32_t seed, float cover) {
	ensureSprite();
	gBatch.style.fog = Lighting::emissiveFog();
	const float* m = gMv.top().data();
	const float rl = std::sqrt(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);
	const float ul = std::sqrt(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]);
	const float rx = m[0] / rl, ry = m[4] / rl, rz = m[8] / rl;
	const float ux = m[1] / ul, uy = m[5] / ul, uz = m[9] / ul;
	const auto t = static_cast<float>(GameClock::now());
	gSprite.Bind();
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	gBatch.begin(Primitive::Quads);
	// A wide soft halo in the colour, a small white-hot core over it.
	const float flicker = 0.85f + 0.15f * std::sin(t * 0.03f + static_cast<float>(mix(seed) & 0xffU));
	const float layers[2][4] = {{size * flicker, r, g, b}, {size * 0.4f, 1.f, 1.f, 1.f}};
	for (const auto& l : layers) {
		const float h = l[0] / 2.f;
		gBatch.colour(l[1], l[2], l[3], cover); // 0: additive
		gBatch.texCoord(0, 0);
		gBatch.vertex(x - (rx + ux) * h, y - (ry + uy) * h, z - (rz + uz) * h);
		gBatch.texCoord(1, 0);
		gBatch.vertex(x + (rx - ux) * h, y + (ry - uy) * h, z + (rz - uz) * h);
		gBatch.texCoord(1, 1);
		gBatch.vertex(x + (rx + ux) * h, y + (ry + uy) * h, z + (rz + uz) * h);
		gBatch.texCoord(0, 1);
		gBatch.vertex(x - (rx - ux) * h, y - (ry - uy) * h, z - (rz - uz) * h);
	}
	gBatch.end();
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
}

void Fire::draw(const FireStyle& style, float x, float y, float z, std::uint32_t seed, float fade, float light) {
	std::array<Particle, MAX_PARTICLES> parts{};
	const int n = simulate(style, seed, parts);
	ensureSprite();

	// Billboard axes: the modelview's first two rows (column-major) are the camera's right and up in this space.
	gBatch.style.fog = Lighting::emissiveFog();
	const float* m = gMv.top().data();
	const float rl = std::sqrt(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);
	const float ul = std::sqrt(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]);
	const float rx = m[0] / rl, ry = m[4] / rl, rz = m[8] / rl;
	const float ux = m[1] / ul, uy = m[5] / ul, uz = m[9] / ul;

	gSprite.Bind();
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	gBatch.begin(Primitive::Quads);
	for (int pass = 0; pass < 2; pass++) // smoke first, so the flames glow on top of it
		for (int i = 0; i < n; i++) {
			const Particle& q = parts[static_cast<size_t>(i)];
			if ((q.p >= SMOKE_FROM) != (pass == 0))
				continue;
			const float h = q.size / 2.f;
			const float cx = x + q.x, cy = y + q.y, cz = z + q.z;
			const float lit = style.flames ? fade : fade * light;
			gBatch.colour(q.r * lit, q.g * lit, q.b * lit, q.a * fade); // premultiplied: all four
			gBatch.texCoord(0, 0);
			gBatch.vertex(cx - (rx + ux) * h, cy - (ry + uy) * h, cz - (rz + uz) * h);
			gBatch.texCoord(1, 0);
			gBatch.vertex(cx + (rx - ux) * h, cy + (ry - uy) * h, cz + (rz - uz) * h);
			gBatch.texCoord(1, 1);
			gBatch.vertex(cx + (rx + ux) * h, cy + (ry + uy) * h, cz + (rz + uz) * h);
			gBatch.texCoord(0, 1);
			gBatch.vertex(cx - (rx - ux) * h, cy - (ry - uy) * h, cz - (rz - uz) * h);
		}
	gBatch.end();
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
}
