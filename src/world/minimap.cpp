#include "minimap.h"
#include "decor_row.h"
#include "tables.h"
#include <algorithm>
#include <cmath>
#include <optional>

float MinimapArea::cellX(int col) const {
	return x - metres / 2.f + (static_cast<float>(col) + 0.5f) * metres / static_cast<float>(cells);
}

float MinimapArea::cellZ(int row) const {
	return z - metres / 2.f + (static_cast<float>(row) + 0.5f) * metres / static_cast<float>(cells);
}

int minimapStep(int step, int by) { return std::clamp(step + by, 0, static_cast<int>(MINIMAP_STEPS.size()) - 1); }

MinimapArea minimapArea(int step, float x, float z) {
	const MinimapStep& s = MINIMAP_STEPS[static_cast<size_t>(minimapStep(step, 0))];
	const float cell = s.metres / static_cast<float>(s.cells);
	return {std::round(x / cell) * cell, std::round(z / cell) * cell, s.metres, s.cells};
}

std::vector<MapTone> minimapTones(const Region& region, const MinimapArea& area) {
	std::vector<MapTone> tones;
	tones.reserve(static_cast<size_t>(area.cells) * static_cast<size_t>(area.cells));
	for (int row = 0; row < area.cells; row++)
		for (int col = 0; col < area.cells; col++) {
			const float x = area.cellX(col), z = area.cellZ(row);
			if (!region.contains(x, z))
				tones.push_back(MapTone::None);
			else if (region.text.water && region.heightAt(x, z) < *region.text.water)
				tones.push_back(MapTone::Water);
			else
				tones.push_back(toneOf(region.surfaceAt(x, z)));
		}
	return tones;
}

std::vector<bool> hiddenSectors(const IndoorMap& map) {
	const size_t n = map.sectors.size();
	std::vector<bool> shut(n, false);
	bool any = false;
	for (const IndoorMover& m : map.movers) {
		const int s = map.sectorIndex(m.sector);
		if (m.secret && s >= 0 && map.sectors[static_cast<size_t>(s)].ceiling.height <= m.from)
			any = shut[static_cast<size_t>(s)] = true;
	}
	if (!any)
		return shut;
	std::vector<bool> hidden(n, true);
	std::vector<size_t> open;
	const auto reach = [&](size_t s) {
		if (!hidden[s] || shut[s])
			return;
		hidden[s] = false;
		open.push_back(s);
	};
	for (size_t s = 0; s < n; s++)
		if (std::ranges::any_of(map.entrances, [&](const Entrance& e) { return map.sectors[s].contains(e.x, e.z); }))
			reach(s);
	while (!open.empty()) {
		const Sector& from = map.sectors[open.back()];
		open.pop_back();
		for (size_t s = 0; s < n; s++)
			for (size_t e = 0; e < from.points.size() && hidden[s]; e++)
				if (from.joinsAt(e, map.sectors[s]))
					reach(s);
	}
	return hidden;
}

std::vector<MapTone> minimapTones(const IndoorMap& map, const Tables& tables, const MinimapArea& area, float feet) {
	const std::vector<bool> hidden = hiddenSectors(map);
	std::vector<MapTone> tones;
	tones.reserve(static_cast<size_t>(area.cells) * static_cast<size_t>(area.cells));
	for (int row = 0; row < area.cells; row++)
		for (int col = 0; col < area.cells; col++) {
			const float x = area.cellX(col), z = area.cellZ(row);
			const Sector* shown = nullptr;
			std::optional<float> top;
			for (size_t i = 0; i < map.sectors.size(); i++) {
				const Sector& s = map.sectors[i];
				if (hidden[i] || s.points.size() < 3 || !s.contains(x, z))
					continue;
				const float floor = s.floorAt(x, z);
				if (floor <= feet + MINIMAP_STOREY && (!top || floor > *top)) {
					top = floor;
					shown = &s;
				}
			}
			if (shown == nullptr) {
				tones.push_back(MapTone::None);
				continue;
			}
			if (map.water && shown->floorAt(x, z) < *map.water) { // plan bog-cave
				tones.push_back(MapTone::Water);
				continue;
			}
			const TextureRow* texture = tables.texture(
				shown->floorTexture.empty() ? map.floorTexture : shown->floorTexture
			);
			tones.push_back(texture != nullptr ? toneOf(texture->surface) : MapTone::Rock);
		}
	return tones;
}
