#include "indoor_mesh.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

constexpr float EPS = 0.001f;

bool keep(const WallPiece& p) { return (p.hi0 - p.lo0) + (p.hi1 - p.lo1) > EPS; }

// The piece with each end's top no lower than its bottom.
WallPiece settled(WallPiece p) {
	p.hi0 = std::max(p.hi0, p.lo0);
	p.hi1 = std::max(p.hi1, p.lo1);
	return p;
}

// The pieces less one opening: what is below it and what is above it.
std::vector<WallPiece> cut(const std::vector<WallPiece>& pieces, const WallPiece& opening) {
	std::vector<WallPiece> out;
	for (const WallPiece& p : pieces) {
		const WallPiece below = settled({p.lo0, std::min(p.hi0, opening.lo0), p.lo1, std::min(p.hi1, opening.lo1)});
		const WallPiece above = settled({std::max(p.lo0, opening.hi0), p.hi0, std::max(p.lo1, opening.hi1), p.hi1});
		if (keep(below))
			out.push_back(below);
		if (keep(above))
			out.push_back(above);
	}
	return out;
}

// The texture's mesh, a new one on its first use. The reference holds until the next call.
SurfaceMesh& meshOf(std::vector<SurfaceMesh>& meshes, const std::string& texture) {
	const auto it = std::ranges::find(meshes, texture, &SurfaceMesh::texture);
	if (it != meshes.end())
		return *it;
	meshes.push_back({texture, {}, {}});
	return meshes.back();
}

std::uint32_t pushVertex(SurfaceMesh& m, float x, float y, float z, const float n[3], float u, float v) {
	const auto index = static_cast<std::uint32_t>(m.vertices.size() / SurfaceMesh::VERTEX_FLOATS);
	m.vertices.insert(m.vertices.end(), {x, y, z, n[0], n[1], n[2], u, v});
	return index;
}

// A floor (up) or a ceiling (down): the polygon's triangles on its plane.
void addFlat(SurfaceMesh& m, const Sector& s, const PlanHeight& plane, bool up) {
	const float len = std::sqrt(plane.dx * plane.dx + 1.f + plane.dz * plane.dz);
	const float sign = up ? 1.f : -1.f;
	const float n[3] = {-plane.dx / len * sign, 1.f / len * sign, -plane.dz / len * sign};
	const auto first = static_cast<std::uint32_t>(m.vertices.size() / SurfaceMesh::VERTEX_FLOATS);
	for (const PlanPoint& p : s.points)
		pushVertex(m, p.x, plane.at(s.points.front(), p.x, p.z), p.z, n, p.x / TEXTURE_METRES, -p.z / TEXTURE_METRES);
	// The polygon's triangles run clockwise seen from above: a ceiling's front face (anticlockwise, GL's) is seen from
	// below; a floor's turned round.
	const std::vector<int> tris = triangulate(s.points);
	for (size_t t = 0; t + 2 < tris.size(); t += 3) {
		const auto a = first + static_cast<std::uint32_t>(tris[t]);
		const auto b = first + static_cast<std::uint32_t>(tris[t + 1]);
		const auto c = first + static_cast<std::uint32_t>(tris[t + 2]);
		if (up)
			m.indices.insert(m.indices.end(), {a, c, b});
		else
			m.indices.insert(m.indices.end(), {a, b, c});
	}
}

// `hang`: the texture's v from the piece's own bottom (a door's face moving with it), else from the world's 0.
// `along`: metres of wall before a, `raised`: how far a secret door's face has gone up (hiddenIn).
void addWall(
	SurfaceMesh& m,
	PlanPoint a,
	PlanPoint b,
	const WallPiece& piece,
	const WallLook* look,
	bool hang,
	float along,
	std::optional<float> raised
) {
	const float dx = b.x - a.x, dz = b.z - a.z;
	const float length = std::hypot(dx, dz);
	const float n[3] = {-dz / length, 0.f, dx / length}; // inwards: the polygon runs clockwise
	const float tile = TEXTURE_METRES * (look != nullptr ? look->scale : 1.f);
	const float shiftU = along + (look != nullptr ? look->offsetU : 0.f),
				shiftV = look != nullptr ? look->offsetV : 0.f;
	const float u0 = shiftU / tile, u1 = (length + shiftU) / tile;
	const float base = raised ? *raised : hang ? std::min(piece.lo0, piece.lo1) : 0.f;
	auto v = [&](float y) { return (y - base + shiftV) / tile; };
	const std::uint32_t i0 = pushVertex(m, a.x, piece.lo0, a.z, n, u0, v(piece.lo0));
	const std::uint32_t i1 = pushVertex(m, b.x, piece.lo1, b.z, n, u1, v(piece.lo1));
	const std::uint32_t i2 = pushVertex(m, b.x, piece.hi1, b.z, n, u1, v(piece.hi1));
	const std::uint32_t i3 = pushVertex(m, a.x, piece.hi0, a.z, n, u0, v(piece.hi0));
	m.indices.insert(m.indices.end(), {i0, i1, i2, i0, i2, i3}); // anticlockwise seen from inside
}

const WallLook* lookOf(const IndoorMap& map, const Sector& s, size_t e) {
	for (const WallLook& w : map.walls)
		if (w.sector == s.id && static_cast<size_t>(w.edge) == e)
			return &w;
	return nullptr;
}

