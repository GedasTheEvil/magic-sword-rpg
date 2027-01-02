#include "map_check.h"
#include "decor_row.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <format>
#include <map>
#include <numbers>
#include <set>
#include <unordered_map>
#include <utility>
#include "calendar.h"
#include "links.h"
#include "movement.h"
#include "monsters.h"
#include "movers.h"
#include "spell_marks.h"
#include "walk_grid.h"
#include "people_row.h"
#include "plot_row.h"
#include "walkers.h"
#include "map_lines.h"
#include "tables.h"

namespace {

using namespace BodyTuning;
using namespace MapCheck;

constexpr float EPS = 0.01f;
constexpr float MOVE_SECONDS = 0.1f; // moveBody's longest update
constexpr int MAX_AIR_UPDATES = 60; // still in the air after 6 s: it lands nowhere
constexpr float BUCKET = 8.f; // metres: the obstacles kept by area
constexpr float NEAR = 8.f; // a move from a place meets the obstacles within this of it
constexpr int DIRECTIONS = 8;

std::string num(float v) { return std::format("{:g}", std::round(v * 10.f) / 10.f); }
std::string at(float x, float z) { return num(x) + "," + num(z); }

// How the body went from one place to the next.
enum class Way : std::uint8_t { Walk, Drop, Jump, Ride };
constexpr std::array<const char*, 4> WAY_NAMES = {"walk", "drop", "jump", "lift ride"};

struct Link {
	int to = 0;
	Way way = Way::Walk;
};

// The body moved `metres` the way yawDeg, walking (or jumping first), until it stands again; false when it does not
// land. `fall`: the longest fall it landed from (a walk's: off an edge).
bool travel(const Ground& ground, Body& body, float yawDeg, float metres, bool jump, float& fall) {
	fall = 0.f;
	MoveInput in;
	in.forward = 1.f;
	in.yawDeg = yawDeg;
	in.jump = jump;
	auto update = [&](float seconds) {
		const MoveEvents e = moveBody(ground, body, in, seconds);
		if (e.landed)
			fall = std::max(fall, *e.landed);
		in.jump = false;
	};
	if (jump)
		update(MOVE_SECONDS);
	const float seconds = metres / WALK_SPEED;
	const auto updates = static_cast<int>(std::ceil(seconds / MOVE_SECONDS - 1e-3f));
	for (int i = 0; i < updates; i++)
		update(std::min(seconds - static_cast<float>(i) * MOVE_SECONDS, MOVE_SECONDS));
	for (int i = 0; i < MAX_AIR_UPDATES && !body.grounded; i++)
		update(MOVE_SECONDS);
	return body.grounded;
}

// The places the body reached, a grid's step apart: a node per grid cell, sector and level (on the floor or on a box),
// the moves between them.
class Reach {
  public:
	// `levels`: places over each other in one sector (indoors: a lift's floor at either end).
	Reach(const std::vector<Obstacle>& obstacles, float grid, bool levels)
		: obstacles(obstacles), grid(grid), levels(levels) {
		for (size_t i = 0; i < obstacles.size(); i++) {
			const Obstacle& o = obstacles[i];
			const float r = std::hypot(o.box.halfX + std::abs(o.box.offX), o.box.halfZ + std::abs(o.box.offZ));
			for (int bx = cell(o.x - r); bx <= cell(o.x + r); bx++)
				for (int bz = cell(o.z - r); bz <= cell(o.z + r); bz++)
					buckets[pack(bx, bz)].push_back(i);
		}
	}

	std::vector<Body> nodes;
	std::vector<std::vector<Link>> out;

	// The obstacles that stand now (plan fire-proving-grounds: a struck spell mark's change); all of them at first.
	void setGone(std::vector<char> gone) { gone_ = std::move(gone); }

	// The obstacles within `radius` of (x, z) (and some farther).
	[[nodiscard]] std::vector<Obstacle> near(float x, float z, float radius = NEAR) const {
		std::vector<size_t> ids;
		for (int bx = cell(x - radius); bx <= cell(x + radius); bx++)
			for (int bz = cell(z - radius); bz <= cell(z + radius); bz++)
				if (const auto it = buckets.find(pack(bx, bz)); it != buckets.end())
					ids.insert(ids.end(), it->second.begin(), it->second.end());
		std::ranges::sort(ids);
		const auto [first, last] = std::ranges::unique(ids);
		ids.erase(first, last);
		std::vector<Obstacle> close;
		close.reserve(ids.size());
		for (const size_t i : ids)
			if (i >= gone_.size() || gone_[i] == 0)
				close.push_back(obstacles[i]);
		return close;
	}

	// The longest fall a walk or a jump lands from, and its ends (plan fall-damage).
	float longestFall = 0.f;
	Body fallFrom, fallTo;

	void noteFall(float fall, const Body& from, const Body& to) {
		if (fall <= longestFall)
			return;
		longestFall = fall;
		fallFrom = from;
		fallTo = to;
	}

	// The node of the body's place, a new one (appended to `fresh`) if it has none.
	int add(const Body& body, const Ground& base, std::vector<int>& fresh) {
		const std::optional<Footing> floor = base.footing(body.x, body.z, body.feet, STEP);
		const bool onBox = floor && body.feet > floor->floor + EPS;
		// Indoors a lift's floor at either end is another place: the floor's height (half metres) tells them apart.
		const int level = levels && floor ? static_cast<int>(std::lround(floor->floor * 2.f)) : 0;
		const std::uint64_t cellKey = pack(
			static_cast<int>(std::lround(body.x / grid)),
			static_cast<int>(std::lround(body.z / grid))
		);
		const std::uint64_t key = (cellKey << 32U) | pack(body.sector + 1, level * 2 + (onBox ? 1 : 0));
		if (const auto it = index.find(key); it != index.end())
			return it->second;
		Body standing = body;
		standing.grounded = true;
		standing.vx = standing.vy = standing.vz = 0.f;
		const int id = static_cast<int>(nodes.size());
		nodes.push_back(standing);
		out.emplace_back();
		index[key] = id;
		fresh.push_back(id);
		return id;
	}

	void link(int from, int to, Way way) {
		if (from == to)
			return;
		std::vector<Link>& links = out[static_cast<size_t>(from)];
		if (std::ranges::find(links, to, &Link::to) == links.end())
			links.push_back({to, way});
	}

