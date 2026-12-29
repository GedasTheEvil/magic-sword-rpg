#include "walk_grid.h"
#include "body.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <numbers>
#include <queue>
#include <utility>

namespace {

using namespace WalkGridTuning;

constexpr float BUCKET = 4.f; // metres: the walls kept by area
constexpr int ANY_AREA = -2;
constexpr int LEDGE = 100; // cells: a smaller patch on a slope leads nowhere
constexpr float OFF_SLOPE = 25.f; // metres one on ground too steep to walk looks for a way off it
constexpr float LINE_SLACK = 0.5f; // metres a wall reaches past its bucket: a line's samples may cut a bucket's corner

struct Direction {
	int di, dj;
};
// The steps kept by cell; the other four are a neighbour's.
constexpr std::array<Direction, 4> KEPT{{{1, 0}, {0, 1}, {1, 1}, {-1, 1}}};

// The bit of a step in `shut`, from the cell that keeps it.
constexpr std::uint8_t bitOf(int di, int dj) {
	if (dj == 0)
		return 1U;
	return di == 0 ? 2U : di > 0 ? 4U : 8U;
}

float length(float x, float z) { return std::sqrt(x * x + z * z); }
float planDistance(float ax, float az, float bx, float bz) { return length(bx - ax, bz - az); }

float pointToSegment(PlanPoint p, PlanPoint a, PlanPoint b) {
	const float dx = b.x - a.x, dz = b.z - a.z, len2 = dx * dx + dz * dz;
	const float t = len2 > 0.f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / len2, 0.f, 1.f) : 0.f;
	return planDistance(p.x, p.z, a.x + t * dx, a.z + t * dz);
}

} // namespace

PlanPoint WalkGrid::Wall::local(float px, float pz) const {
	const float dx = px - x, dz = pz - z;
	return {dx * turn.c - dz * turn.s, dx * turn.s + dz * turn.c};
}

float WalkGrid::Wall::distance(PlanPoint p) const {
	return length(std::max(0.f, std::abs(p.x) - halfX), std::max(0.f, std::abs(p.z) - halfZ));
}

float WalkGrid::Wall::distance(PlanPoint a, PlanPoint b) const {
	// The segment through the footprint: the slabs, one axis at a time.
	float enter = 0.f, leave = 1.f;
	const auto slab = [&](float from, float to, float half) {
		const float d = to - from;
		if (std::abs(d) < 1e-6f)
			return std::abs(from) <= half;
		const float t0 = (-half - from) / d, t1 = (half - from) / d;
		enter = std::max(enter, std::min(t0, t1));
		leave = std::min(leave, std::max(t0, t1));
		return enter <= leave;
	};
	if (slab(a.x, b.x, halfX) && slab(a.z, b.z, halfZ))
		return 0.f;
	float least = std::min(distance(a), distance(b));
	for (const float sx : {-1.f, 1.f})
		for (const float sz : {-1.f, 1.f})
			least = std::min(least, pointToSegment({sx * halfX, sz * halfZ}, a, b));
	return least;
}

PlanPoint WalkGrid::middle(int i, int j) const {
	return {originX + (static_cast<float>(i) + 0.5f) * cell, originZ + (static_cast<float>(j) + 0.5f) * cell};
}

