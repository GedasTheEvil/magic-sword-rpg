#include "detail_map.h"
#include "md3_mesh.h"
#include "../core/logger.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <tuple>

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
	if (!in) {
		LOG_ERRORF("model", "Cannot load %s: cut short", fileName);
		corners.clear();
		return false;
	}
	return true;
}

std::vector<float> splitForDetail(Md3Mesh& mesh, const DetailMap& map) {
	if (map.corners.size() != mesh.indices.size() * 3)
		return {};
	std::map<std::tuple<std::uint32_t, float, float, float>, std::uint32_t> made;
	std::vector<std::uint32_t> from; // the new vertices' old ones
	std::vector<float> out;
	std::vector<std::uint32_t> indices;
	indices.reserve(mesh.indices.size());
	for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
		const float* d = &map.corners[3 * t];
		const auto uv = [&](std::size_t k) { return &mesh.texCoords[std::size_t{2} * mesh.indices[t + k]]; };
		// The texture's coordinates over the picture's: the triangle's one linear map.
		const float a = d[3] - d[0], b = d[6] - d[0], c = d[4] - d[1], e = d[7] - d[1];
		const float det = a * e - b * c;
		std::array<float, 4> along{};
		if (std::abs(det) > 1e-12f)
			for (std::size_t i = 0; i < 2; i++) {
				const float p = uv(1)[i] - uv(0)[i], q = uv(2)[i] - uv(0)[i];
				along[i] = (p * e - q * c) / det;
				along[2 + i] = (q * a - p * b) / det;
			}
		for (std::size_t k = 0; k < 3; k++) {
			const float* v = d + 3 * k;
			const auto [at, fresh] = made.try_emplace(
				{mesh.indices[t + k], v[0], v[1], v[2]},
				static_cast<std::uint32_t>(from.size())
			);
			if (fresh) {
				from.push_back(mesh.indices[t + k]);
				out.insert(out.end(), {v[0], v[1], v[2], along[0], along[1], along[2], along[3]});
			}
			indices.push_back(at->second);
		}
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
	mesh.indices = std::move(indices);
	mesh.vertexCount = static_cast<int>(from.size());
	return out;
}
