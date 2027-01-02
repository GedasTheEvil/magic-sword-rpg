#include "scenario_go.h"
#include "villagers.h"
#include "world_scene.h"
#include "../rules/bounties.h"
#include "../rules/game_state.h"
#include "../world/links.h"
#include "../world/monsters.h"
#include "../world/people_row.h"
#include "../world/walkers.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <utility>
#include <vector>

namespace Scenario {

namespace {

constexpr float STOP_AT = 1.5f; // metres from a door, a person or a chest it stops, once the use key takes it
constexpr float DOOR_FRONT = 0.8f; // metres before an indoor door's wall it walks to
constexpr float BOUNTY_STOP = 12.f; // metres from the bounty it stops
constexpr float MOVED = 1.f; // metres a person goes before a new way is found
constexpr float ONE_FLOOR = 1.f; // metres apart: another floor than the walk grid's
constexpr int MAX_TRIES = 10; // new ways round what stands in it
constexpr int MAX_TICKS = 3 * 60 * 1000 / script::TICK_MS; // three minutes: 700 m

float between(PlanPoint a, PlanPoint b) { return std::hypot(b.x - a.x, b.z - a.z); }

std::string pointText(PlanPoint p) { return std::format("{:.1f} {:.1f}", p.x, p.z); }

// The map's walk grid as it stands now, the doors open or shut; `everything`: the monsters and villagers walls too.
WalkGrid gridOf(const World& world, bool everything) {
	if (const auto* in = std::get_if<Indoors>(&world))
		return {in->map, in->common.obstacles};
	const auto& out = std::get<Outdoors>(world);
	return {out.region, everything ? out.withMonsters : out.common.obstacles};
}

// A door's names: its building's screen, or the map it leads to.
std::vector<std::string> doorNames(const World& world) {
	std::vector<std::string> names;
	const auto add = [&](const auto& doors) {
		for (const auto& d : doors)
			names.push_back(d.screen.empty() ? d.map : d.screen);
	};
	if (const auto* in = std::get_if<Indoors>(&world))
		add(in->map.doors);
	else
		add(std::get<Outdoors>(world).region.text.doors);
	return names;
}

// Before an indoor door's middle, on its room's side; an outdoor door is a point.
PlanPoint frontOf(const DoorSpot& d) {
	const PlanPoint mid{(d.a.x + d.b.x) / 2.f, (d.a.z + d.b.z) / 2.f};
	if (!d.inside)
		return mid;
	const float len = std::max(between(mid, *d.inside), 0.001f);
	return {mid.x + (d.inside->x - mid.x) / len * DOOR_FRONT, mid.z + (d.inside->z - mid.z) / len * DOOR_FRONT};
}

std::string noneCalled(const std::string& what, const std::string& id, std::vector<std::string> there) {
	std::ranges::sort(there);
	const auto twice = std::ranges::unique(there);
	there.erase(twice.begin(), twice.end());
	std::string out = "no " + what + " '" + id + "' on this map; there are: ";
	for (const std::string& name : there)
		out += (&name == &there.front() ? "" : ", ") + name;
	return out + (there.empty() ? "none" : "");
}

std::string takenText(const GoTaken& t) {
	if (!t.kind)
		return "nothing";
	switch (*t.kind) {
	case ReachKind::Corpse:
		return "a corpse";
	case ReachKind::Villager:
		return "another person";
	case ReachKind::Door:
		return "another door";
	case ReachKind::Chest:
		return "another chest";
	case ReachKind::Trap:
		return "a trap";
	case ReachKind::Plant:
		return "a plant";
	case ReachKind::FruitTree:
		return "a fruit tree";
	case ReachKind::Camp:
		return "a place for a tent";
	case ReachKind::Site:
		return "a building site";
	case ReachKind::Switch: // the movers', not in the list's use
	case ReachKind::SecretDoor:
	case ReachKind::SpellMark:
		break;
	}
	return "something else";
}

// What the use key takes were the party looking that way.
GoTaken takenLooking(float yawDeg, GameState& game, const GoPlaces& places) {
	const float looks = std::exchange(game.cam.yawDeg, yawDeg);
	const GoTaken taken = places.use();
	game.cam.yawDeg = looks;
	return taken;
}

} // namespace

std::optional<Go::Goal> Go::findDoor(const std::string& id, PlanPoint from, const GoPlaces& places, std::string& why) {
	const std::vector<std::string> names = doorNames(*places.world);
	const std::vector<DoorSpot>& doors = places.scene->doors;
	std::optional<Goal> best;
	for (size_t i = 0; i < std::min(names.size(), doors.size()); i++) {
		const std::string own = std::to_string(i); // of several with the id: the one chosen first
		if (names[i] != id || (!key.empty() && key != own))
			continue;
		const PlanPoint at = frontOf(doors[i]);
		if (best && between(from, at) >= between(from, best->at))
			continue;
		best = Goal{at, Links::USE_REACH, (doors[i].low + doors[i].high) / 2.f, {ReachKind::Door, static_cast<int>(i)}};
	}
	if (best)
		key = std::to_string(best->what.index);
	else
		why = noneCalled("door", id, names);
	return best;
}

std::optional<Go::Goal> Go::findNpc(const std::string& id, PlanPoint from, const GoPlaces& places, std::string& why) {
	std::vector<std::string> there;
	std::optional<Goal> best;
	for (int i = 0; i < places.villagers->count(); i++) {
		const Walker& w = places.villagers->walker(i);
		there.push_back(w.row->id);
		if (key.empty() ? w.row->id != id && w.key != id : w.key != key)
			continue;
		if (!best || between(from, {w.x, w.z}) < between(from, best->at))
			best = Goal{{w.x, w.z}, WalkerTuning::TALK_REACH, std::nullopt, {ReachKind::Villager, i}};
	}
	if (best)
		key = places.villagers->walker(best->what.index).key;
	else
		why = key.empty() ? noneCalled("person walking", id, std::move(there)) : id + " has left the streets";
	return best;
}

std::optional<Go::Goal>
Go::find(const script::Command& c, const GameState& game, const GoPlaces& places, std::string& why) {
	const PlanPoint from{game.cam.body.x, game.cam.body.z};
	if (c.word == "door")
		return findDoor(c.value, from, places, why);
	if (c.word == "npc")
		return findNpc(c.value, from, places, why);
	if (c.word == "bounty") { // plan monthly-bounties
		const Bounty* bounty = bountyOf(game.party, mapName(game.mapDir));
		const Monster* monster = bounty != nullptr ? game.fight.bounty(bountyKey(*bounty)) : nullptr;
		if (monster == nullptr) {
			why = "no bounty stands on this map";
			return std::nullopt;
		}
		return Goal{{monster->x, monster->z}, BOUNTY_STOP, std::nullopt, {}, BOUNTY_STOP};
	}
	if (c.word.empty())
		return Goal{{c.a, c.b}, GoTuning::NEAR_ENOUGH, std::nullopt, {}};
	std::vector<std::string> there;
	const std::vector<PlacedChest>& chests = game.chests.chests();
	for (size_t i = 0; i < chests.size(); i++) {
		if (chests[i].id == c.value)
			return Goal{{chests[i].x, chests[i].z}, CHEST_REACH, chests[i].y, {ReachKind::Chest, static_cast<int>(i)}};
		there.push_back(chests[i].id);
	}
	why = noneCalled("chest", c.value, std::move(there));
	return std::nullopt;
}

std::string Go::begin(const Goal& goal, const GameState& game, const GoPlaces& places) {
	const Body& body = game.cam.body;
	const bool indoors = std::holds_alternative<Indoors>(*places.world);
	const WalkGrid grid = gridOf(*places.world, false);
	const auto otherFloor = [&](PlanPoint p, std::optional<float> height) {
		const std::optional<float> ground = grid.groundAt(p.x, p.z);
		return indoors && height && ground && std::abs(*ground - *height) > ONE_FLOOR;
	};
	if (otherFloor({body.x, body.z}, body.feet))
		return "the party is on an upper floor, `go` knows the lowest one: use `walk`";
	if (otherFloor(goal.at, goal.floor))
		return "it is on an upper floor, `go` knows the lowest one: use `walk`";
	way.emplace(grid);
	planned = goal.at;
	if (!goal.what.kind && goal.seen <= 0.f && !way->canStand(goal.at))
		return "no way leads there: a wall, or ground nobody walks";
	if (way->find({body.x, body.z}, goal.at, goal.within))
		return {};
	return "no way leads there, the nearest place is " + pointText(way->end()) +
		   (indoors ? " (a shut door, a lift or a ladder between? use `walk`)" : "");
}

void Go::tryAgain(const Goal& goal, PlanPoint at, const GoPlaces& places) {
	tries++;
	planned = goal.at;
	way.emplace(gridOf(*places.world, true), true);
	if (way->find(at, goal.at, goal.within))
		return;
	way.emplace(gridOf(*places.world, false), true); // whoever shuts it may walk on
	way->find(at, goal.at, goal.within);
}

Go::Step Go::over(bool ok, std::string detail) {
	const int took = ticks;
	*this = {};
	return {true, ok, std::format("{}{} ticks", detail.empty() ? "" : std::move(detail) + ", ", took)};
}

Go::Step Go::walk(GoWay& on, const Goal& goal, GameState& game, const GoPlaces& places) {
	const PlanPoint at{game.cam.body.x, game.cam.body.z};
	const float left = between(at, goal.at);
	const bool point = !goal.what.kind;
	PlanPoint facing = goal.at;
	if (goal.what.kind == ReachKind::Door) { // its wall, not the place before it
		const DoorSpot& d = places.scene->doors[static_cast<size_t>(goal.what.index)];
		facing = {(d.a.x + d.b.x) / 2.f, (d.a.z + d.b.z) / 2.f};
	}
	const float yaw = yawToward(at.x, at.z, facing.x, facing.z);
	const GoTaken takes = point ? GoTaken{} : takenLooking(yaw, game, places);
	if (goal.seen > 0.f && left <= goal.seen) {
		game.cam.yawDeg = yaw;
		return over(true, {});
	}
	const bool there = takes == goal.what && (!point || left <= GoTuning::NEAR_ENOUGH);
	if (there && left <= (point ? GoTuning::ARRIVED : STOP_AT)) {
		if (!point)
			game.cam.yawDeg = yaw;
		return over(true, {});
	}
	if (between(goal.at, planned) > MOVED) {
		planned = goal.at;
		on.find(at, goal.at, goal.within);
	}
	const std::optional<float> ahead = on.steer(at);
	if (ahead && !on.stuck()) {
		game.cam.yawDeg = *ahead;
		return {};
	}
	if (there) { // as near as it gets
		if (!point)
			game.cam.yawDeg = yaw;
		return over(true, {});
	}
	if (tries < MAX_TRIES) {
		tryAgain(goal, at, places);
		return {};
	}
	if (!point && left <= goal.within)
		return over(false, "beside it, but `use` takes " + takenText(takes) + " here");
	return over(false, std::format("blocked {:.1f} m from it", left));
}

Go::Step Go::step(const script::Command& c, GameState& game, const GoPlaces& places) {
	if (way && game.mapDir != mapDir) // over an edge, or down and awake elsewhere
		return over(false, "the party left the map on the way");
	std::string why;
	const std::optional<Goal> goal = find(c, game, places, why);
	if (!goal)
		return over(false, why);
	if (!way) {
		mapDir = game.mapDir;
		if (why = begin(*goal, game, places); !why.empty())
			return over(false, why);
	}
	if (ticks >= MAX_TICKS)
		return over(
			false,
			std::format(
				"not there after three minutes, {:.1f} m from it",
				between({game.cam.body.x, game.cam.body.z}, goal->at)
			)
		);
	ticks++;
	return way ? walk(*way, *goal, game, places) : over(false, "no way");
}

} // namespace Scenario
