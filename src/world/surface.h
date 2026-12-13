#ifndef SURFACE_H
#define SURFACE_H

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

// What the ground is under the party: a region cell's surface (the `surface N kind` legend, plan map-outdoor) or an
// indoor texture's (content/tables/textures.tsv, plan map-indoor). It picks the terrain's texture, later the
// footsteps and whether it can be walked.
// Field (ploughed earth), forest (its floor of needles and leaves), moss (a bog's): plan village-map.
enum class SurfaceKind : std::uint8_t { Grass, Dirt, Sand, Road, Rock, Lakebed, Field, Forest, Moss };
constexpr int SURFACE_KINDS = 9;
// Their names in the files and the terrain textures' (media/textures/terrain/<name>.png), in SurfaceKind's order.
constexpr std::array<const char*, SURFACE_KINDS> SURFACE_NAMES =
	{"grass", "dirt", "sand", "road", "rock", "lakebed", "field", "forest", "moss"};

constexpr std::optional<SurfaceKind> surfaceKindNamed(std::string_view name) {
	for (size_t k = 0; k < SURFACE_NAMES.size(); k++)
		if (name == SURFACE_NAMES[k])
			return static_cast<SurfaceKind>(k);
	return std::nullopt;
}

#endif
