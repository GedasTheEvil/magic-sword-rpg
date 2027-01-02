#include "map_state.h"
#include "map_lines.h"

void enterExplored(MapState& state, const Region& region) {
	if (!state.explored)
		state.explored = exploredGrid(region);
}

void enterExplored(MapState& state, const IndoorMap& map) {
	if (!state.explored)
		state.explored = exploredGrid(map);
}

bool resetDue(int first, int last, int today) { return (today - first) / RESET_DAYS > (last - first) / RESET_DAYS; }

void resetRegion(MapState& state, const RegionText& text) {
	std::map<std::string, int> monsters, plants; // the lines' ordinals, as Monsters and forageSpots count them
	for (const PlacedMonster& m : text.monsters) {
		const std::string line = lineKey(monsters, m.id, m.key);
		for (int i = 0; i < m.count && !m.once; i++) {
			state.kills.erase(groupKey(line, i));
			state.wasting.erase(groupKey(line, i));
		}
	}
	for (const PlacedForage& f : text.forage) {
		const std::string line = lineKey(plants, f.item, f.key);
		for (int i = 0; i < f.count; i++)
			state.picked.erase(groupKey(line, i));
	}
	std::map<std::string, int> items; // as lyingSpots counts them
	for (const LyingItem& i : text.items)
		if (const std::string key = lineKey(items, lyingRow(i), i.key); i.returns)
			state.picked.erase(key);
}

void arrive(MapState& state, const RegionText* region, int today) {
	if (state.firstVisit == 0)
		state.firstVisit = state.lastVisit = today;
	if (region != nullptr && resetDue(state.firstVisit, state.lastVisit, today))
		resetRegion(state, *region);
	state.lastVisit = today;
}

const ExploredGrid* exploredGrid(const MapStates& maps, const std::string& map) {
	const auto it = maps.find(map);
	return it == maps.end() || !it->second.explored ? nullptr : &*it->second.explored;
}

const PlotWorks& plotWorks(const MapStates& maps, const std::string& map) {
	static const PlotWorks NONE;
	const auto it = maps.find(map);
	return it == maps.end() ? NONE : it->second.plots;
}