// How the wall on sector s's edge e hides a secret door (plan traps-secret-doors): the edges in one line with it, a
// secret door's face among them, are one wall to the eye.
struct HiddenIn {
	float along = 0.f; // metres of that wall before the edge: its texture runs on
	std::optional<float> raised; // the edge is the door's face: how far it has gone up, 0 shut
};
HiddenIn hiddenIn(const IndoorMap& map, const Sector& s, size_t e) {
	const auto doorOf = [&](size_t edge) -> const IndoorMover* {
		for (const IndoorMover& m : map.movers)
			if (const Sector* door = m.secret ? map.sector(m.sector) : nullptr;
				door != nullptr && door != &s && s.joinsAt(edge, *door))
				return &m;
		return nullptr;
	};
	const size_t n = s.points.size();
	const auto length = [&](size_t edge) {
		return std::hypot(s.edgeEnd(edge).x - s.points[edge].x, s.edgeEnd(edge).z - s.points[edge].z);
	};
	const auto straight = [&](size_t edge, size_t next) { // the two in one line
		constexpr float BEND = 0.002f; // a sine
		const PlanPoint a = s.points[edge], b = s.edgeEnd(edge), c = s.edgeEnd(next);
		const float bend = (b.x - a.x) * (c.z - b.z) - (b.z - a.z) * (c.x - b.x);
		return std::abs(bend) <= BEND * length(edge) * length(next);
	};
	HiddenIn out;
	size_t first = e;
	for (size_t k = 1; k < n && straight((first + n - 1) % n, first); k++) {
		first = (first + n - 1) % n;
		out.along += length(first);
	}
	bool hides = false;
	for (size_t k = 0, edge = first; k < n; k++, edge = (edge + 1) % n) {
		hides = hides || doorOf(edge) != nullptr;
		if (!straight(edge, (edge + 1) % n))
			break;
	}
	if (!hides)
		return {};
	if (const IndoorMover* door = doorOf(e))
		out.raised = map.sector(door->sector)->ceiling.height - door->from;
	return out;
}

} // namespace

std::vector<WallPiece> wallPieces(const IndoorMap& map, size_t s, size_t e) {
	const Sector& own = map.sectors[s];
	const PlanPoint a = own.points[e], b = own.edgeEnd(e);
	std::vector<WallPiece> pieces = {
		{own.floorAt(a.x, a.z), own.ceilingAt(a.x, a.z), own.floorAt(b.x, b.z), own.ceilingAt(b.x, b.z)}
	};
	for (size_t t = 0; t < map.sectors.size(); t++) {
		const Sector& other = map.sectors[t];
		if (t == s || !own.joinsAt(e, other))
			continue;
		const WallPiece opening{
			std::max(own.floorAt(a.x, a.z), other.floorAt(a.x, a.z)),
			std::min(own.ceilingAt(a.x, a.z), other.ceilingAt(a.x, a.z)),
			std::max(own.floorAt(b.x, b.z), other.floorAt(b.x, b.z)),
			std::min(own.ceilingAt(b.x, b.z), other.ceilingAt(b.x, b.z)),
		};
		if (opening.hi0 > opening.lo0 + EPS || opening.hi1 > opening.lo1 + EPS)
			pieces = cut(pieces, opening);
	}
	return pieces;
}

std::vector<SurfaceMesh> buildIndoorMesh(const IndoorMap& map, MeshPart part) {
	std::vector<SurfaceMesh> out;
	// By sector: 1 a mover moves its floor, 2 its ceiling.
	std::vector<int> moves(map.sectors.size(), 0);
	for (const IndoorMover& m : map.movers)
		if (const int i = map.sectorIndex(m.sector); i >= 0)
			moves[static_cast<size_t>(i)] |= m.part == MoverPart::Floor ? 1 : 2;
	auto wanted = [&](bool moving) { return part == MeshPart::All || (part == MeshPart::Moving) == moving; };
	for (size_t s = 0; s < map.sectors.size(); s++) {
		const Sector& sector = map.sectors[s];
		if (wanted(moves[s] != 0)) {
			addFlat(
				meshOf(out, sector.floorTexture.empty() ? map.floorTexture : sector.floorTexture),
				sector,
				sector.floor,
				true
			);
			addFlat(
				meshOf(out, sector.ceilingTexture.empty() ? map.ceilingTexture : sector.ceilingTexture),
				sector,
				sector.ceiling,
				false
			);
		}
		for (size_t e = 0; e < sector.points.size(); e++) {
			// The sectors this edge joins: does one of them move (its ceiling)?
			int joined = 0;
			for (size_t t = 0; t < map.sectors.size(); t++)
				if (t != s && moves[t] != 0 && sector.joinsAt(e, map.sectors[t]))
					joined |= moves[t];
			if (!wanted(moves[s] != 0 || joined != 0))
				continue;
			const WallLook* look = lookOf(map, sector, e);
			const std::string& texture = look != nullptr
											 ? look->texture
											 : (sector.wallTexture.empty() ? map.wallTexture : sector.wallTexture);
			const HiddenIn hidden = hiddenIn(map, sector, e);
			for (const WallPiece& piece : wallPieces(map, s, e))
				addWall(
					meshOf(out, texture),
					sector.points[e],
					sector.edgeEnd(e),
					piece,
					look,
					(joined & 2) != 0,
					hidden.along,
					hidden.raised
				);
		}
	}
	return out;
}
