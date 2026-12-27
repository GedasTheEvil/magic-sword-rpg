#ifndef FLAMES_H
#define FLAMES_H

#include <cstdint>
#include <optional>
#include "tables_fwd.h"
#include "decor_row.h"

// A flame a decor model carries (decor.tsv's fire, plan map-indoor), where it burns in the world. GL-free: the game
// draws and lights it (render/flame_light.h), the map checker counts its light (plan map-check).
struct Flame {
	FlameKind kind = FlameKind::None;
	float x = 0.f, y = 0.f, z = 0.f;
	std::uint32_t seed = 0;
};

// The flame of a decor row placed at (x, y, z) turned by yawDeg; none for a row without fire. `line` seeds its flicker.
std::optional<Flame> flameOf(const DecorRow& row, float x, float y, float z, float yawDeg, int line);

#endif
