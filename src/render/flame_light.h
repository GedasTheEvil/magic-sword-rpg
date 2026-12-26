#ifndef FLAME_LIGHT_H
#define FLAME_LIGHT_H

#include "fire.h"
#include "lighting.h"
#include "../world/flames.h"
#include "../world/decor_row.h"

// The light of each flame kind (dungeon-crawl's, in metres: Fire::METRES_PER_UNIT; its models' shadows, plan
// realistic-shadows), for the game and the map checker
// (plan map-check: where more than Lighting::MAX_LIGHTS meet).
// Smoke alone gives none (plan pirtis).
constexpr bool givesLight(FlameKind kind) {
	return kind != FlameKind::None && kind != FlameKind::Smoke && kind != FlameKind::Chimney;
}

inline Lighting::LightDef lightOf(FlameKind kind) {
	const Lighting::LightDef& def = kind == FlameKind::Brazier ? Lighting::BRAZIER
									: kind == FlameKind::Lamp  ? Lighting::OIL_LAMP
															   : Lighting::TORCH;
	return {def.r, def.g, def.b, def.radius * Fire::METRES_PER_UNIT, def.flicker, def.shadow};
}
constexpr float FLAME_LIGHT_LIFT = 0.25f; // the light above and in front of the flame, metres (dungeon-crawl's)

#endif