	// From the queue's places over `base` (with the obstacles), every place a walk, a drop or a jump reaches; each
	// place once per `expanded` (one per state of the movers).
	void flood(const Ground& base, std::vector<int> queue, std::vector<char>& expanded) {
		for (size_t q = 0; q < queue.size(); q++) {
			const auto u = static_cast<size_t>(queue[q]);
			expanded.resize(nodes.size());
			if (expanded[u] != 0)
				continue;
			expanded[u] = 1;
			expand(u, base, queue);
		}
	}

  private:
	const std::vector<Obstacle>& obstacles;
	std::vector<char> gone_; // by obstacle
	float grid;
	bool levels;
	std::unordered_map<std::uint64_t, std::vector<size_t>> buckets;
	std::unordered_map<std::uint64_t, int> index;

	static int cell(float v) { return static_cast<int>(std::floor(v / BUCKET)); }
	static std::uint64_t pack(int a, int b) {
		return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(a) & 0xffffU) << 16U) |
			   (static_cast<std::uint32_t>(b) & 0xffffU);
	}

	void expand(size_t u, const Ground& base, std::vector<int>& fresh) {
		const Body from = nodes[u];
		const std::vector<Obstacle> close = near(from.x, from.z);
		const ObstacleGround ground(base, close);
		const std::optional<Footing> here = ground.footing(from.x, from.z, from.feet, STEP);
		if (!here || std::abs(here->floor - from.feet) > EPS)
			return; // not a place in this state of the movers
		const int id = static_cast<int>(u);
		for (int d = 0; d < DIRECTIONS; d++) {
			const float yaw = 360.f * static_cast<float>(d) / DIRECTIONS;
			const float metres = grid * (d % 2 == 1 ? std::numbers::sqrt2_v<float> : 1.f);
			Body walk = from;
			float fall = 0.f;
			const bool landed = travel(ground, walk, yaw, metres, false, fall);
			if (landed)
				link(id, add(walk, base, fresh), fall > 0.f ? Way::Drop : Way::Walk);
			if (landed)
				noteFall(fall, from, walk);
			const bool stopped = !landed || std::hypot(walk.x - from.x, walk.z - from.z) < metres / 2.f;
			if (!stopped && fall == 0.f)
				continue;
			Body jump = from;
			if (travel(ground, jump, yaw, 0.f, true, fall)) {
				link(id, add(jump, base, fresh), Way::Jump);
				noteFall(fall, from, jump);
			}
		}
	}
};

// Whether the body can use the spot, turned to it (doorInReach's rules).
bool usable(const DoorSpot& spot, const Body& body) {
	const float dx = spot.b.x - spot.a.x, dz = spot.b.z - spot.a.z;
	const float len2 = dx * dx + dz * dz;
	const float t = len2 > 0.f ? std::clamp(((body.x - spot.a.x) * dx + (body.z - spot.a.z) * dz) / len2, 0.f, 1.f)
							   : 0.f;
	const float lx = spot.a.x + t * dx - body.x, lz = spot.a.z + t * dz - body.z;
	const float yaw = std::atan2(-lx, -lz) * 180.f / std::numbers::pi_v<float>;
	return doorInReach({spot}, body, yaw) == 0;
}

std::vector<int> usersOf(const Reach& reach, const DoorSpot& spot) {
	std::vector<int> users;
	for (size_t i = 0; i < reach.nodes.size(); i++)
		if (usable(spot, reach.nodes[i]))
			users.push_back(static_cast<int>(i));
	return users;
}

// Every node that can get to one of `targets`.
std::vector<char> reachingBack(const Reach& reach, const std::vector<int>& targets) {
	std::vector<std::vector<int>> in(reach.nodes.size());
	for (size_t u = 0; u < reach.out.size(); u++)
		for (const Link& l : reach.out[u])
			in[static_cast<size_t>(l.to)].push_back(static_cast<int>(u));
	std::vector<char> back(reach.nodes.size());
	std::vector<int> queue;
	for (const int t : targets)
		if (back[static_cast<size_t>(t)] == 0) {
			back[static_cast<size_t>(t)] = 1;
			queue.push_back(t);
		}
	for (size_t q = 0; q < queue.size(); q++)
		for (const int u : in[static_cast<size_t>(queue[q])])
			if (back[static_cast<size_t>(u)] == 0) {
				back[static_cast<size_t>(u)] = 1;
				queue.push_back(u);
			}
	return back;
}

std::string placeText(const Body& b) { return at(b.x, b.z) + " (height " + num(b.feet) + ")"; }

// The places with no way back to a way out: once per area of them, where the way into it starts (or the arrival in
// it).
void reportTraps(
	const Reach& reach,
	const std::vector<int>& seeds,
	const std::vector<std::string>& seedNames,
	const std::vector<int>& ways,
	MapErrors& errors
) {
	const std::vector<char> leaves = reachingBack(reach, ways);
	std::vector<char> reported(reach.nodes.size());
	auto markArea = [&](int start) {
		// The trapped places joined either way to `start`.
		std::vector<std::vector<int>> in(reach.nodes.size());
		for (size_t u = 0; u < reach.out.size(); u++)
			for (const Link& l : reach.out[u])
				in[static_cast<size_t>(l.to)].push_back(static_cast<int>(u));
		std::vector<int> queue{start};
		reported[static_cast<size_t>(start)] = 1;
		for (size_t q = 0; q < queue.size(); q++) {
			const auto u = static_cast<size_t>(queue[q]);
			auto visit = [&](int v) {
				if (leaves[static_cast<size_t>(v)] == 0 && reported[static_cast<size_t>(v)] == 0) {
					reported[static_cast<size_t>(v)] = 1;
					queue.push_back(v);
				}
			};
			for (const Link& l : reach.out[u])
				visit(l.to);
			for (const int v : in[u])
				visit(v);
		}
	};
	for (size_t s = 0; s < seeds.size(); s++) {
		const auto n = static_cast<size_t>(seeds[s]);
		if (leaves[n] != 0 || reported[n] != 0)
			continue;
		errors.addFile(seedNames[s] + " at " + placeText(reach.nodes[n]) + " has no way out (no exit in reach)");
		markArea(seeds[s]);
	}
	for (size_t u = 0; u < reach.out.size(); u++) {
		if (leaves[u] == 0)
			continue;
		for (const Link& l : reach.out[u]) {
			const auto v = static_cast<size_t>(l.to);
			if (leaves[v] != 0 || reported[v] != 0)
				continue;
			errors.addFile(
				std::string("a one-way ") + WAY_NAMES[static_cast<size_t>(l.way)] + " from " +
				placeText(reach.nodes[u]) + " to " + placeText(reach.nodes[v]) + ": no way back from there to an exit"
			);
			markArea(l.to);
		}
	}
}

