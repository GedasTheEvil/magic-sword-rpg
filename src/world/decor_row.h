#ifndef DECOR_ROW_H
#define DECOR_ROW_H

#include "collision_box.h"
#include "surface.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

// A row of decor.tsv and of textures.tsv (plan data-tables; tables.h loads them).

// A flame a decor model carries (plan map-indoor): its fire and its light (render/fire.h, Lighting).
enum class FlameKind : std::uint8_t {
	None,
	Torch,
	Brazier,
	Lamp,
	Smoke,
	Chimney
}; // Smoke: a fire inside, no light, through the roof (plan pirtis); Chimney: the same, out of a chimney (plan banya)
constexpr std::array<const char*, 6> FLAME_NAMES = {"", "torch", "brazier", "lamp", "smoke", "chimney"};

// When a building's windows are lit at night (plan night-lights; night_lights.h): a home till bedtime, late all night
// (a tavern, a watch), dim all night (a church's candles).
enum class WindowLight : std::uint8_t { Dark, Home, Late, Dim };
constexpr std::array<const char*, 4> WINDOW_LIGHT_NAMES = {"", "home", "late", "dim"};

struct DecorRow {
	std::string id, name; // name: what a look shows ("Oak")
	std::string model; // media/models/decor/<model>.md3, in metres
	std::string texture; // media/textures/decor/<texture>.png; default: the model's
	FlameKind fire = FlameKind::None; // the flame it carries, drawn and lit wherever it stands
	float fireX = 0.f, fireY = 0.f, fireZ = 0.f; // where, metres in the model's frame (y up, before its yaw)
	BoxColumn box; // what blocks the party (plan object-collision)
	float speed = 0.f; // frames a second of a model that moves by itself (plan windmill-sails); 0: the model's default
	WindowLight windows = WindowLight::Dark; // its panes (its .detail marks them) glow at night
	bool floats = false; // a boat (plan town-props): outdoors its origin lies on the water, not on the bed
	std::string fruit; // a fruit tree (plan map-items): the decor row of its fruit, drawn with it while some are left
	int line = 0;
};

// A tree's trunk: half its first box's wider side.
[[nodiscard]] inline float trunkRadius(const DecorRow& row) {
	return row.box.boxes.empty() ? 0.f : std::max(row.box.boxes.front().halfX, row.box.boxes.front().halfZ);
}

// The textures of indoor maps' walls, floors and ceilings (plan map-indoor, textures.tsv; `tex` in a map names a
// row). picture: media/textures/<picture>.png, default indoor/<id>, with its normal map <picture>_n.png beside it.
// surface: the ground it is for the footsteps.
struct TextureRow {
	std::string id;
	std::string picture;
	SurfaceKind surface = SurfaceKind::Rock;
	int line = 0;
};

#endif
