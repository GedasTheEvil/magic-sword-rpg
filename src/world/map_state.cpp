#include "map_state.h"

void enterExplored(MapState& state, const Region& region) {
	if (!state.explored)
		state.explored = exploredGrid(region);
}

void enterExplored(MapState& state, const IndoorMap& map) {
	if (!state.explored)
		state.explored = exploredGrid(map);
}

const ExploredGrid* exploredGrid(const MapStates& maps, const std::string& map) {
	const auto it = maps.find(map);
	return it == maps.end() || !it->second.explored ? nullptr : &*it->second.explored;
}