// The places only a jump reaches, and the lights: notes and warnings.
void reportReach(const CheckedMap& map, const Reach& reach, const std::vector<int>& seeds, MapReport& report) {
	const std::string file = map.dir + (map.region ? "/region.map" : "/indoor.map");
	std::vector<int> jumps(reach.nodes.size(), INT_MAX);
	std::deque<int> queue;
	for (const int s : seeds) {
		jumps[static_cast<size_t>(s)] = 0;
		queue.push_back(s);
	}
	while (!queue.empty()) {
		const auto u = static_cast<size_t>(queue.front());
		queue.pop_front();
		for (const Link& l : reach.out[u]) {
			const int cost = jumps[u] + (l.way == Way::Jump ? 1 : 0);
			auto& to = jumps[static_cast<size_t>(l.to)];
			if (cost >= to)
				continue;
			to = cost;
			if (l.way == Way::Jump)
				queue.push_back(l.to);
			else
				queue.push_front(l.to);
		}
	}
	int byJump = 0;
	std::string example;
	for (size_t u = 0; u < reach.nodes.size(); u++) {
		if (jumps[u] == 0 || jumps[u] == INT_MAX)
			continue;
		byJump++;
		if (!example.empty())
			continue;
		for (size_t f = 0; f < reach.out.size() && example.empty(); f++)
			for (const Link& l : reach.out[f])
				if (static_cast<size_t>(l.to) == u && l.way == Way::Jump && jumps[f] == 0)
					example = " (the first: a jump from " + placeText(reach.nodes[f]) + " to " +
							  placeText(reach.nodes[u]) + ")";
	}
	report.notes.push_back(file + ": " + std::to_string(reach.nodes.size()) + " places reached");
	if (reach.longestFall >= BodyTuning::FALL_DAMAGE_FROM) // plan fall-damage: falls that hurt
		report.notes.push_back(
			std::format(
				"{}: the longest fall is {:.1f} m, from {} to {}",
				file,
				reach.longestFall,
				placeText(reach.fallFrom),
				placeText(reach.fallTo)
			)
		);
	if (byJump > 0)
		report.notes.push_back(file + ": " + std::to_string(byJump) + " places only by a jump" + example);

	int most = 0;
	const Body* where = nullptr;
	for (const Body& b : reach.nodes) {
		int count = 0;
		for (const LightSpot& l : map.lights) {
			const float dx = l.x - b.x, dy = l.y - b.eye(), dz = l.z - b.z;
			if (dx * dx + dy * dy + dz * dz < l.radius * l.radius)
				count++;
		}
		if (count > most) {
			most = count;
			where = &b;
		}
	}
	if (where != nullptr && most > map.maxLights)
		report.warnings.push_back(
			file + ": warning: " + std::to_string(most) + " lights reach " + placeText(*where) +
			", the game draws the " + std::to_string(map.maxLights) + " nearest"
		);
}

// A seed: the body on walkable ground near the arrival (an error when there is none near enough). -1: none.
int arrive(
	Reach& reach,
	const Ground& base,
	const Region* region,
	float x,
	float z,
	float feet,
	std::vector<int>& fresh,
	std::string& problem
) {
	const std::vector<Obstacle> close = reach.near(x, z, Links::SEARCH_RADIUS + NEAR);
	const ObstacleGround ground(base, close);
	const std::optional<Body> body = standNear(ground, region, x, z, feet);
	if (!body) {
		problem = "has no walkable ground within " + num(Links::SEARCH_RADIUS) + " m";
		return -1;
	}
	if (const float moved = std::hypot(body->x - x, body->z - z); moved > ARRIVAL_SLACK)
		problem = "is on unwalkable ground: the nearest walkable is " + num(moved) + " m away, at " +
				  at(body->x, body->z);
	return reach.add(*body, base, fresh);
}

// The map's region or indoor map; null when it is the other kind (or none).
const Region* regionIn(const CheckedMap* map) {
	return map != nullptr && map->region.has_value() ? &map->region.value() : nullptr;
}
const IndoorMap* indoorIn(const CheckedMap* map) {
	return map != nullptr && map->indoor.has_value() ? &map->indoor.value() : nullptr;
}

// --- Regions ---

void checkRegionLinks(const Region& region, const std::string& name, const FindMap& find, MapErrors& errors) {
	for (size_t s = 0; s < region.text.edges.size(); s++) {
		const RegionEdge& edge = region.text.edges[s];
		if (edge.region.empty())
			continue;
		const char* side = SIDE_NAMES[s];
		const Region* other = regionIn(find(edge.region));
		if (other == nullptr) {
			errors.add(
				edge.line,
				std::string("the ") + side + " edge leads to " + edge.region + ", which is no region"
			);
			continue;
		}
		const size_t back = (s + 2) % 4; // the opposite side
		if (other->text.edges[back].region != name)
			errors.add(
				edge.line,
				std::string("the ") + side + " edge leads to " + edge.region + ", whose " + SIDE_NAMES[back] +
					" edge does not lead back here"
			);
	}
	for (const RegionDoor& d : region.text.doors) {
		if (d.map.empty())
			continue;
		const IndoorMap* other = indoorIn(find(d.map));
		if (other == nullptr)
			errors.add(d.line, "the door leads to " + d.map + ", which is no indoor map");
		else if (other->entrance(d.entrance) == nullptr)
			errors.add(d.line, "the door leads to " + d.map + ", which has no entrance " + d.entrance);
		else if (std::ranges::none_of(other->doors, [&](const IndoorDoor& e) {
					 return e.exit && e.map == name && (e.entrance.empty() || e.entrance == d.entrance);
				 }))
			errors.add(d.line, "the door leads to " + d.map + ", which has no exit back here");
	}
}

// plan dungeon-chests: a place the party reaches from which it opens the chest standing at height y.
void checkChestReach(const Reach& reach, const PlacedChest& c, float y, MapErrors& errors) {
	constexpr float STEP_APART = 1.5f;
	if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
			return std::hypot(b.x - c.x, b.z - c.z) <= CHEST_REACH && std::abs(b.feet - y) <= STEP_APART;
		}))
		errors.add(c.line, "chest " + c.id + " at " + at(c.x, c.z) + " is out of reach");
}

