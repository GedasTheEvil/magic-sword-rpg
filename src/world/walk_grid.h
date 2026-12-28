#ifndef WALK_GRID_H
#define WALK_GRID_H

#include "collision.h"
#include "indoor.h"
#include "region.h"
#include <cstdint>
#include <optional>
#include <vector>

// Where the creatures walk (the monsters and animals, monsters.h; the villagers, walkers.h), GL-free. Cells: 1 m over
// a region (dry or wading water, not at its edge), half a metre indoors (plan bat-cave; open over a floor with room
// above it, the lowest floor where rooms overlap: one level); a step from one to its neighbour where the slope between
// them is walkable, or indoors a step up.
//
// The walls (plan creatures-fences) are the decor's boxes that stop a body: a fence is far thinner than a cell, so
// they are not seen by the cells alone. A step between two cells is shut where a body on the line between their middles
// would touch a wall; the straight line is tested against the walls themselves. tests/unit/creatures_fences_test.cpp.

namespace WalkGridTuning {
constexpr float OUTDOOR_CELL = 1.f; // metres: a 2 m gap in a fence always has a way through it
constexpr float INDOOR_CELL = 0.5f; // as the map checker's grid
constexpr float INDOOR_ROOM = 1.f; // the least room over an indoor floor a monster walks
constexpr float BODY = 0.39f; // metres a way keeps from the walls: a body's radius, less a hair
constexpr int PATH_NODES = 16000; // a path search gives up after this many cells
constexpr float NEAREST = 40.f; // metres round a goal out of reach the nearest place in reach is looked for
constexpr float BESIDE = 2.f; // metres round one that stands by a wall its way starts or ends in
} // namespace WalkGridTuning

class WalkGrid {
  public:
	WalkGrid() = default;
	WalkGrid(const Region& region, const std::vector<Obstacle>& decor);
	WalkGrid(const IndoorMap& map, const std::vector<Obstacle>& decor);
	// Whether a body can stand there: on an open cell, clear of the walls.
	[[nodiscard]] bool walkable(float x, float z) const;
	// Whether the ground there is walked, the walls aside: neither too steep nor too deep.
	[[nodiscard]] bool onGround(float x, float z) const;
	// The ground's height at the middle of the point's cell; none where it is not walked.
	[[nodiscard]] std::optional<float> groundAt(float x, float z) const;
	// Whether the point lies in a wall itself (a place on the map that is wrong).
	[[nodiscard]] bool inWall(float x, float z) const;
	// Whether a way leads from one point to the other: both on open cells (or beside one) that hang together.
	[[nodiscard]] bool connected(PlanPoint a, PlanPoint b) const;
	// The cells' middles from (fromX, fromZ) to (toX, toZ), the goal itself first, the next one last. No way there: to
	// the nearest place there is a way to (`reaches` tells); none when that is where it stands.
	// `nodes`: the cells it looks at before it gives up, and the way ends at the best place so far.
	[[nodiscard]] std::vector<PlanPoint>
	path(float fromX, float fromZ, float toX, float toZ, int nodes = WalkGridTuning::PATH_NODES) const;
	[[nodiscard]] static bool reaches(const std::vector<PlanPoint>& way, PlanPoint goal);
	// Whether a body walks the straight line between the two points: over walkable ground, clear of the walls.
	[[nodiscard]] bool straight(float ax, float az, float bx, float bz) const;
	// The same for the walls alone. A point nearer to a wall than a body (a horse at its rail) may leave it.
	[[nodiscard]] bool clearLine(float ax, float az, float bx, float bz) const;
	// The first place on the line where it is not `straight`; none when it is.
	[[nodiscard]] std::optional<PlanPoint> shutAt(float ax, float az, float bx, float bz) const;

	// By cell, row by row (the unit tests compare grids), and the ground at its middle.
	enum class Cell : std::uint8_t { Shut, Open, ByWall }; // ByWall: open ground, its middle in or beside a wall
	[[nodiscard]] const std::vector<Cell>& cells() const { return open; }
	[[nodiscard]] const std::vector<float>& cellHeights() const { return heights; }

  private:
	// A decor box that stops a body, in plan.
	struct Wall {
		float x = 0.f, z = 0.f; // its middle
		Obstacle::Turn turn{1.f, 0.f};
		float halfX = 0.f, halfZ = 0.f;
		[[nodiscard]] PlanPoint local(float px, float pz) const;
		// Metres from a point, from the segment a-b (in its frame) to its footprint: 0 where they meet.
		[[nodiscard]] float distance(PlanPoint p) const;
		[[nodiscard]] float distance(PlanPoint a, PlanPoint b) const;
	};
	[[nodiscard]] size_t index(int i, int j) const {
		return static_cast<size_t>(j) * static_cast<size_t>(width) + static_cast<size_t>(i);
	}
	[[nodiscard]] int cellAt(float x, float z) const; // -1 outside
	[[nodiscard]] PlanPoint middle(int i, int j) const;
	[[nodiscard]] PlanPoint middleOf(int c) const { return middle(c % width, c / width); }
	// Neighbouring cells a and b, the walls aside: open ground, the slope between them walkable.
	[[nodiscard]] bool slopeOpen(size_t a, size_t b) const;
	// The step from cell (i, j) to its neighbour (i + di, j + dj): the same both ways.
	[[nodiscard]] bool stepOpen(int i, int j, int di, int dj) const;
	void build(const std::vector<Obstacle>& decor); // the walls, what they shut, the areas; the ground is laid
	void addWall(const Wall& w);
	void findAreas();
	[[nodiscard]] const std::vector<int>* wallsNear(float x, float z) const;
	// The open cell beside the point a way starts in: its own, else the nearest a body gets to from it; -1: none.
	[[nodiscard]] int cellBeside(float x, float z, int area) const;
	// The nearest open cell of the area; of any (ANY_AREA): none higher than the point.
	[[nodiscard]] int nearestIn(int area, float x, float z, float within) const;

	int width = 0, depth = 0;
	float originX = 0.f, originZ = 0.f; // the first cell's north-west corner
	float cell = WalkGridTuning::OUTDOOR_CELL; // its side
	float stepUp = 0.f; // a rise always passable between two cells (indoors a step), past the slope's
	std::vector<Cell> open;
	std::vector<float> heights;
	std::vector<std::uint8_t> shut; // by cell: the steps east, south, south-east, south-west a wall shuts (a bit each)
	std::vector<int> areas; // by cell: the cells that hang together share a number; -1 where not Open
	std::vector<int> areaSizes; // cells, by area
	std::vector<Wall> walls;
	int bucketsWide = 0, bucketsDeep = 0; // the walls by area
	std::vector<std::vector<int>> buckets;
};

#endif
