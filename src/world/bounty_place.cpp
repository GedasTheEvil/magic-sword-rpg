#include "bounty_place.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>

using namespace BountyPlaceTuning;

namespace {

// A circle no bounty stands in.
struct Kept {
	float x = 0.f, z = 0.f, radius = 0.f;
};

// The points of a way at most PEOPLE / 4 apart, kept clear each.
void keepWay(std::vector<Kept>& kept, PlanPoint from, const std::vector<std::pair<float, float>>& path) {
	kept.push_back({from.x, from.z, PEOPLE});
	for (const auto& [x, z] : path) {
		const float length = std::hypot(x - from.x, z - from.z);
		const int parts = std::max(1, static_cast<int>(std::ceil(length / (PEOPLE / 4.f))));
		for (int i = 1; i <= parts; i++) {
			const float t = static_cast<float>(i) / static_cast<float>(parts);
			kept.push_back({from.x + (x - from.x) * t, from.z + (z - from.z) * t, PEOPLE});
		}
		from = {x, z};
	}
}

// Where a road runs over the region's edge: the travellers come from there.
void keepRoadEnds(std::vector<Kept>& kept, const Region& region) {
	const auto keep = [&](int i, int j) {
		if (region.surface(i, j) == SurfaceKind::Road)
			kept.push_back({static_cast<float>(i) * CELL_METRES, static_cast<float>(j) * CELL_METRES, PEOPLE});
	};
	for (int i = 0; i < region.width; i++) {
		keep(i, 0);
		keep(i, region.depth - 1);
	}
	for (int j = 0; j < region.depth; j++) {
		keep(0, j);
		keep(region.width - 1, j);
	}
}

std::vector<Kept> keptClear(const Region& region) {
	const RegionText& text = region.text;
	std::vector<Kept> kept;
	if (text.start)
		kept.push_back({text.start->x, text.start->z, PEOPLE});
	for (const PlacedWalker& w : text.walkers)
		keepWay(kept, {w.x, w.z}, w.path);
	for (const RegionDoor& d : text.doors)
		kept.push_back({d.x, d.z, PEOPLE});
	for (const PlacedPlot& p : text.plots)
		kept.push_back({p.x, p.z, PEOPLE});
	keepRoadEnds(kept, region);
	for (const SacredForest& s : text.sacred)
		kept.push_back({s.x, s.z, s.radius + SACRED});
	for (const PlacedMonster& m : text.monsters)
		kept.push_back({m.x, m.z, m.radius + MONSTERS});
	return kept;
}

bool standsWell(const Region& region, const WalkGrid& grid, float x, float z) {
	if (const SurfaceKind on = region.surfaceAt(x, z); on == SurfaceKind::Road || on == SurfaceKind::Lakebed)
		return false;
	for (const auto& [dx, dz] :
		 std::array<std::pair<float, float>, 5>{{{0.f, 0.f}, {ROOM, 0.f}, {-ROOM, 0.f}, {0.f, ROOM}, {0.f, -ROOM}}})
		if (!grid.walkable(x + dx, z + dz) ||
			(region.text.water && region.heightAt(x + dx, z + dz) <= *region.text.water))
			return false;
	return true;
}

const char* surfaceText(SurfaceKind on) {
	switch (on) {
	case SurfaceKind::Forest:
		return "in the woods";
	case SurfaceKind::Moss:
		return "in the bog";
	case SurfaceKind::Field:
		return "in the fields";
	case SurfaceKind::Rock:
		return "among the rocks";
	case SurfaceKind::Sand:
	case SurfaceKind::Lakebed:
		return "by the water";
	case SurfaceKind::Grass:
		return "in the meadows";
	case SurfaceKind::Dirt:
	case SurfaceKind::Road:
		break;
	}
	return "on bare ground";
}

} // namespace

BountyGround::BountyGround(const Region& region, const std::vector<Obstacle>& decor) {
	if (!region.text.start)
		return;
	const WalkGrid grid(region, decor);
	const std::vector<Kept> kept = keptClear(region);
	const PlanPoint start{region.text.start->x, region.text.start->z};
	const auto steps = [](float size) { return static_cast<int>((size - 2.f * EDGE) / STEP); };
	for (int j = 0; j <= steps(region.sizeZ()); j++)
		for (int i = 0; i <= steps(region.sizeX()); i++) {
			const float x = EDGE + static_cast<float>(i) * STEP, z = EDGE + static_cast<float>(j) * STEP;
			const bool clear = std::ranges::none_of(kept, [&](const Kept& k) {
				return std::hypot(k.x - x, k.z - z) < k.radius;
			});
			if (clear && standsWell(region, grid, x, z) && grid.connected(start, {x, z}))
				places_.push_back({x, z});
		}
}

std::optional<PlanPoint> BountyGround::draw(PlanPoint party, Rng& rng) const {
	std::vector<PlanPoint> away;
	std::ranges::copy_if(places_, std::back_inserter(away), [&](PlanPoint p) {
		return std::hypot(p.x - party.x, p.z - party.z) >= PARTY;
	});
	if (away.empty())
		return std::nullopt;
	return away[static_cast<size_t>(rng.below(static_cast<int>(away.size())))];
}

std::string bountyPlaceText(const Region& region, PlanPoint at, PlanPoint from) {
	constexpr std::array<const char*, 8> WAYS =
		{"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
	constexpr int NEAREST_PACES = 50; // a pace: a metre, near enough
	const float dx = at.x - from.x, dz = at.z - from.z; // z runs south
	const float eighths = std::atan2(dx, -dz) / (std::numbers::pi_v<float> / 4.f);
	const auto way = static_cast<size_t>((static_cast<int>(std::lround(eighths)) + 8) % 8);
	const auto steps = static_cast<int>(std::lround(std::hypot(dx, dz) / static_cast<float>(NEAREST_PACES)));
	return std::format(
		"{}, some {} paces to the {}",
		surfaceText(region.surfaceAt(at.x, at.z)),
		std::max(1, steps) * NEAREST_PACES,
		WAYS[way]
	);
}