// A practising archer's line of flight (plan archer-practice): over the ground, past every box but the target's.
void checkFlight(
	const Region& region,
	const std::vector<Obstacle>& obstacles,
	const PlacedWalker& w,
	const std::pair<float, float>& target,
	MapErrors& errors
) {
	const auto [tx, tz] = target;
	const float y = region.heightAt(w.x, w.z) + WalkerTuning::FACE_HEIGHT;
	const float ty = region.heightAt(tx, tz) + WalkerTuning::FACE_HEIGHT;
	const float d = std::max(std::hypot(tx - w.x, ty - y, tz - w.z), 0.01f);
	bool clear = MonsterGround(region).clear(w.x, y, w.z, tx, ty, tz);
	for (const Obstacle& o : obstacles) {
		if (std::hypot(o.x - tx, o.z - tz) < 0.5f)
			continue;
		const std::optional<float> hit = o.rayHit(w.x, y, w.z, (tx - w.x) / d, (ty - y) / d, (tz - w.z) / d);
		clear = clear && (!hit || *hit > d);
	}
	if (!clear)
		errors.add(w.line, "walker " + w.id + "'s practice: something stands in the line of flight to " + at(tx, tz));
}

// The creatures and the walls (plan creatures-fences), on the walk grid they go by in the game: a walker's way from
// each point of its path to the next with no gap in what stands between, a creature placed in a wall.
void checkCreatures(const Region& region, const std::vector<Obstacle>& obstacles, MapErrors& errors) {
	if (region.text.walkers.empty() && region.text.monsters.empty())
		return;
	const WalkGrid grid(region, obstacles);
	for (const PlacedWalker& w : region.text.walkers) {
		PlanPoint from{w.x, w.z};
		for (const auto& [x, z] : w.path) {
			const PlanPoint to{x, z};
			if (!grid.straight(from.x, from.z, to.x, to.z) &&
				!WalkGrid::reaches(grid.path(from.x, from.z, to.x, to.z), to)) {
				const PlanPoint shut = grid.shutAt(from.x, from.z, to.x, to.z).value_or(to);
				errors.add(
					w.line,
					"walker " + w.id + "'s way from " + at(from.x, from.z) + " to " + at(to.x, to.z) + " is shut at " +
						at(shut.x, shut.z) + ", with no gap to go round by"
				);
			}
			from = to;
		}
		if (grid.inWall(w.x, w.z))
			errors.add(w.line, "walker " + w.id + " at " + at(w.x, w.z) + " stands in a wall");
	}
	for (const PlacedWalker& w : region.text.walkers) // plan archer-practice
		if (w.practice)
			checkFlight(region, obstacles, w, *w.practice, errors);
	for (const PlacedMonster& m : region.text.monsters)
		if (grid.inWall(m.x, m.z))
			errors.add(m.line, "monster " + m.id + " at " + at(m.x, m.z) + " stands in a wall");
}

// Plan region-borders: past the walk limit is scenery (decor, a river's sound), nothing the party deals with.
void checkWalkLimit(const Region& region, MapErrors& errors) {
	const WalkLimit limit = region.walkLimit();
	const auto check = [&](float x, float z, int line, const std::string& what) {
		if (!limit.contains(x, z))
			errors.add(
				line,
				what + " at " + at(x, z) + " is past the walk limit, " + std::to_string(static_cast<int>(WALK_INSET)) +
					" m inside the region's edge"
			);
	};
	const RegionText& text = region.text;
	if (text.start)
		check(text.start->x, text.start->z, text.start->line, "the start");
	for (const RegionDoor& d : text.doors)
		check(d.x, d.z, d.line, "the door");
	for (const PlacedChest& c : text.chests)
		check(c.x, c.z, c.line, "chest " + c.id);
	for (const LyingItem& i : text.items)
		check(i.x, i.z, i.line, "item " + i.item);
	for (const PlacedMonster& m : text.monsters)
		check(m.x, m.z, m.line, "monster " + m.id);
	for (const PlacedWalker& w : text.walkers) {
		check(w.x, w.z, w.line, "walker " + w.id);
		for (const auto& [x, z] : w.path)
			check(x, z, w.line, "walker " + w.id + "'s point");
	}
	for (const PlacedFruitTree& t : text.fruitTrees)
		check(t.x, t.z, t.line, "fruit_tree " + t.key);
	for (const PlacedForage& f : text.forage)
		for (const auto& [x, z] : forageSpread(f))
			check(x, z, f.line, "forage " + f.item);
}