WalkGrid::WalkGrid(const IndoorMap& map, const std::vector<Obstacle>& decor) : cell(INDOOR_CELL) {
	float minX = std::numeric_limits<float>::max(), minZ = minX, maxX = -minX, maxZ = -minX;
	for (const Sector& s : map.sectors)
		for (const PlanPoint& p : s.points) {
			minX = std::min(minX, p.x);
			maxX = std::max(maxX, p.x);
			minZ = std::min(minZ, p.z);
			maxZ = std::max(maxZ, p.z);
		}
	if (minX > maxX)
		return;
	originX = minX;
	originZ = minZ;
	width = static_cast<int>(std::ceil((maxX - minX) / cell));
	depth = static_cast<int>(std::ceil((maxZ - minZ) / cell));
	stepUp = BodyTuning::STEP;
	open.assign(static_cast<size_t>(width) * static_cast<size_t>(depth), Cell::Shut);
	heights.assign(open.size(), 0.f);
	for (int j = 0; j < depth; j++)
		for (int i = 0; i < width; i++) {
			const PlanPoint p = middle(i, j);
			std::optional<float> lowest;
			for (const Sector& s : map.sectors) {
				if (s.points.size() < 3 || !s.contains(p.x, p.z))
					continue;
				const float floor = s.floorAt(p.x, p.z);
				if (s.ceilingAt(p.x, p.z) - floor >= INDOOR_ROOM && (!lowest || floor < *lowest))
					lowest = floor;
			}
			open[index(i, j)] = lowest ? Cell::Open : Cell::Shut;
			heights[index(i, j)] = lowest.value_or(0.f);
		}
	build(decor);
}

WalkGrid::WalkGrid(const Region& region, const std::vector<Obstacle>& decor)
	: width(static_cast<int>(region.sizeX() / OUTDOOR_CELL)), depth(static_cast<int>(region.sizeZ() / OUTDOOR_CELL)) {
	open.assign(static_cast<size_t>(width) * static_cast<size_t>(depth), Cell::Shut);
	heights.assign(open.size(), 0.f);
	const WalkLimit limit = region.walkLimit(); // closed past it, and the outermost cells inside it
	const float steepest = BodyTuning::maxGradient() * BodyTuning::maxGradient();
	const float deepest = region.text.water ? *region.text.water - BodyTuning::WADE_DEPTH
											: std::numeric_limits<float>::lowest();
	for (int j = 0; j < depth; j++)
		for (int i = 0; i < width; i++) {
			// Region::heightAt and its gradient at the cell's middle, from the four samples round it: too steep to walk
			// up is shut, whichever way the step goes (as OutdoorGround::footing).
			const PlanPoint p = middle(i, j);
			const float fi = p.x / CELL_METRES, fj = p.z / CELL_METRES;
			const auto si = static_cast<int>(fi), sj = static_cast<int>(fj);
			const float x = fi - static_cast<float>(si), z = fj - static_cast<float>(sj);
			const float nw = region.height(si, sj), ne = region.height(si + 1, sj);
			const float sw = region.height(si, sj + 1), se = region.height(si + 1, sj + 1);
			const float north = nw + (ne - nw) * x, south = sw + (se - sw) * x;
			const float h = north + (south - north) * z;
			const float east = ((ne - nw) * (1.f - z) + (se - sw) * z) / CELL_METRES;
			const float down = (south - north) / CELL_METRES;
			heights[index(i, j)] = h;
			const bool inside = p.x > limit.west + CELL_METRES && p.z > limit.north + CELL_METRES &&
								p.x < limit.east - CELL_METRES && p.z < limit.south - CELL_METRES;
			const bool walked = h >= deepest && east * east + down * down <= steepest;
			open[index(i, j)] = inside && walked ? Cell::Open : Cell::Shut;
		}
	build(decor);
}

