#include "borderland.h"
#include <algorithm>
#include <cmath>

using namespace Borderland;

namespace {

struct Rect {
	float x0 = 0.f, z0 = 0.f, x1 = 0.f, z1 = 0.f;
	[[nodiscard]] bool contains(float x, float z) const { return x > x0 && z > z0 && x < x1 && z < z1; }
};

Rect grown(const Region& region, float by) { return {-by, -by, region.sizeX() + by, region.sizeZ() + by}; }

// One size of cells: the grid's lines along both axes, and the area they cover (its hole is the finer level's).
struct Level {
	std::vector<float> xs, zs;
	Rect area;
};

// Lines `step` apart from each break to the next, the breaks always among them.
std::vector<float> linesOver(const std::vector<float>& breaks, float step) {
	std::vector<float> lines;
	for (size_t b = 0; b + 1 < breaks.size(); b++)
		for (int i = 0; breaks[b] + static_cast<float>(i) * step < breaks[b + 1]; i++)
			lines.push_back(breaks[b] + static_cast<float>(i) * step);
	lines.push_back(breaks.back());
	return lines;
}

std::array<Level, 3> levelsOf(const Region& region) {
	const auto axis = [](float size) {
		return std::array<std::vector<float>, 3>{
			linesOver({-FINE, size + FINE}, CELL_METRES),
			linesOver({-WIDTH, -FINE, size + FINE, size + WIDTH}, MID_CELL),
			linesOver({-SKIRT, -WIDTH, -FINE, size + FINE, size + WIDTH, size + SKIRT}, SKIRT_CELL)
		};
	};
	std::array<std::vector<float>, 3> xs = axis(region.sizeX()), zs = axis(region.sizeZ());
	return {
		Level{std::move(xs[0]), std::move(zs[0]), grown(region, FINE)},
		Level{std::move(xs[1]), std::move(zs[1]), grown(region, WIDTH)},
		Level{std::move(xs[2]), std::move(zs[2]), grown(region, SKIRT)}
	};
}

std::vector<float> linesFrom(const std::vector<float>& lines, float from, float to) {
	std::vector<float> out;
	std::ranges::copy_if(lines, std::back_inserter(out), [&](float l) { return l >= from && l <= to; });
	return out;
}

// The patch of the cells between the lines xs and zs; `finer`: the level in this one's hole, null for the finest.
GroundPatch patchOver(const std::vector<float>& xs, const std::vector<float>& zs, const Level* finer) {
	GroundPatch patch;
	patch.fine = finer == nullptr;
	const size_t wide = xs.size() - 1, deep = zs.size() - 1;
	for (const float z : zs)
		for (const float x : xs)
			patch.points.push_back({x, z});
	const auto corner = [&](size_t a, size_t b) { return static_cast<std::uint32_t>(b * (wide + 1) + a); };
	const auto add = [&](GroundPatch::Point p) {
		patch.points.push_back(p);
		return static_cast<std::uint32_t>(patch.points.size() - 1);
	};
	for (size_t b = 0; b < deep; b++)
		for (size_t a = 0; a < wide; a++) {
			const GroundPatch::Point mid{(xs[a] + xs[a + 1]) / 2.f, (zs[b] + zs[b + 1]) / 2.f, true};
			const std::uint32_t centre = add(mid);
			const std::array<std::uint32_t, 4> ring =
				{corner(a, b), corner(a + 1, b), corner(a + 1, b + 1), corner(a, b + 1)};
			for (size_t side = 0; side < 4; side++) {
				const std::uint32_t from = ring[side], to = ring[(side + 1) % 4];
				const GroundPatch::Point p = patch.points[from], q = patch.points[to];
				std::vector<std::uint32_t> along = {from};
				// A point in the neighbour cell across this side.
				const float sideX = (p.x + q.x) / 2.f, sideZ = (p.z + q.z) / 2.f;
				const float acrossX = sideX + (sideX - mid.x) * 0.01f, acrossZ = sideZ + (sideZ - mid.z) * 0.01f;
				if (finer != nullptr && finer->area.contains(acrossX, acrossZ)) {
					const bool alongX = p.z == q.z;
					std::vector<float> cuts = alongX ? linesFrom(finer->xs, std::min(p.x, q.x), std::max(p.x, q.x))
													 : linesFrom(finer->zs, std::min(p.z, q.z), std::max(p.z, q.z));
					if (alongX ? q.x < p.x : q.z < p.z)
						std::ranges::reverse(cuts);
					for (size_t c = 1; c + 1 < cuts.size(); c++) // its ends are the corners
						along.push_back(
							add(alongX ? GroundPatch::Point{cuts[c], p.z} : GroundPatch::Point{p.x, cuts[c]})
						);
				}
				along.push_back(to);
				for (size_t k = 0; k + 1 < along.size(); k++)
					patch.triangles.push_back({along[k], centre, along[k + 1]});
			}
		}
	return patch;
}

// The cells of `level` in `area`, cut in patches.
void addPatches(std::vector<GroundPatch>& out, const Level& level, const Level* finer, const Rect& area, int cells) {
	const std::vector<float> xs = linesFrom(level.xs, area.x0, area.x1), zs = linesFrom(level.zs, area.z0, area.z1);
	const auto step = static_cast<size_t>(cells);
	const auto cut = [step](const std::vector<float>& lines, size_t from) {
		const size_t end = std::min(from + step + 1, lines.size());
		return std::vector<float>(
			lines.begin() + static_cast<std::ptrdiff_t>(from),
			lines.begin() + static_cast<std::ptrdiff_t>(end)
		);
	};
	for (size_t b = 0; b + 1 < zs.size(); b += step)
		for (size_t a = 0; a + 1 < xs.size(); a += step)
			out.push_back(patchOver(cut(xs, a), cut(zs, b), finer));
}

} // namespace