MapReport checkRegionMap(const CheckedMap& map, const Region& region, const FindMap& find) {
	MapReport report;
	const std::string name = mapName(map.dir);
	MapErrors errors(map.dir + "/region.map");
	checkRegionLinks(region, name, find, errors);
	checkWalkLimit(region, errors);

	const OutdoorGround base(region);
	Reach reach(map.obstacles, OUTDOOR_GRID, false);
	std::vector<int> seeds, ways, fresh;
	std::vector<std::string> seedNames;
	auto seed = [&](float x, float z, int line, const std::string& what) {
		std::string problem;
		const int n = arrive(reach, base, &region, x, z, region.heightAt(x, z), fresh, problem);
		if (!problem.empty())
			errors.add(line, what + " at " + at(x, z) + " " + problem);
		if (n >= 0) {
			seeds.push_back(n);
			seedNames.push_back(what);
		}
		return n;
	};
	if (region.text.start) {
		const RegionStart& s = *region.text.start;
		if (const int n = seed(s.x, s.z, s.line, "the start"); n >= 0)
			ways.push_back(n);
	}
	for (const RegionDoor& d : region.text.doors) {
		if (d.map.empty())
			continue;
		Trip trip;
		trip.fromMap = d.map;
		trip.fromEntrance = d.entrance;
		std::string error;
		if (const std::optional<ArrivalSpot> spot = arrivalIn(region, trip, error))
			seed(spot->x, spot->z, d.line, "the arrival out of the door");
	}
	for (size_t s = 0; s < region.text.edges.size(); s++) {
		const RegionEdge& edge = region.text.edges[s];
		if (edge.region.empty())
			continue;
		const auto side = static_cast<Side>(s);
		const bool northSouth = side == Side::North || side == Side::South;
		const WalkLimit limit = region.walkLimit();
		const float from = (northSouth ? limit.west : limit.north) + Links::EDGE_INSET;
		const float length = (northSouth ? limit.east : limit.south) - Links::EDGE_INSET - from;
		int bad = 0, tried = 0;
		std::string first;
		const auto samples = static_cast<int>(length / EDGE_SAMPLE) + 1;
		for (int k = 0; k < samples; k++) {
			Trip trip;
			trip.side = side;
			trip.along = from + static_cast<float>(k) * EDGE_SAMPLE;
			std::string error;
			const std::optional<ArrivalSpot> spot = arrivalIn(region, trip, error);
			if (!spot)
				continue; // an edge's arrival always has a spot
			std::string problem;
			const int n = arrive(reach, base, &region, spot->x, spot->z, spot->feet, fresh, problem);
			tried++;
			if (n >= 0) {
				seeds.push_back(n);
				seedNames.push_back(std::string("the arrival at the ") + SIDE_NAMES[s] + " edge");
			}
			if (problem.empty())
				continue;
			if (bad == 0)
				first = at(spot->x, spot->z) + " " + problem;
			bad++;
		}
		if (bad > 0)
			errors.add(
				edge.line,
				std::to_string(bad) + " of " + std::to_string(tried) + " arrivals along the " + SIDE_NAMES[s] +
					" edge are on unwalkable ground (the first at " + first + ")"
			);
	}
	std::vector<char> expanded;
	reach.flood(base, seeds, expanded);

	for (size_t u = 0; u < reach.nodes.size(); u++)
		if (edgeAt(region, reach.nodes[u].x, reach.nodes[u].z))
			ways.push_back(static_cast<int>(u));
	const std::vector<DoorSpot> spots = doorSpots(region);
	for (size_t d = 0; d < spots.size(); d++) {
		const RegionDoor& door = region.text.doors[d];
		const std::vector<int> users = usersOf(reach, spots[d]);
		if (users.empty())
			errors.add(door.line, "the door at " + at(door.x, door.z) + " is out of reach");
		if (!door.map.empty())
			ways.insert(ways.end(), users.begin(), users.end());
	}
	for (const PlacedMonster& m : region.text.monsters)
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
				return std::hypot(b.x - m.x, b.z - m.z) <= SPAWN_REACH;
			}))
			errors.add(m.line, "monster " + m.id + " at " + at(m.x, m.z) + " is out of reach");
	// A walker's place and its path's points (plan village-walkers): where the party walks, so it can talk to them.
	for (const PlacedWalker& w : region.text.walkers) {
		std::vector<std::pair<float, float>> points = {{w.x, w.z}};
		points.insert(points.end(), w.path.begin(), w.path.end());
		for (const auto& [x, z] : points)
			if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
					return std::hypot(b.x - x, b.z - z) <= SPAWN_REACH;
				}))
				errors.add(w.line, "walker " + w.id + "'s point " + at(x, z) + " is out of reach");
	}
	checkCreatures(region, map.obstacles, errors);
	// A forage spot (plan foraging): within the party's reach of where it walks, so it can be picked.
	for (const PlacedForage& f : region.text.forage)
		for (const auto& [x, z] : forageSpread(f))
			if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
					return std::hypot(b.x - x, b.z - z) <= FORAGE_REACH;
				}))
				errors.add(f.line, "forage " + f.item + " at " + at(x, z) + " is out of reach");
	for (const PlacedFruitTree& t : region.text.fruitTrees) { // plan map-items: from its trunk's edge
		const DecorRow* row = map.tables != nullptr ? map.tables->decorRow(t.decor) : nullptr;
		const float from = FORAGE_REACH + (row != nullptr ? trunkRadius(*row) : 0.f);
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) { return std::hypot(b.x - t.x, b.z - t.z) <= from; }))
			errors.add(t.line, "fruit_tree " + t.key + " at " + at(t.x, t.z) + " is out of reach");
	}
	for (const LyingItem& i : region.text.items)
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
				return std::hypot(b.x - i.x, b.z - i.z) <= FORAGE_REACH;
			}))
			errors.add(i.line, "item " + i.item + " at " + at(i.x, i.z) + " is out of reach");
	for (const PlacedChest& c : region.text.chests)
		checkChestReach(reach, c, region.heightAt(c.x, c.z), errors);
	if (ways.empty())
		ways = seeds; // a region with no way out at all: its arrivals are where it is left
	reportTraps(reach, seeds, seedNames, ways, errors);
	report.errors = errors.all();
	reportReach(map, reach, seeds, report);
	return report;
}

// --- Indoor maps ---

void checkIndoorLinks(const IndoorMap& indoor, const std::string& name, const FindMap& find, MapErrors& errors) {
	for (const IndoorDoor& d : indoor.doors) {
		if (d.map.empty())
			continue;
		const CheckedMap* found = find(d.map);
		if (d.exit) {
			const Region* region = regionIn(found);
			const std::optional<Trip> trip = tripThrough(d, name);
			std::string error;
			if (region == nullptr)
				errors.add(d.line, "the exit leads to " + d.map + ", which is no region");
			else if (trip && !arrivalIn(*region, *trip, error))
				errors.add(d.line, "the exit leads nowhere: " + error);
			continue;
		}
		const IndoorMap* other = indoorIn(found);
		if (other == nullptr)
			errors.add(d.line, "the door leads to " + d.map + ", which is no indoor map");
		else if (other->entrance(d.entrance) == nullptr)
			errors.add(d.line, "the door leads to " + d.map + ", which has no entrance " + d.entrance);
		else if (std::ranges::none_of(other->doors, [&](const IndoorDoor& e) { return !e.exit && e.map == name; }))
			errors.add(d.line, "the door leads to " + d.map + ", which has no door back here");
	}
}

// The movers set: each one free or at FROM.
struct MoverStates {
	std::vector<char> free;
	// The map with the movers where this pass tries them: the closed ones at FROM, a free door open (its higher end),
	// a free lift at FROM or TO by `lifts` (bit k: the k-th free floor mover at TO).
	[[nodiscard]] IndoorMap apply(const IndoorMap& map, unsigned lifts) const {
		IndoorMap moved = map;
		int k = 0;
		for (size_t i = 0; i < map.movers.size(); i++) {
			const IndoorMover& m = map.movers[i];
			float h = m.from;
			if (free[i] != 0) {
				if (m.part == MoverPart::Ceiling)
					h = std::max(m.from, m.to);
				else {
					if (k < MAX_LIFTS && ((lifts >> static_cast<unsigned>(k)) & 1U) != 0U)
						h = m.to;
					k++;
				}
			}
			Sector& s = moved.sectors[static_cast<size_t>(map.sectorIndex(m.sector))];
			(m.part == MoverPart::Floor ? s.floor : s.ceiling).height = h;
		}
		return moved;
	}
	[[nodiscard]] int freeLifts(const IndoorMap& map) const {
		int n = 0;
		for (size_t i = 0; i < map.movers.size(); i++)
			if (free[i] != 0 && map.movers[i].part == MoverPart::Floor)
				n++;
		return std::min(n, MAX_LIFTS);
	}
};

