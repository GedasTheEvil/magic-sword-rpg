#include "minimap.h"
#include <optional>

float MinimapArea::cellX(int col) const {
	return x - metres / 2.f + (static_cast<float>(col) + 0.5f) * metres / static_cast<float>(cells);
}

float MinimapArea::cellZ(int row) const {
	return z - metres / 2.f + (static_cast<float>(row) + 0.5f) * metres / static_cast<float>(cells);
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

std::vector<MapTone> minimapTones(const IndoorMap& map, const Tables& tables, const MinimapArea& area, float feet) {
	std::vector<MapTone> tones;
	tones.reserve(static_cast<size_t>(area.cells) * static_cast<size_t>(area.cells));
	for (int row = 0; row < area.cells; row++)
		for (int col = 0; col < area.cells; col++) {
			const float x = area.cellX(col), z = area.cellZ(row);
			const Sector* shown = nullptr;
			std::optional<float> top;
			for (const Sector& s : map.sectors) {
				if (s.points.size() < 3 || !s.contains(x, z))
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
