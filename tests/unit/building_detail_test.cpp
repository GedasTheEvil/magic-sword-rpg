// Buildings' detail maps (plan building-detail-textures): a corner's detail reaches its vertex, a shared vertex is
// split, the way the baked picture runs along the detail one; the shipped maps fit their models; BC4 for the
// fieldstones' edges.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/detail_map.h"
#include "../../src/model/md3_mesh.h"
#include "../../src/render/bc5.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace {
// A unit square of two triangles, its texture coordinates its x and y halved.
Md3Mesh square() {
	Md3Mesh mesh;
	mesh.frameCount = 1;
	mesh.vertexCount = 4;
	mesh.frames = {{{0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0}, {0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1}}};
	mesh.texCoords = {0.f, 0.f, 0.5f, 0.f, 0.5f, 0.5f, 0.f, 0.5f};
	mesh.indices = {0, 1, 2, 0, 2, 3};
	return mesh;
}
} // namespace

TEST_CASE(
	"building-detail-textures: one detail over both faces splits no vertex, and knows the texture's way along it"
) {
	Md3Mesh mesh = square();
	DetailMap map; // a picture is 2 wide and 4 high here: u = x / 2, v = y / 4
	map.corners = {0, 0, 3, 0.5f, 0, 3, 0.5f, 0.25f, 3, 0, 0, 3, 0.5f, 0.25f, 3, 0, 0.25f, 3};
	const std::vector<float> out = splitForDetail(mesh, map);
	CHECK(mesh.vertexCount == 4);
	REQUIRE(out.size() == std::size_t{4} * DetailMap::FLOATS);
	for (std::size_t i = 0; i < 4; i++) {
		const float* v = &out[i * DetailMap::FLOATS];
		CHECK(v[2] == 3.f);
		CHECK(v[3] == doctest::Approx(1.f)); // a whole picture along u: 2 m, the texture's u 1 on
		CHECK(v[4] == doctest::Approx(0.f));
		CHECK(v[5] == doctest::Approx(0.f));
		CHECK(v[6] == doctest::Approx(2.f));
		CHECK(v[7] == 0.f); // the whole square, both triangles
		CHECK(v[8] == 0.f);
		CHECK(v[9] == 0.5f);
		CHECK(v[10] == 0.25f);
	}
}

TEST_CASE("building-detail-textures: a vertex two details share is split, its place, normal and texture kept") {
	Md3Mesh mesh = square();
	const Md3Mesh before = mesh;
	DetailMap map;
	map.corners = {0, 0, 3, 1, 0, 3, 1, 1, 3, 0, 0, 5, 1, 1, 5, 0, 1, 5};
	const std::vector<float> out = splitForDetail(mesh, map);
	CHECK(mesh.vertexCount == 6);
	CHECK(out.size() == std::size_t{6} * DetailMap::FLOATS);
	CHECK(mesh.texCoords.size() == 12);
	REQUIRE(mesh.indices.size() == before.indices.size());
	for (std::size_t i = 0; i < mesh.indices.size(); i++) {
		CHECK(
			mesh.Vertex(0, static_cast<int>(mesh.indices[i])) == before.Vertex(0, static_cast<int>(before.indices[i]))
		);
		CHECK(out[std::size_t{mesh.indices[i]} * DetailMap::FLOATS + 2] == (i < 3 ? 3.f : 5.f));
	}
}

TEST_CASE("building-detail-textures: a triangle whose back can be seen is drawn from both sides, next to its own") {
	Md3Mesh mesh = square();
	DetailMap map;
	map.corners = {0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 1};
	map.backs = {1, 0};
	REQUIRE_FALSE(splitForDetail(mesh, map).empty());
	REQUIRE(mesh.indices.size() == 9);
	CHECK(mesh.indices[3] == mesh.indices[0]);
	CHECK(mesh.indices[4] == mesh.indices[2]);
	CHECK(mesh.indices[5] == mesh.indices[1]);
	CHECK(mesh.indices[6] == mesh.indices[0]);
	mesh = square();
	map.backs = {1, 1}; // open: drawn from both sides as a whole
	CHECK_FALSE(map.closed());
	REQUIRE_FALSE(splitForDetail(mesh, map).empty());
	CHECK(mesh.indices.size() == 6);
}