std::string keyOf(const IndoorMap& map) {
	std::string key;
	for (const IndoorMover& m : map.movers) {
		const Sector& s = *map.sector(m.sector);
		key += num(m.part == MoverPart::Floor ? s.floor.height : s.ceiling.height) + " ";
	}
	return key;
}

// The spell marks (plan fire-proving-grounds): what they block after the map's own obstacles, struck as soon as a place
// reached has one in line: the party has the spell (each mark's scroll is sold, checkIndoor).
struct CheckedMarks {
	SpellMarks all;
	std::vector<Obstacle> obstacles;

	CheckedMarks(const CheckedMap& map, const IndoorMap& indoor)
		: all(map.tables != nullptr ? SpellMarks(indoor, *map.tables) : SpellMarks()), obstacles(map.obstacles),
		  still(map.obstacles.size()) {
		for (const SpellMarks::Mark& m : all.all()) {
			obstacles.insert(obstacles.end(), m.before.begin(), m.before.end());
			obstacles.insert(obstacles.end(), m.after.begin(), m.after.end());
		}
	}
	// By obstacle: not there as the marks stand.
	[[nodiscard]] std::vector<char> gone() const {
		std::vector<char> out(still);
		for (const SpellMarks::Mark& m : all.all()) {
			out.insert(out.end(), m.before.size(), m.struck ? 1 : 0);
			out.insert(out.end(), m.after.size(), m.struck ? 0 : 1);
		}
		return out;
	}
	[[nodiscard]] std::string key() const {
		std::string out;
		for (const SpellMarks::Mark& m : all.all())
			out += m.struck ? '1' : '0';
		return out;
	}
	// Strikes the marks in line of a place reached; whether any was.
	bool strike(const std::vector<Body>& places, const IndoorMap& moved) {
		const MonsterGround ground(moved);
		bool any = false;
		for (size_t i = 0; i < all.all().size(); i++) {
			const SpellMarks::Mark& m = all.all()[i];
			if (!m.struck && std::ranges::any_of(places, [&](const Body& b) {
					return std::hypot(b.x - m.x, b.z - m.z) <= MARK_REACH &&
						   ground.openLine(b.x, b.eye(), b.z, m.x, m.y, m.z);
				}))
				any = all.strike(i) || any;
		}
		return any;
	}
	void report(MapErrors& errors, std::vector<std::string>& notes, const std::string& dir) const {
		std::set<std::string> spells;
		for (const SpellMarks::Mark& m : all.all()) {
			spells.insert(m.line->spell);
			if (!m.struck)
				errors.add(m.line->line, "mark " + m.line->id + " is out of reach: no place reached has it in line");
		}
		for (const std::string& spell : spells)
			notes.push_back(dir + "/indoor.map: the way through needs the spell " + spell);
	}

  private:
	size_t still;
};

// The bodies on a free lift's floor carried to where it stands in `moved` (and back).
void ride(Reach& reach, const IndoorMap& moved, const Ground& base, std::vector<int>& fresh) {
	for (const IndoorMover& m : moved.movers) {
		if (m.part != MoverPart::Floor)
			continue;
		const int index = moved.sectorIndex(m.sector);
		const Sector& s = moved.sectors[static_cast<size_t>(index)];
		const size_t count = reach.nodes.size();
		for (size_t u = 0; u < count; u++) {
			Body b = reach.nodes[u];
			if (b.sector != index)
				continue;
			const float floor = s.floorAt(b.x, b.z);
			if (std::abs(floor - b.feet) <= EPS)
				continue;
			const std::optional<Footing> f = base.footing(b.x, b.z, floor, STEP);
			if (!f || f->sector != index || std::abs(f->floor - floor) > EPS)
				continue;
			b.feet = floor;
			const int v = reach.add(b, base, fresh);
			reach.link(static_cast<int>(u), v, Way::Ride);
			reach.link(v, static_cast<int>(u), Way::Ride);
		}
	}
}