void WalkGrid::build(const std::vector<Obstacle>& decor) {
	shut.assign(open.size(), 0);
	bucketsWide = static_cast<int>(static_cast<float>(width) * cell / BUCKET) + 1;
	bucketsDeep = static_cast<int>(static_cast<float>(depth) * cell / BUCKET) + 1;
	buckets.assign(static_cast<size_t>(bucketsWide) * static_cast<size_t>(bucketsDeep), {});
	// Which boxes stop a body, by the bare ground under their middles (as ObstacleGround: not one stepped onto, nor
	// one over its head).
	std::vector<bool> stops(decor.size());
	for (size_t n = 0; n < decor.size(); n++) {
		const Obstacle& o = decor[n];
		const PlanPoint at = o.world({0.f, 0.f});
		const int c = cellAt(at.x, at.z);
		const bool known = c >= 0 && open[static_cast<size_t>(c)] != Cell::Shut;
		const float ground = known ? heights[static_cast<size_t>(c)] : o.y;
		stops[n] = o.blocks && o.top() > ground + BodyTuning::STEP && o.y < ground + BodyTuning::HEIGHT;
	}
	for (size_t n = 0; n < decor.size(); n++) {
		const Obstacle& o = decor[n];
		if (!o.blocks)
			continue;
		const PlanPoint at = o.world({0.f, 0.f});
		const Wall w{at.x, at.z, o.turn(), o.box.halfX, o.box.halfZ};
		if (stops[n]) {
			addWall(w);
			continue;
		}
		// One stepped onto (a pier's deck, a log boat): they go round it, not over it.
		const float reachX = w.halfX * std::abs(w.turn.c) + w.halfZ * std::abs(w.turn.s);
		const float reachZ = w.halfX * std::abs(w.turn.s) + w.halfZ * std::abs(w.turn.c);
		const int i0 = std::max(0, static_cast<int>(std::floor((w.x - reachX - originX) / cell)));
		const int i1 = std::min(width - 1, static_cast<int>(std::floor((w.x + reachX - originX) / cell)));
		const int j0 = std::max(0, static_cast<int>(std::floor((w.z - reachZ - originZ) / cell)));
		const int j1 = std::min(depth - 1, static_cast<int>(std::floor((w.z + reachZ - originZ) / cell)));
		for (int j = j0; j <= j1; j++)
			for (int i = i0; i <= i1; i++) {
				const PlanPoint p = w.local(middle(i, j).x, middle(i, j).z);
				if (std::abs(p.x) < w.halfX && std::abs(p.z) < w.halfZ)
					open[index(i, j)] = Cell::Shut;
			}
	}
	findAreas();
}

void WalkGrid::addWall(const Wall& w) {
	const int id = static_cast<int>(walls.size());
	walls.push_back(w);
	const float reachX = w.halfX * std::abs(w.turn.c) + w.halfZ * std::abs(w.turn.s) + BODY;
	const float reachZ = w.halfX * std::abs(w.turn.s) + w.halfZ * std::abs(w.turn.c) + BODY;
	const auto range = [](float middle, float reach, float side, int count) {
		return std::pair{
			std::max(0, static_cast<int>(std::floor((middle - reach) / side))),
			std::min(count - 1, static_cast<int>(std::floor((middle + reach) / side)))
		};
	};
	const auto [bi0, bi1] = range(w.x - originX, reachX + LINE_SLACK, BUCKET, bucketsWide);
	const auto [bj0, bj1] = range(w.z - originZ, reachZ + LINE_SLACK, BUCKET, bucketsDeep);
	for (int j = bj0; j <= bj1; j++)
		for (int i = bi0; i <= bi1; i++)
			buckets[static_cast<size_t>(j) * static_cast<size_t>(bucketsWide) + static_cast<size_t>(i)].push_back(id);
	// A cell more on each side: a step from there may cross it.
	const auto [i0, i1] = range(w.x - originX, reachX + cell, cell, width);
	const auto [j0, j1] = range(w.z - originZ, reachZ + cell, cell, depth);
	for (int j = j0; j <= j1; j++)
		for (int i = i0; i <= i1; i++) {
			const PlanPoint m = middle(i, j), a = w.local(m.x, m.z);
			const float gap = w.distance(a);
			if (gap >= BODY + cell * std::numbers::sqrt2_v<float>)
				continue; // no step from here comes near
			if (open[index(i, j)] == Cell::Open && gap < BODY)
				open[index(i, j)] = Cell::ByWall;
			for (const auto [di, dj] : KEPT) {
				const PlanPoint n = middle(i + di, j + dj);
				if (w.distance(a, w.local(n.x, n.z)) < BODY)
					shut[index(i, j)] |= bitOf(di, dj);
			}
		}
}