TEST_CASE("building-detail-textures: a map of another mesh is refused, the mesh left alone") {
	Md3Mesh mesh = square();
	DetailMap map;
	map.corners = {0, 0, 3, 1, 0, 3, 1, 1, 3};
	CHECK(splitForDetail(mesh, map).empty());
	CHECK(mesh.vertexCount == 4);
}

TEST_CASE("building-detail-textures: the shipped maps fit their models") {
	Paths::enterRootDir();
	int maps = 0;
	for (const auto& file : std::filesystem::recursive_directory_iterator(MEDIA_DIR "models/decor")) {
		if (file.path().extension() != ".detail")
			continue;
		const std::string path = file.path().string();
		CAPTURE(path);
		maps++;
		Md3Mesh mesh;
		DetailMap map;
		REQUIRE(mesh.Load((path.substr(0, path.size() - 7) + ".md3").c_str()));
		REQUIRE(map.Load(path.c_str()));
		const std::size_t corners = mesh.indices.size();
		CHECK_FALSE(splitForDetail(mesh, map).empty());
		CHECK(map.backs.size() == corners / 3);
		CHECK(
			mesh.indices.size() ==
			corners + (map.closed() ? 3 * static_cast<std::size_t>(std::ranges::count(map.backs, 1)) : 0)
		);
		// The seen backs are worked out on one frame: more of them (a mill's sails) only for closed bodies, no back
		// seen.
		CHECK((mesh.frameCount == 1 || std::ranges::count(map.backs, 1) == 0));
		bool known = true;
		for (std::size_t i = 2; i < map.corners.size(); i += 3)
			known &= map.corners[i] >= 0.f && map.corners[i] < static_cast<float>(DetailMap::LAYERS);
		CHECK(known);
		for (const DetailMap::Row& row : map.rows) {
			CHECK(row.mean > 0.f);
			CHECK(row.gain == doctest::Approx(1.f).epsilon(0.25));
		}
	}
	CHECK(maps >= 3);
}

TEST_CASE("windmill-sails: the sails go round evenly, the last frame on into the first") {
	Paths::enterRootDir();
	for (const char* name : {"windmill_sails", "windmill_post_sails"}) {
		CAPTURE(name);
		Md3Mesh mesh;
		REQUIRE(mesh.Load((std::string(MEDIA_DIR "models/decor/buildings/") + name + ".md3").c_str()));
		// The farthest any corner goes from each frame to the next one the game blends to.
		std::vector<float> steps;
		for (std::size_t f = 0; f < mesh.frames.size(); f++) {
			const std::vector<float>& a = mesh.frames[f].v;
			const std::vector<float>& b = mesh.frames[(f + 1) % mesh.frames.size()].v;
			float farthest = 0.f;
			for (std::size_t i = 0; i + 2 < a.size(); i += 3)
				farthest = std::max(farthest, std::hypot(b[i] - a[i], b[i + 1] - a[i + 1], b[i + 2] - a[i + 2]));
			steps.push_back(farthest);
		}
		REQUIRE(steps.size() > 1);
		CHECK(steps.front() > 0.1f);
		for (const float step : steps)
			CHECK(step == doctest::Approx(steps.front()).epsilon(0.05));
	}
}

TEST_CASE("building-detail-textures: one channel alone takes half of BC5's bytes, the same blocks") {
	std::vector<std::uint8_t> pixels;
	for (int i = 0; i < 64; i++)
		pixels.insert(pixels.end(), {static_cast<std::uint8_t>(4 * i), 7, 9});
	const std::vector<Bc5::Level> two = Bc5::encode(pixels.data(), 8, 8, 3),
								  one = Bc5::encode(pixels.data(), 8, 8, 3, 1);
	REQUIRE(one.size() == two.size());
	CHECK(one[0].blocks.size() == 32);
	for (std::size_t block = 0; block < 4; block++)
		for (std::size_t i = 0; i < 8; i++)
			CHECK(one[0].blocks[8 * block + i] == two[0].blocks[16 * block + i]);
}
