#include "detail_map.h"
#include "md3_mesh.h"
#include "../core/logger.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <numeric>
#include <tuple>
#include <utility>

bool DetailMap::Load(const char fileName[]) {
	std::ifstream in(fileName, std::ios::binary);
	std::array<char, 4> magic{};
	std::int32_t count = 0;
	in.read(magic.data(), 4);
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in || std::memcmp(magic.data(), "DTL1", 4) != 0 || count <= 0 || count > 10'000'000) {
		LOG_ERRORF("model", "Cannot load %s: not a detail map", fileName);
		return false;
	}
	std::array<float, std::size_t{6} * LAYERS> table{};
	in.read(reinterpret_cast<char*>(table.data()), sizeof(table));
	for (std::size_t i = 0; i < rows.size(); i++) {
		const float* t = &table[6 * i];
		rows[i] = {{t[0], t[1], t[2], t[3]}, t[4], t[5]};
	}
	corners.resize(static_cast<std::size_t>(count) * 3);
	in.read(reinterpret_cast<char*>(corners.data()), static_cast<std::streamsize>(corners.size() * sizeof(float)));
	backs.resize(static_cast<std::size_t>(count) / 3);
	in.read(reinterpret_cast<char*>(backs.data()), static_cast<std::streamsize>(backs.size()));
	if (!in) {
		LOG_ERRORF("model", "Cannot load %s: cut short", fileName);
		corners.clear();
		return false;
	}
	return true;
}

bool DetailMap::closed() const { return std::ranges::contains(backs, 0); }

namespace {
// A triangle's change of the texture's coordinates along the picture's u (0, 1) and v (2, 3).
using Along = std::array<float, 4>;

Along alongOf(const Md3Mesh& mesh, const DetailMap& map, std::size_t t) {
	const float* d = &map.corners[3 * t];
	const auto uv = [&](std::size_t k) { return &mesh.texCoords[std::size_t{2} * mesh.indices[t + k]]; };
	const float a = d[3] - d[0], b = d[6] - d[0], c = d[4] - d[1], e = d[7] - d[1];
	const float det = a * e - b * c;
	Along along{};
	if (std::abs(det) > 1e-12f)
		for (std::size_t i = 0; i < 2; i++) {
			const float p = uv(1)[i] - uv(0)[i], q = uv(2)[i] - uv(0)[i];
			along[i] = (p * e - q * c) / det;
			along[2 + i] = (q * a - p * b) / det;
		}
	return along;
}

bool alike(const Along& a, const Along& b) {
	float size = 0.f, apart = 0.f;
	for (std::size_t i = 0; i < a.size(); i++) {
		size += std::abs(a[i]);
		apart += std::abs(a[i] - b[i]);
	}
	return apart <= 0.02f * size;
}

using Corner = std::tuple<std::uint32_t, float, float, float>; // a vertex, its u, v and layer

// By triangle the number of the even face it lies on: neighbours with one vertex and one mapping between them.
std::vector<std::size_t> facesOf(const Md3Mesh& mesh, const DetailMap& map, const std::vector<Along>& along) {
	std::vector<std::size_t> parent(along.size());
	std::iota(parent.begin(), parent.end(), std::size_t{0});
	const auto find = [&parent](std::size_t i) {
		while (parent[i] != i)
			i = parent[i] = parent[parent[i]];
		return i;
	};
	std::map<Corner, std::vector<std::size_t>> at; // one triangle of each face at a corner
	for (std::size_t i = 0; i < along.size(); i++)
		for (std::size_t k = 3 * i; k < 3 * i + 3; k++) {
			const float* d = &map.corners[3 * k];
			std::vector<std::size_t>& here = at[{mesh.indices[k], d[0], d[1], d[2]}];
			const auto same = std::ranges::find_if(here, [&](std::size_t o) { return alike(along[o], along[i]); });
			if (same == here.end())
				here.push_back(i);
			else
				parent[find(i)] = find(*same);
		}
	for (std::size_t i = 0; i < parent.size(); i++)
		parent[i] = find(i);
	return parent;
}
} // namespace

std::vector<float> splitForDetail(Md3Mesh& mesh, const DetailMap& map) {
	if (map.corners.size() != mesh.indices.size() * 3)
		return {};
	std::vector<Along> along(mesh.indices.size() / 3);
	for (std::size_t i = 0; i < along.size(); i++)
		along[i] = alongOf(mesh, map, 3 * i);
	const std::vector<std::size_t> face = facesOf(mesh, map, along);
	std::vector<std::array<float, 4>> reach(along.size(), {1e9f, 1e9f, -1e9f, -1e9f});
	for (std::size_t k = 0; k < mesh.indices.size(); k++) {
		std::array<float, 4>& r = reach[face[k / 3]];
		const float* d = &map.corners[3 * k];
		r = {std::min(r[0], d[0]), std::min(r[1], d[1]), std::max(r[2], d[0]), std::max(r[3], d[1])};
	}
	std::map<std::pair<Corner, std::size_t>, std::uint32_t> made;
	std::vector<std::uint32_t> from; // the new vertices' old ones
	std::vector<float> out;
	for (std::size_t k = 0; k < mesh.indices.size(); k++) {
		const float* d = &map.corners[3 * k];
		const std::size_t f = face[k / 3];
		// The face's reach is for a pattern's cells: a log's facets share their vertices, a third fewer of them.
		const std::size_t own = std::ranges::contains(DetailMap::PATTERNED, static_cast<int>(d[2])) ? f : face.size();
		const auto [at, fresh] = made.try_emplace(
			{{mesh.indices[k], d[0], d[1], d[2]}, own},
			static_cast<std::uint32_t>(from.size())
		);
		if (fresh) {
			from.push_back(mesh.indices[k]);
			out.insert(out.end(), d, d + 3);
			out.insert(out.end(), along[f].begin(), along[f].end());
			out.insert(out.end(), reach[f].begin(), reach[f].end());
		}
		mesh.indices[k] = at->second;
	}
	const auto pick = [&from](std::vector<float>& values, std::size_t width) {
		std::vector<float> split;
		split.reserve(from.size() * width);
		for (const std::uint32_t old : from)
			for (std::size_t i = 0; i < width; i++)
				split.push_back(values[old * width + i]);
		values = std::move(split);
	};
	pick(mesh.texCoords, 2);
	for (VF& frame : mesh.frames) {
		pick(frame.v, 3);
		pick(frame.n, 3);
	}
	mesh.vertexCount = static_cast<int>(from.size());
	if (!map.closed())
		return out;
	std::vector<std::uint32_t> drawn;
	drawn.reserve(mesh.indices.size());
	for (std::size_t t = 0; 3 * t < mesh.indices.size(); t++) { // the turned one next to its own: the order counts
		const std::uint32_t* i = &mesh.indices[3 * t];
		drawn.insert(drawn.end(), i, i + 3);
		if (map.backs[t] != 0)
			drawn.insert(drawn.end(), {i[0], i[2], i[1]});
	}
	mesh.indices = std::move(drawn);
	return out;
}