void WalkGrid::findAreas() {
	areas.assign(open.size(), -1);
	areaSizes.clear();
	std::vector<int> todo;
	for (size_t c = 0; c < open.size(); c++) {
		if (open[c] != Cell::Open || areas[c] >= 0)
			continue;
		const int count = static_cast<int>(areaSizes.size());
		int size = 1;
		areas[c] = count;
		todo.assign(1, static_cast<int>(c));
		while (!todo.empty()) {
			const int at = todo.back();
			todo.pop_back();
			const int i = at % width, j = at / width;
			for (int dj = -1; dj <= 1; dj++)
				for (int di = -1; di <= 1; di++) {
					if (i + di < 0 || j + dj < 0 || i + di >= width || j + dj >= depth)
						continue;
					const size_t n = index(i + di, j + dj);
					if (areas[n] >= 0 || !stepOpen(i, j, di, dj))
						continue;
					areas[n] = count;
					size++;
					todo.push_back(static_cast<int>(n));
				}
		}
		areaSizes.push_back(size);
	}
}

int WalkGrid::cellAt(float x, float z) const {
	const int i = static_cast<int>(std::floor((x - originX) / cell));
	const int j = static_cast<int>(std::floor((z - originZ) / cell));
	return i < 0 || j < 0 || i >= width || j >= depth ? -1 : j * width + i;
}

const std::vector<int>* WalkGrid::wallsNear(float x, float z) const {
	const int i = static_cast<int>(std::floor((x - originX) / BUCKET));
	const int j = static_cast<int>(std::floor((z - originZ) / BUCKET));
	if (i < 0 || j < 0 || i >= bucketsWide || j >= bucketsDeep)
		return nullptr;
	return &buckets[static_cast<size_t>(j) * static_cast<size_t>(bucketsWide) + static_cast<size_t>(i)];
}

bool WalkGrid::walkable(float x, float z) const {
	const int c = cellAt(x, z);
	if (c < 0 || open[static_cast<size_t>(c)] != Cell::Open)
		return false;
	const std::vector<int>* near = wallsNear(x, z);
	return near == nullptr || std::ranges::none_of(*near, [&](int id) {
			   const Wall& w = walls[static_cast<size_t>(id)];
			   const PlanPoint p = w.local(x, z);
			   return w.distance(p) < BODY;
		   });
}

bool WalkGrid::onGround(float x, float z) const {
	const int c = cellAt(x, z);
	return c >= 0 && open[static_cast<size_t>(c)] != Cell::Shut;
}

std::optional<float> WalkGrid::groundAt(float x, float z) const {
	return onGround(x, z) ? std::optional(heights[static_cast<size_t>(cellAt(x, z))]) : std::nullopt;
}

bool WalkGrid::inWall(float x, float z) const {
	const std::vector<int>* near = wallsNear(x, z);
	return near != nullptr && std::ranges::any_of(*near, [&](int id) {
			   const Wall& w = walls[static_cast<size_t>(id)];
			   return w.distance(w.local(x, z)) <= 0.f;
		   });
}

bool WalkGrid::slopeOpen(size_t a, size_t b) const {
	if (open[a] == Cell::Shut || open[b] == Cell::Shut)
		return false;
	const auto w = static_cast<size_t>(width);
	const bool slant = a % w != b % w && a / w != b / w;
	const float across = cell * (slant ? std::numbers::sqrt2_v<float> : 1.f);
	return std::abs(heights[a] - heights[b]) <= std::max(stepUp, BodyTuning::maxGradient() * across);
}

bool WalkGrid::stepOpen(int i, int j, int di, int dj) const {
	const size_t a = index(i, j), b = index(i + di, j + dj);
	if (open[a] != Cell::Open || open[b] != Cell::Open)
		return false;
	const bool kept = dj > 0 || (dj == 0 && di > 0); // else the neighbour keeps it, the other way round
	if ((kept ? shut[a] & bitOf(di, dj) : shut[b] & bitOf(-di, -dj)) != 0 || !slopeOpen(a, b))
		return false;
	if (di == 0 || dj == 0)
		return true;
	// A diagonal step does not cut the corner of shut ground.
	const size_t p = index(i + di, j), q = index(i, j + dj);
	return slopeOpen(a, p) && slopeOpen(a, q) && slopeOpen(p, b) && slopeOpen(q, b);
}