MapReport checkIndoorMap(const CheckedMap& map, const IndoorMap& indoor, const FindMap& find) {
	MapReport report;
	const std::string name = mapName(map.dir);
	MapErrors errors(map.dir + "/indoor.map");
	checkIndoorLinks(indoor, name, find, errors);

	CheckedMarks marks(map, indoor);
	Reach reach(marks.obstacles, INDOOR_GRID, true);
	reach.setGone(marks.gone());
	MoverStates states{std::vector<char>(indoor.movers.size())};
	std::vector<int> seeds, fresh;
	std::vector<std::string> seedNames;
	{
		const IndoorMap closed = states.apply(indoor, 0);
		const IndoorGround base(closed);
		for (const Entrance& e : indoor.entrances) {
			std::string problem;
			const int n = arrive(reach, base, nullptr, e.x, e.z, e.y, fresh, problem);
			if (!problem.empty())
				errors.add(e.line, "entrance " + e.id + " at " + at(e.x, e.z) + " " + problem);
			if (n >= 0) {
				seeds.push_back(n);
				seedNames.push_back("entrance " + e.id);
			}
		}
	}
	std::vector<std::vector<DoorSpot>> faces;
	faces.reserve(indoor.movers.size());
	for (size_t i = 0; i < indoor.movers.size(); i++)
		faces.push_back(moverFaces(indoor, i));
	std::vector<DoorSpot> switchSpots;
	switchSpots.reserve(indoor.switches.size());
	for (const IndoorSwitch& sw : indoor.switches)
		switchSpots.push_back(wallSpot(*indoor.sector(sw.sector), static_cast<size_t>(sw.edge)));
	auto anyUser = [&](const DoorSpot& spot) {
		return std::ranges::any_of(reach.nodes, [&](const Body& b) { return usable(spot, b); });
	};

	std::map<std::string, std::vector<char>> expanded; // by the movers' heights
	for (bool more = true; more;) {
		const unsigned combos = 1U << static_cast<unsigned>(states.freeLifts(indoor));
		for (unsigned lifts = 0; lifts < combos; lifts++) {
			const IndoorMap moved = states.apply(indoor, lifts);
			const IndoorGround base(moved);
			ride(reach, moved, base, fresh);
			std::vector<int> all(reach.nodes.size());
			for (size_t i = 0; i < all.size(); i++)
				all[i] = static_cast<int>(i);
			reach.flood(base, all, expanded[keyOf(moved) + marks.key()]);
		}
		more = false;
		for (size_t i = 0; i < indoor.movers.size(); i++) {
			if (states.free[i] != 0)
				continue;
			const IndoorMover& m = indoor.movers[i];
			const int index = indoor.sectorIndex(m.sector);
			const bool standsIn = std::ranges::any_of(reach.nodes, [&](const Body& b) { return b.sector == index; });
			const bool used = m.trigger == MoverTrigger::Use && std::ranges::any_of(faces[i], anyUser);
			if ((m.trigger != MoverTrigger::Switch && standsIn) || used) {
				states.free[i] = 1;
				more = true;
			}
		}
		for (size_t s = 0; s < indoor.switches.size(); s++) {
			if (!anyUser(switchSpots[s]))
				continue;
			for (size_t i = 0; i < indoor.movers.size(); i++)
				if (states.free[i] == 0 && std::ranges::contains(indoor.switches[s].moves, indoor.movers[i].sector)) {
					states.free[i] = 1;
					more = true;
				}
		}
		if (marks.strike(reach.nodes, states.apply(indoor, 0))) {
			reach.setGone(marks.gone());
			more = true;
		}
		for (const std::string& door : marks.all.open())
			for (size_t i = 0; i < indoor.movers.size(); i++)
				if (states.free[i] == 0 && indoor.movers[i].sector == door) {
					states.free[i] = 1;
					more = true;
				}
	}
	marks.report(errors, report.notes, map.dir);

	std::vector<int> ways;
	const std::vector<DoorSpot> doors = doorSpots(indoor);
	for (size_t d = 0; d < doors.size(); d++) {
		const IndoorDoor& door = indoor.doors[d];
		const std::vector<int> users = usersOf(reach, doors[d]);
		if (users.empty())
			errors.add(door.line, std::string(door.exit ? "the exit" : "the door") + " is out of reach");
		if (!door.map.empty())
			ways.insert(ways.end(), users.begin(), users.end());
	}
	for (size_t s = 0; s < indoor.switches.size(); s++)
		if (!anyUser(switchSpots[s]))
			errors.add(indoor.switches[s].line, "the switch is out of reach");
	for (size_t i = 0; i < indoor.movers.size(); i++)
		if (states.free[i] == 0)
			errors.add(indoor.movers[i].line, "the mover's trigger is out of reach: it never moves");
	// Its monsters (plan bat-cave): where the party walks, on their floor (not a gallery's over them).
	for (const PlacedMonster& m : indoor.monsters)
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
				return std::hypot(b.x - m.x, b.z - m.z) <= SPAWN_REACH && std::abs(b.feet - m.y) <= SPAWN_REACH;
			}))
			errors.add(m.line, "monster " + m.id + " at " + at(m.x, m.z) + " is out of reach");
	for (const PlacedChest& c : indoor.chests)
		checkChestReach(reach, c, c.y, errors);
	for (const LyingItem& i : indoor.items)
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) {
				return std::hypot(b.x - i.x, b.z - i.z) <= FORAGE_REACH && std::abs(b.feet - i.y) <= SPAWN_REACH;
			}))
			errors.add(i.line, "item " + i.item + " at " + at(i.x, i.z) + " is out of reach");
	if (ways.empty())
		ways = seeds; // a map with no way out at all (a test's): its entrances are where it is left
	reportTraps(reach, seeds, seedNames, ways, errors);
	report.errors = errors.all();
	reportReach(map, reach, seeds, report);
	std::string unreached;
	for (size_t i = 0; i < indoor.sectors.size(); i++)
		if (std::ranges::none_of(reach.nodes, [&](const Body& b) { return b.sector == static_cast<int>(i); }))
			unreached += " " + indoor.sectors[i].id;
	if (!unreached.empty())
		report.notes.push_back(map.dir + "/indoor.map: sectors never stood in:" + unreached);
	return report;
}

// plan traps-secret-doors: nothing a party must get to lies behind a secret door (a chest may): the map checked once
// more with those shut for good; what is wrong only then lies behind one.
void checkBehindSecrets(const CheckedMap& map, const IndoorMap& indoor, const FindMap& find, MapReport& report) {
	if (std::ranges::none_of(indoor.movers, [](const IndoorMover& m) { return m.secret.has_value(); }))
		return;
	IndoorMap shut = indoor;
	for (const IndoorMover& m : indoor.movers)
		if (m.secret)
			shut.sectors[static_cast<size_t>(indoor.sectorIndex(m.sector))].ceiling.height = m.from;
	std::erase_if(shut.movers, [](const IndoorMover& m) { return m.secret.has_value(); });
	shut.chests.clear();
	for (const std::string& error : checkIndoorMap(map, shut, find).errors)
		if (!std::ranges::contains(report.errors, error))
			report.errors.push_back(error + " but through a secret door: nothing a quest needs may lie there");
}

// The header (plan map-common), the same for both kinds: the map its `wake` names (its own or inherited) is there and
// has a start; a region that is someone's says its tax (plan lesson-prices). Its faction: checked as it loads
// (checkFaction, tables.h); its music: checkMusic; its ambience: checkAmbience.
void checkHeader(const CheckedMap& map, const FindMap& find, MapReport& report) {
	const IndoorMap* indoor = indoorIn(&map);
	const Region* region = regionIn(&map);
	if (indoor == nullptr && region == nullptr)
		return;
	const MapHeader& header = indoor != nullptr ? indoor->header : region->text.header;
	MapErrors errors(map.dir + (indoor != nullptr ? "/indoor.map" : "/region.map"));
	if (region != nullptr && !header.faction.value.empty() && header.tax.line == 0)
		report.errors.push_back(
			map.dir + "/region.map:" + std::to_string(header.faction.line) +
			": a region with a faction needs its `tax N` line (percent on every lesson's price)"
		);
	const std::string& wake = header.wake.value;
	if (wake.empty())
		return; // it wakes at this map's own start, which the arrivals' checks cover
	const auto add = [&](const std::string& message) { // an inherited wake has no line here
		if (header.wake.line == 0)
			errors.addFile(message + " (from the region its exit leads to)");
		else
			errors.add(header.wake.line, message);
	};
	const CheckedMap* found = find(wake);
	std::string error;
	if (found == nullptr)
		add("the party wakes in " + wake + ", which is no map");
	else {
		const Trip trip{.map = wake};
		const Region* there = regionIn(found);
		const IndoorMap* inside = indoorIn(found);
		const bool arrives = there != nullptr ? arrivalIn(*there, trip, error).has_value()
											  : inside != nullptr && arrivalIn(*inside, trip, error).has_value();
		if (!arrives)
			add("the party wakes nowhere: " + error);
	}
	report.errors.insert(report.errors.end(), errors.all().begin(), errors.all().end());
}

} // namespace

