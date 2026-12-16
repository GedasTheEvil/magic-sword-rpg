#ifndef COLLISION_H
#define COLLISION_H

#include <optional>
#include <vector>
#include "collision_box.h"
#include "movement.h"

// Collision boxes of placed models and monsters (plan object-collision, design.md Movement, Blocking): the party walks
// round a tree's trunk or a monster, steps onto a box lower than its step, jumps over one the jump clears, and stands
// on it after. GL-free: the game, map-check and the unit tests share it.

// The box of a model from its frame-0 extents (model units), drawn at `scale`: its footprint and its top over the
// origin (whatever reaches below the origin, a trunk's root under a slope, adds no height).
CollisionBox boxOfExtents(float minX, float maxX, float minZ, float maxZ, float maxY, float scale);

// A box placed in the world: the model's origin at (x, y, z) turned by yawDeg (anticlockwise from above, as the
// model is drawn).
struct Obstacle {
	CollisionBox box;
	float x = 0.f, y = 0.f, z = 0.f;
	float yawDeg = 0.f;
	bool blocks = true; // false: a dead monster's body, walked through
	bool floor = true; // false: a monster, never stood on: a wall up to its top, jumped over but not onto

	[[nodiscard]] float top() const { return y + box.height; }
	// (px, pz) in the box's frame: along its x and z from its middle.
	[[nodiscard]] PlanPoint local(float px, float pz) const;
	// The same with the yaw's cos and sin (plan fast-loading): for many points against one box, computed once.
	struct Turn {
		float c, s;
	};
	[[nodiscard]] Turn turn() const;
	[[nodiscard]] PlanPoint local(float px, float pz, Turn t) const;
	[[nodiscard]] bool contains(float px, float pz, Turn t) const;
	[[nodiscard]] PlanPoint world(PlanPoint local) const; // back
	[[nodiscard]] bool contains(float px, float pz) const;
	// The circle at (px, pz) moved out of the footprint, as a wall pushes it: none when it does not overlap.
	[[nodiscard]] std::optional<PlanPoint> pushCircle(float px, float pz, float radius) const;
	// How far along a ray from (ox, oy, oz) with unit direction (dx, dy, dz) it enters the box (its footprint from y
	// up to its top; 0 when it starts inside); none when it misses (plan classic-mouse-mode: a right-click on decor).
	[[nodiscard]] std::optional<float> rayHit(float ox, float oy, float oz, float dx, float dy, float dz) const;
};

// A ground with the obstacles on it: a box whose top is within reach of the feet is a floor (stepped onto, landed
// on), a taller one where the body's height overlaps it is a wall; a monster's is a wall up to its top. The rest (the
// floors, the walls, the slides) is the base ground's.
class ObstacleGround final : public Ground {
  public:
	ObstacleGround(const Ground& base, const std::vector<Obstacle>& obstacles) : base(base), obstacles(obstacles) {}
	[[nodiscard]] std::optional<Footing> footing(float x, float z, float feet, float reach) const override;
	void pushOut(float& x, float& z, float feet, float reach) const override;
	[[nodiscard]] std::optional<PlanPoint> slideAgainst(float x, float z) const override {
		return base.slideAgainst(x, z);
	}

  private:
	const Ground& base;
	const std::vector<Obstacle>& obstacles;
};

#endif
