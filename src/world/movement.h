#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <optional>
#include "body.h"
#include "indoor.h"
#include "region.h"
#include "surface.h"
#include "tables_fwd.h"

// The party's movement (plan first-person-movement, design.md Movement): the body (body.h) walks, runs, strafes,
// jumps and falls over a region's ground or through an indoor map's sectors, smoothly, without a grid. GL-free: the
// game, the map checker and the unit tests move it the same way.
//
// One update: the move for the keys held, in steps of at most 0.2 m, each pushed out of the walls (a wall is an edge
// whose far side has no room for the body: no floor in reach, no headroom, too steep; indoors the far side counts only
// in a sector that joins the edge, plan movement-unjoined-walls), then the feet follow the floor (up a step, down as
// far as a step) or the body falls.

struct Body {
	float x = 0.f, z = 0.f;
	float feet = 0.f; // the height of its soles
	bool grounded = true;
	float vx = 0.f, vy = 0.f, vz = 0.f; // in the air: the jump's or the fall's speed
	float fallTop = 0.f; // in the air: the highest the feet were
	float toStride = BodyTuning::STRIDE; // metres walked until the next footstep
	int sector = -1; // indoors: the sector whose floor it stands on (or is over)

	[[nodiscard]] float eye() const { return feet + BodyTuning::EYE_HEIGHT; }
};

// The keys held: forward and strafe each -1 to 1 (strafe above 0: right), the way it looks (0 north, 90 west).
struct MoveInput {
	float forward = 0.f, strafe = 0.f;
	float yawDeg = 0.f;
	bool run = false;
	float speed = 0.f; // metres a second, a monster's (plan monster-combat); 0: the walk's or the run's
	bool jump = false; // a jump starts when it stands on the ground
};

// What happened in one update, for the sounds (and the fall damage, plan party-stats).
struct MoveEvents {
	int footsteps = 0;
	bool jumped = false;
	std::optional<float> landed; // the height it fell, from the top of the jump or the edge it walked off
};

// Where the body can be: the floor under a point and the room above it.
struct Footing {
	float floor = 0.f;
	float ceiling = 0.f; // outdoors: far up
	int sector = -1; // indoors: the floor's sector
};

// The world the body moves in: a region's ground or an indoor map.
class Ground {
  public:
	Ground() = default;
	Ground(const Ground&) = delete;
	Ground& operator=(const Ground&) = delete;
	Ground(Ground&&) = delete;
	Ground& operator=(Ground&&) = delete;
	virtual ~Ground() = default;
	// The floor the body stands on with its centre at (x, z) and its feet at `feet`: the highest one at most `reach`
	// above the feet, with the body's height of room above it and not too steep to walk up; none where it fits on no
	// floor.
	[[nodiscard]] virtual std::optional<Footing> footing(float x, float z, float feet, float reach) const = 0;
	// The centre moved out of the walls it overlaps (a wall: an edge whose far side has no footing; indoors: an edge of
	// the sector the body is in whose far side has no footing in a sector that joins it there).
	virtual void pushOut(float& x, float& z, float feet, float reach) const = 0;
	// Where a move to (x, z) has no footing: the direction (unit, in plan) the move loses its part along, so it slides
	// on (outdoors: up the slope, the contour is left); none: it stops.
	[[nodiscard]] virtual std::optional<PlanPoint> slideAgainst(float x, float z) const = 0;
};

class OutdoorGround final : public Ground {
  public:
	// `waterWalk` (plan water-walk): the water carries the body, its soles WATER_SINK under the surface, wherever the
	// ground lies deeper. The party's own ground alone: the monsters and the map checker keep the shore.
	explicit OutdoorGround(const Region& region, bool waterWalk = false) : region(region), waterWalk(waterWalk) {}
	[[nodiscard]] std::optional<Footing> footing(float x, float z, float feet, float reach) const override;
	void pushOut(float& x, float& z, float feet, float reach) const override; // the region's walk limit
	[[nodiscard]] std::optional<PlanPoint> slideAgainst(float x, float z) const override;
	// The ground's rise a metre east and south at (x, z).
	[[nodiscard]] PlanPoint gradient(float x, float z) const;

  private:
	const Region& region;
	bool waterWalk;
};

class IndoorGround final : public Ground {
  public:
	explicit IndoorGround(const IndoorMap& map) : map(map) {}
	[[nodiscard]] std::optional<Footing> footing(float x, float z, float feet, float reach) const override;
	void pushOut(float& x, float& z, float feet, float reach) const override;
	[[nodiscard]] std::optional<PlanPoint> slideAgainst(float /*x*/, float /*z*/) const override {
		return std::nullopt;
	}

  private:
	// Whether sector s's edge e opens at (x, z), just past it: a sector joining it there has a footing.
	[[nodiscard]] bool openThrough(const Sector& s, size_t e, float x, float z, float feet, float reach) const;

	const IndoorMap& map;
};

// One update of `seconds` (at most 0.1 counts: a long frame moves no farther).
MoveEvents moveBody(const Ground& ground, Body& body, const MoveInput& input, float seconds);

// The body on the floor under (x, z) within a step of `feet` (none: no footing there).
std::optional<Body> placeBody(const Ground& ground, float x, float z, float feet);

// What the feet tread on, for the footsteps: the surface, or water when it wades.
struct Tread {
	SurfaceKind surface = SurfaceKind::Grass;
	bool water = false;
};
Tread treadOutdoors(const Region& region, const Body& body);
Tread treadIndoors(const IndoorMap& map, const Tables& tables, const Body& body);

#endif
