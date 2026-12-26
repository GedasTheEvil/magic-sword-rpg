#include "flames.h"
#include "decor_row.h"

#include <cmath>
#include <numbers>

std::optional<Flame> flameOf(const DecorRow& row, float x, float y, float z, float yawDeg, int line) {
	if (row.fire == FlameKind::None)
		return std::nullopt;
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float c = std::cos(yaw), s = std::sin(yaw);
	return Flame{
		row.fire,
		x + row.fireX * c + row.fireZ * s,
		y + row.fireY,
		z - row.fireX * s + row.fireZ * c,
		static_cast<std::uint32_t>(line) * 2654435761U
	};
}
