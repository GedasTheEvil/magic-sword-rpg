#include "fight_order.h"
#include "monster_row.h"
#include "tables.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <utility>

using namespace FightOrderTuning;

namespace {

constexpr float PLACE_REACH = 0.5f; // metres a line's height may lie under its floor
constexpr float BESIDE = 2.f; // metres from a place (a table may stand on it) a way to it may end

struct Line {
	PlacedMonster placed;
	std::string key;
	int sector = -1;
	float walk = 0.f;
	bool reached = false;
	size_t group = 0;
};

// Metres on foot between two points; none without a way.
std::optional<float> walkBetween(const WalkGrid& grid, PlanPoint from, PlanPoint to) {
	const std::vector<PlanPoint> way = grid.path(from.x, from.z, to.x, to.z, std::numeric_limits<int>::max());
	const PlanPoint end = way.empty() ? from : way.front();
	if (std::hypot(to.x - end.x, to.z - end.z) > BESIDE)
		return std::nullopt;
	float metres = 0.f;
	PlanPoint at = from;
	for (size_t i = way.size(); i-- > 0; at = way[i])
		metres += std::hypot(way[i].x - at.x, way[i].z - at.z);
	return metres;
}

// Whether the walk grid at the line's place is on its sector's floor.
bool onGrid(const IndoorMap& map, const WalkGrid& grid, const Line& line) {
	const PlacedMonster& m = line.placed;
	const std::optional<float> ground = grid.groundAt(m.x, m.z);
	return line.sector < 0 || !ground ||
		   std::abs(map.sectors[static_cast<size_t>(line.sector)].floorAt(m.x, m.z) - *ground) <= ONE_FLOOR;
}

std::string nameOf(const IndoorMap& map, const std::vector<const Line*>& lines) {
	const Line& first = *lines.front();
	if (first.placed.key.empty())
		return first.sector < 0 ? first.key : map.sectors[static_cast<size_t>(first.sector)].id;
	std::string common = first.key;
	for (const Line* l : lines)
		common.erase(std::ranges::mismatch(common, l->key).in1, common.end());
	while (!common.empty() && common != first.key && first.key[common.size()] != '_') // back to a whole word
		common.pop_back();
	return common.empty() ? first.key : common;
}

void add(FightGroup& to, const FightGroup& more) {
	to.lines.insert(to.lines.end(), more.lines.begin(), more.lines.end());
	to.placed.insert(to.placed.end(), more.placed.begin(), more.placed.end());
	to.count += more.count;
	to.reached = to.reached || more.reached;
	to.walk = std::min(to.walk, more.walk);
}

// The lines of the groups whose keys begin with `start`.
std::optional<FightGroup> linesFrom(const std::vector<FightGroup>& all, const std::string& start) {
	std::optional<FightGroup> found;
	for (const FightGroup& g : all)
		for (size_t i = 0; i < g.lines.size(); i++)
			if (g.lines[i].starts_with(start)) {
				const FightGroup one{start, {g.lines[i]}, {g.placed[i]}, g.placed[i].count, g.walk, g.reached};
				if (found)
					add(*found, one);
				else
					found = one;
			}
	return found;
}

} // namespace

bool FightGroup::has(std::string_view monsterKey) const {
	return std::ranges::contains(lines, monsterKey.substr(0, monsterKey.rfind('#')));
}

void openDoors(IndoorMap& map) {
	for (const IndoorMover& m : map.movers)
		if (const int s = map.sectorIndex(m.sector); s >= 0 && m.part == MoverPart::Ceiling)
			map.sectors[static_cast<size_t>(s)].ceiling.height = std::max(m.from, m.to);
}

std::vector<FightGroup> fightOrder(const IndoorMap& map, const Tables& tables, const WalkGrid& grid, PlanPoint from) {
	std::vector<Line> lines;
	std::map<std::string, int> ordinals;
	for (const PlacedMonster& m : map.monsters) {
		Line line{.placed = m, .key = lineKey(ordinals, m.id, m.key)};
		const MonsterRow* row = tables.monster(m.id);
		if (row == nullptr || row->temper == Temper::Peaceful || row->temper == Temper::Timid)
			continue;
		line.sector = map.sectorUnder(m.x, m.y, m.z, PLACE_REACH);
		const std::optional<float> walk = walkBetween(grid, from, {m.x, m.z});
		line.reached = walk && onGrid(map, grid, line);
		line.walk = line.reached ? *walk : std::numeric_limits<float>::max();
		lines.push_back(std::move(line));
	}
	std::ranges::stable_sort(lines, {}, &Line::walk);
	const auto together = [&](const Line& a, const Line& b) {
		if (a.sector >= 0 && a.sector == b.sector)
			return true;
		if (!a.reached || !b.reached || std::hypot(a.placed.x - b.placed.x, a.placed.z - b.placed.z) > NEAR)
			return false;
		const std::optional<float> walk = walkBetween(grid, {a.placed.x, a.placed.z}, {b.placed.x, b.placed.z});
		return walk && *walk <= NEAR;
	};
	for (size_t i = 0; i < lines.size(); i++)
		lines[i].group = i;
	for (size_t i = 0; i < lines.size(); i++)
		for (size_t j = 0; j < i; j++)
			if (const size_t old = lines[i].group, now = lines[j].group; old != now && together(lines[i], lines[j]))
				for (Line& l : lines)
					if (l.group == old || l.group == now)
						l.group = std::min(old, now);

	std::vector<FightGroup> groups;
	std::map<std::string, int> names;
	for (size_t g = 0; g < lines.size(); g++) {
		std::vector<const Line*> own;
		for (const Line& l : lines)
			if (l.group == g)
				own.push_back(&l);
		if (own.empty())
			continue;
		FightGroup group{.name = nameOf(map, own), .walk = own.front()->walk, .reached = own.front()->reached};
		if (const int n = ++names[group.name]; n > 1)
			group.name += "_" + std::to_string(n);
		for (const Line* l : own) {
			group.lines.push_back(l->key);
			group.placed.push_back(l->placed);
			group.count += l->placed.count;
		}
		groups.push_back(std::move(group));
	}
	return groups;
}

std::optional<std::vector<FightGroup>>
namedFights(const std::vector<FightGroup>& all, const std::vector<std::string>& names, std::string& why) {
	std::vector<FightGroup> out;
	for (const std::string& name : names) {
		std::optional<FightGroup> fight;
		for (size_t at = 0; at <= name.size();) {
			const size_t end = std::min(name.find('+', at), name.size());
			const std::string part = name.substr(at, end - at);
			at = end + 1;
			const auto whole = std::ranges::find(all, part, &FightGroup::name);
			const std::optional<FightGroup> found = part.empty()		 ? std::nullopt
													: whole != all.end() ? std::optional(*whole)
																		 : linesFrom(all, part);
			if (!found) {
				why = "no fight '" + part + "' on this map; there are:";
				for (const FightGroup& g : all)
					why += " " + g.name;
				return std::nullopt;
			}
			if (fight)
				add(*fight, *found);
			else
				fight = found;
		}
		fight->name = name;
		out.push_back(std::move(*fight));
	}
	return out;
}