bool WalkGrid::clearLine(float ax, float az, float bx, float bz) const {
	const int steps = std::max(1, static_cast<int>(std::ceil(planDistance(ax, az, bx, bz) / LINE_SLACK)));
	const std::vector<int>* last = nullptr;
	for (int s = 0; s <= steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		const std::vector<int>* near = wallsNear(ax + (bx - ax) * t, az + (bz - az) * t);
		if (near == nullptr || near == last)
			continue;
		last = near;
		for (const int id : *near) {
			const Wall& w = walls[static_cast<size_t>(id)];
			const PlanPoint a = w.local(ax, az), b = w.local(bx, bz);
			const float gap = w.distance(a, b);
			if (gap >= BODY)
				continue;
			// An end beside the wall is no way through it; one that stands in it comes out.
			const float fromA = w.distance(a);
			if (gap <= 0.f ? fromA > 0.f : std::min(fromA, w.distance(b)) >= BODY)
				return false;
		}
	}
	return true;
}

bool WalkGrid::straight(float ax, float az, float bx, float bz) const {
	int last = cellAt(ax, az);
	if (last < 0)
		return false;
	const int steps = std::max(1, static_cast<int>(planDistance(ax, az, bx, bz) / (cell * 0.5f)));
	for (int s = 1; s <= steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		const int c = cellAt(ax + (bx - ax) * t, az + (bz - az) * t);
		if (c < 0 || (c != last && !slopeOpen(static_cast<size_t>(last), static_cast<size_t>(c))))
			return false;
		last = c;
	}
	return clearLine(ax, az, bx, bz);
}

std::optional<PlanPoint> WalkGrid::shutAt(float ax, float az, float bx, float bz) const {
	const int steps = std::max(1, static_cast<int>(std::ceil(planDistance(ax, az, bx, bz) / cell)));
	for (int s = 1; s <= steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		const PlanPoint to{ax + (bx - ax) * t, az + (bz - az) * t};
		if (!straight(ax, az, to.x, to.z))
			return to;
	}
	return std::nullopt;
}

int WalkGrid::nearestIn(int area, float x, float z, float within) const {
	const int ci = static_cast<int>(std::floor((x - originX) / cell)),
			  cj = static_cast<int>(std::floor((z - originZ) / cell));
	const int most = static_cast<int>(std::ceil(within / cell));
	const int own = cellAt(x, z);
	const auto fits = [&](size_t c) {
		if (area != ANY_AREA)
			return areas[c] == area;
		return areas[c] >= 0 && areaSizes[static_cast<size_t>(areas[c])] >= LEDGE &&
			   (own < 0 || heights[c] <= heights[static_cast<size_t>(own)] + stepUp);
	};
	int best = -1;
	float nearest = within;
	for (int ring = 0; ring <= most && (static_cast<float>(ring) - 1.f) * cell <= nearest; ring++)
		for (int j = std::max(0, cj - ring); j <= std::min(depth - 1, cj + ring); j++) {
			const bool whole = std::abs(j - cj) == ring; // the ring's top and bottom rows, else its two ends
			for (int i = ci - ring; i <= ci + ring; i += whole || ring == 0 ? 1 : 2 * ring) {
				if (i < 0 || i >= width || !fits(index(i, j)))
					continue;
				const PlanPoint p = middle(i, j);
				if (const float d = planDistance(p.x, p.z, x, z); d < nearest) {
					nearest = d;
					best = static_cast<int>(index(i, j));
				}
			}
		}
	return best;
}

