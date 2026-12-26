#ifndef FIRE_H
#define FIRE_H

#include <cstdint>

// Fire particles (plan map-indoor; dungeon-crawl's graphics/fire.h, its flames only, in metres): camera-facing sprites
// that rise from a point, yellow -> orange -> red -> dark grey smoke, then fade out. Stateless: every particle is a
// function of (seed, index, game time), so any number of fires cost no memory or update step.

// One colour stop of the ramp over a particle's life (0..1). add = 1 blends additively (glowing flame), 0 blends over
// (smoke that darkens).
struct FireKey {
	float p, r, g, b, a, add;
};

struct FireStyle {
	int count; // particles alive at once
	float lifeMs; // average particle life
	float spawnRadius; // metres around the origin
	float height; // how far a particle rises over its life, metres
	float size; // sprite side at birth, metres
	float sway; // sideways drift of the smoke, metres
	float smoke; // smoke opacity, 0..1
	bool flames = true; // false: pale smoke alone, from birth on
};

namespace Fire {
// dungeon-crawl's, its world units (a 2.5 m tile of 40) in metres.
constexpr float METRES_PER_UNIT = 2.5f / 40.f;
constexpr FireStyle TORCH =
	{40, 900.f, 1.4f * METRES_PER_UNIT, 15.f * METRES_PER_UNIT, 3.4f * METRES_PER_UNIT, 2.5f * METRES_PER_UNIT, 0.75f};
constexpr FireStyle BRAZIER =
	{72, 1100.f, 3.5f * METRES_PER_UNIT, 20.f * METRES_PER_UNIT, 4.4f * METRES_PER_UNIT, 3.5f * METRES_PER_UNIT, 0.9f};
constexpr FireStyle OIL_LAMP =
	{14, 600.f, 0.4f * METRES_PER_UNIT, 5.f * METRES_PER_UNIT, 1.6f * METRES_PER_UNIT, 0.8f * METRES_PER_UNIT, 0.3f};
// Smoke seeping through a roof (plan pirtis: a smoke bath has no chimney), in metres: along its ridge, slow, thin.
constexpr FireStyle ROOF_SMOKE = {44, 6500.f, 2.f, 3.6f, 1.1f, 0.9f, 0.55f, false};
// Smoke out of a chimney (plan banya), in metres: a narrow plume.
constexpr FireStyle CHIMNEY_SMOKE = {44, 6000.f, 0.14f, 4.6f, 0.75f, 1.1f, 0.6f, false};

// Draws one fire at (x, y, z) in the current modelview's space. Call after the opaque scene, inside Lighting's
// begin..end (for its haze): the sprites test depth but do not write it. fade 0..1 dims it (1: full).
// light 0..1: the daylight on smoke without flames, which does not glow.
void draw(const FireStyle& style, float x, float y, float z, std::uint32_t seed, float fade = 1.f, float light = 1.f);
// A glowing ball at (x, y, z) (plan magic-normal-spells: a spell's missile), `size` metres across, in a colour,
// flickering by `seed`; as draw, after the opaque scene. cover: how much it hides what is behind (0: only light added, which
// is white before a bright sky).
void glow(float x, float y, float z, float size, float r, float g, float b, std::uint32_t seed, float cover = 0.f);
} // namespace Fire

#endif