float mirrored(float at, float size) {
	const float round = std::fmod(std::abs(at), 2.f * size); // the mirror at 0, then every two widths the same again
	return round <= size ? round : 2.f * size - round;
}

BorderGround::BorderGround(const Region& r) : region(r) {
	float sum = 0.f;
	for (int i = 0; i < r.width; i++)
		sum += r.height(i, 0) + r.height(i, r.depth - 1);
	for (int j = 0; j < r.depth; j++)
		sum += r.height(0, j) + r.height(r.width - 1, j);
	rim = sum / static_cast<float>(std::max(1, 2 * (r.width + r.depth)));
}

float BorderGround::heightAt(float x, float z) const {
	const float sx = region.sizeX(), sz = region.sizeZ();
	x = std::clamp(x, -WIDTH, sx + WIDTH);
	z = std::clamp(z, -WIDTH, sz + WIDTH);
	const float h = region.heightAt(mirrored(x, sx), mirrored(z, sz));
	const float out = std::hypot(std::max({-x, x - sx, 0.f}), std::max({-z, z - sz, 0.f}));
	if (h <= rim || out <= HILLS_FROM)
		return h;
	const float t = std::min(1.f, (out - HILLS_FROM) / (HILLS_TO - HILLS_FROM));
	return rim + (h - rim) * (1.f - (1.f - HILLS_KEPT) * t * t * (3.f - 2.f * t));
}

SurfaceKind BorderGround::surfaceAt(float x, float z) const {
	if (!grown(region, WIDTH).contains(x, z))
		return SurfaceKind::Grass;
	return region.surfaceAt(mirrored(x, region.sizeX()), mirrored(z, region.sizeZ()));
}

std::vector<GroundPatch> groundPatches(const Region& region, int cells) {
	const std::array<Level, 3> levels = levelsOf(region);
	std::vector<GroundPatch> out;
	addPatches(out, levels[0], nullptr, levels[0].area, cells);
	for (size_t l = 1; l < levels.size(); l++) { // a frame round the finer level: north, south, west, east
		const Rect& all = levels[l].area;
		const Rect& hole = levels[l - 1].area;
		for (const Rect& strip :
			 {Rect{all.x0, all.z0, all.x1, hole.z0},
			  Rect{all.x0, hole.z1, all.x1, all.z1},
			  Rect{all.x0, hole.z0, hole.x0, hole.z1},
			  Rect{hole.x1, hole.z0, all.x1, hole.z1}})
			addPatches(out, levels[l], &levels[l - 1], strip, cells);
	}
	return out;
}

std::vector<PlacedDecor> borderTrees(const Region& region) {
	const float sx = region.sizeX(), sz = region.sizeZ();
	const Rect reach = grown(region, TREES);
	std::vector<PlacedDecor> out;
	for (const PlacedDecor& d : region.text.decor) {
		if (!d.id.starts_with("tree_") && !d.id.starts_with("bush_"))
			continue;
		const std::array<float, 3> xs = {d.x, -d.x, 2.f * sx - d.x}, zs = {d.z, -d.z, 2.f * sz - d.z};
		for (size_t i = 0; i < xs.size(); i++)
			for (size_t j = 0; j < zs.size(); j++) {
				if ((i == 0 && j == 0) || !reach.contains(xs[i], zs[j]))
					continue;
				PlacedDecor image = d;
				image.x = xs[i];
				image.z = zs[j];
				if (i != 0)
					image.yawDeg = -image.yawDeg;
				if (j != 0)
					image.yawDeg = 180.f - image.yawDeg;
				out.push_back(image);
			}
	}
	return out;
}