int WalkGrid::cellBeside(float x, float z, int area) const {
	const auto fits = [&](int c) {
		return c >= 0 && open[static_cast<size_t>(c)] == Cell::Open &&
			   (area == ANY_AREA || areas[static_cast<size_t>(c)] == area);
	};
	if (const int own = cellAt(x, z); fits(own))
		return own;
	int best = -1;
	float nearest = BESIDE;
	const int most = static_cast<int>(BESIDE / cell);
	for (int dj = -most; dj <= most; dj++)
		for (int di = -most; di <= most; di++) {
			const int c = cellAt(x + static_cast<float>(di) * cell, z + static_cast<float>(dj) * cell);
			if (!fits(c))
				continue;
			const PlanPoint p = middleOf(c);
			const float d = planDistance(p.x, p.z, x, z);
			if (d < nearest && clearLine(x, z, p.x, p.z)) {
				nearest = d;
				best = c;
			}
		}
	return best;
}

bool WalkGrid::connected(PlanPoint a, PlanPoint b) const {
	const int from = cellBeside(a.x, a.z, ANY_AREA);
	return from >= 0 && cellBeside(b.x, b.z, areas[static_cast<size_t>(from)]) >= 0;
}

bool WalkGrid::reaches(const std::vector<PlanPoint>& way, PlanPoint goal) {
	return !way.empty() && way.front().x == goal.x && way.front().z == goal.z;
}

std::vector<PlanPoint> WalkGrid::path(float fromX, float fromZ, float toX, float toZ, int nodes) const {
	int start = cellBeside(fromX, fromZ, ANY_AREA);
	const bool slid = start < 0; // onto a steep slope: down it first
	if (slid)
		start = nearestIn(ANY_AREA, fromX, fromZ, OFF_SLOPE);
	if (start < 0)
		return {};
	const int area = areas[static_cast<size_t>(start)];
	int goal = cellBeside(toX, toZ, area);
	const bool joined = goal >= 0;
	if (!joined)
		goal = nearestIn(area, toX, toZ, NEAREST);
	if (goal < 0)
		return slid ? std::vector<PlanPoint>{middleOf(start)} : std::vector<PlanPoint>{};
	const PlanPoint aim = middleOf(goal);
	const auto guess = [&](int c) {
		const PlanPoint p = middleOf(c);
		return planDistance(p.x, p.z, aim.x, aim.z);
	};
	std::vector<float> cost(open.size(), -1.f);
	std::vector<int> from(open.size(), -1);
	using Node = std::pair<float, int>;
	std::priority_queue<Node, std::vector<Node>, std::greater<>> todo;
	cost[static_cast<size_t>(start)] = 0.f;
	todo.emplace(guess(start), start);
	int best = start;
	for (int seen = 0; !todo.empty() && seen < nodes; seen++) {
		const int c = todo.top().second;
		todo.pop();
		if (guess(c) < guess(best))
			best = c;
		if (c == goal)
			break;
		const int i = c % width, j = c / width;
		for (int dj = -1; dj <= 1; dj++)
			for (int di = -1; di <= 1; di++) {
				if ((di == 0 && dj == 0) || i + di < 0 || j + dj < 0 || i + di >= width || j + dj >= depth ||
					!stepOpen(i, j, di, dj))
					continue;
				const auto n = static_cast<int>(index(i + di, j + dj));
				const float step = cell * (di != 0 && dj != 0 ? std::numbers::sqrt2_v<float> : 1.f);
				const float total = cost[static_cast<size_t>(c)] + step;
				float& known = cost[static_cast<size_t>(n)];
				if (known >= 0.f && known <= total)
					continue;
				known = total;
				from[static_cast<size_t>(n)] = c;
				todo.emplace(total + guess(n), n);
			}
	}
	std::vector<PlanPoint> way;
	if (joined && best == goal)
		way.push_back({toX, toZ});
	for (int c = best; c != start && c >= 0; c = from[static_cast<size_t>(c)])
		if (c != best || way.empty() || cellAt(toX, toZ) != c) // the goal's own cell: the goal instead of its middle
			way.push_back(middleOf(c));
	if (cellAt(fromX, fromZ) != start) // out from beside a wall first
		way.push_back(middleOf(start));
	return way;
}