MapReport checkMap(const CheckedMap& map, const FindMap& find) {
	MapReport report;
	if (const Region* region = regionIn(&map))
		report = checkRegionMap(map, *region, find);
	else if (const IndoorMap* indoor = indoorIn(&map)) {
		report = checkIndoorMap(map, *indoor, find);
		checkBehindSecrets(map, *indoor, find, report);
	} else
		return report;
	checkHeader(map, find, report);
	return report;
}

namespace {

// Whether the party can have the building built on a plot of the region (plan fort-buildings).
bool onPlots(const Region& region, const Tables& tables, const std::string& building) {
	return !region.text.plots.empty() && tables.plotBuilding(building) != nullptr;
}

} // namespace

void checkCoaches(const CheckedMap& map, const Tables& tables, const FindMap& find, std::vector<std::string>& errors) {
	const Region* region = regionIn(&map);
	if (region == nullptr)
		return;
	const std::string name = mapName(map.dir);
	// The day off of the Slavic and Germanic towns' coaches (plan coach-schedules; design.md, Coach schedules).
	constexpr std::uint8_t SEVENTH_DAY = 1U << (WEEKDAYS - 1);
	const std::string& faction = region->text.header.faction.value;
	const bool coachesRest = faction == "slavic" || faction == "germanic";
	MapErrors found(map.dir + "/region.map");
	const auto doorTo = [&tables](const Region& r, const std::string& building) {
		return std::ranges::contains(r.text.doors, building, &RegionDoor::screen) || onPlots(r, tables, building);
	};
	std::vector<RegionDoor> doors = region->text.doors;
	const auto comesHere = [&](const std::string& stable) {
		return std::ranges::any_of(tables.buildings, [&](const BuildingRow& b) {
			return std::ranges::any_of(b.coaches, [&](const CoachRoute& c) {
				return c.region == name && c.stable == stable;
			});
		});
	};
	for (const PlotBuildingRow& row : tables.plotBuildings) // plan fort-buildings: a stable to be built here
		if (onPlots(*region, tables, row.building) && comesHere(row.building)) {
			doors.emplace_back().screen = row.building;
			doors.back().line = region->text.plots.front().line;
		}
	for (const RegionDoor& d : doors) {
		const BuildingRow* here = d.screen.empty() ? nullptr : tables.building(d.screen);
		if (here == nullptr)
			continue;
		for (const CoachRoute& c : here->coaches) {
			const std::string way = "the coach of " + here->id + " leads to " + c.region;
			if (coachesRest && (c.weekdays & SEVENTH_DAY) != 0)
				found.add(d.line, way + " on the seventh day, a day off in " + faction + " towns");
			const Region* there = regionIn(find(c.region));
			const BuildingRow* stable = tables.building(c.stable);
			if (there == nullptr)
				found.add(d.line, way + ", which is no region");
			else if (stable == nullptr || !doorTo(*there, c.stable))
				found.add(d.line, way + ", which has no door to " + c.stable);
			else if (std::ranges::none_of(stable->coaches, [&](const CoachRoute& back) {
						 return back.region == name && doorTo(*region, back.stable);
					 }))
				found.add(d.line, way + ", whose " + c.stable + " has no coach back here");
		}
	}
	errors.insert(errors.end(), found.all().begin(), found.all().end());
}

void checkMusic(const CheckedMap& map, const std::string& musicDir, std::vector<std::string>& errors) {
	const IndoorMap* indoor = indoorIn(&map);
	const Region* region = regionIn(&map);
	if (indoor == nullptr && region == nullptr)
		return;
	const HeaderValue& music = indoor != nullptr ? indoor->header.music : region->text.header.music;
	if (music.value.empty() || std::filesystem::is_regular_file(musicDir + music.value + ".ogg"))
		return;
	MapErrors found(map.dir + (indoor != nullptr ? "/indoor.map" : "/region.map"));
	const std::string message = "no such music track: " + musicDir + music.value + ".ogg";
	if (music.line == 0)
		found.addFile(message + " (from the region its exit leads to)");
	else
		found.add(music.line, message);
	errors.insert(errors.end(), found.all().begin(), found.all().end());
}

namespace {
// Whether the ground within `radius` of the point (at least a cell's width) has what the sound comes from.
bool soundsThere(const Region& region, const RegionSound& sound, float x, float z) {
	const float radius = std::max(sound.radius, CELL_METRES);
	const int cells = static_cast<int>(radius / CELL_METRES);
	for (int j = -cells; j <= cells; j++)
		for (int i = -cells; i <= cells; i++) {
			const float dx = static_cast<float>(i) * CELL_METRES, dz = static_cast<float>(j) * CELL_METRES;
			if (std::hypot(dx, dz) > radius)
				continue;
			const bool wet = region.text.water && region.heightAt(x + dx, z + dz) < *region.text.water;
			if (sound.kind == NatureSound::Bog ? region.surfaceAt(x + dx, z + dz) == SurfaceKind::Moss : wet)
				return true;
		}
	return false;
}
} // namespace

void checkAmbience(const CheckedMap& map, const std::string& natureDir, std::vector<std::string>& errors) {
	const IndoorMap* indoor = indoorIn(&map);
	const Region* region = regionIn(&map);
	if (indoor == nullptr && region == nullptr)
		return;
	MapErrors found(map.dir + (indoor != nullptr ? "/indoor.map" : "/region.map"));
	const HeaderValue& ambience = indoor != nullptr ? indoor->header.ambience : region->text.header.ambience;
	const std::string& id = ambience.value;
	if (region != nullptr && !id.empty() && id != "nature")
		found.add(ambience.line, "a region's ambience is 'nature' or 'none', not '" + id + "'");
	const std::string file = natureDir + id + ".ogg";
	if (indoor != nullptr && !id.empty() && id != "nature" && !std::filesystem::is_regular_file(file))
		found.add(ambience.line, "no such ambience: " + file);
	if (region != nullptr)
		for (const RegionSound& s : region->text.sounds) {
			std::vector<std::pair<float, float>> points{{s.x, s.z}};
			points.insert(points.end(), s.path.begin(), s.path.end());
			for (const auto& [x, z] : points)
				if (region->contains(x, z) && !soundsThere(*region, s, x, z))
					found.add(
						s.line,
						std::format(
							"sound {}: no {} within its radius of {:.0f},{:.0f}",
							NATURE_SOUND_NAMES[static_cast<size_t>(s.kind)],
							s.kind == NatureSound::Bog ? "moss" : "water",
							x,
							z
						)
					);
		}
	errors.insert(errors.end(), found.all().begin(), found.all().end());
}
