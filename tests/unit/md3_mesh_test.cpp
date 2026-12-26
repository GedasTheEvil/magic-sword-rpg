#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/worker_pool.h"
#include "../../src/model/md3_mesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <future>
#include <vector>

// Plan faster-loading: the mesh keeps the MD3 indexing. The numbers are those of the corner-per-triangle mesh before.
TEST_CASE("an indexed MD3 mesh measures as the expanded one did") {
	Md3Mesh mesh;
	REQUIRE(mesh.Load(Paths::find(MEDIA_DIR "models/monsters", "egg_cluster.md3").c_str()));
	CHECK(mesh.frameCount == 24);
	CHECK(mesh.TriangleCount() * 3 == 15576);
	CHECK(mesh.vertexCount > 0);
	CHECK(mesh.vertexCount <= 15576);
	CHECK(mesh.texCoords.size() == 2 * static_cast<size_t>(mesh.vertexCount));
	for (const VF& frame : mesh.frames) {
		CHECK(frame.v.size() == 3 * static_cast<size_t>(mesh.vertexCount));
		CHECK(frame.n.size() == 3 * static_cast<size_t>(mesh.vertexCount));
	}
	for (uint32_t i : mesh.indices)
		CHECK(i < static_cast<uint32_t>(mesh.vertexCount));
	// The file's int16 corners times its unit, read apart from the loader.
	const auto near = [](double v) { return doctest::Approx(v).epsilon(1e-5); };
	CHECK(mesh.YRange(0).first == 0.f);
	CHECK(mesh.YRange(0).second == near(31.516158 / 64));
	CHECK(mesh.HalfXZ(0).first == near(28.160353 / 64));
	CHECK(mesh.HalfXZ(0).second == near(26.377122 / 64));
	const XZBox box = mesh.Footprint(0); // plan model-shadows: HalfXZ is the farther side of it
	CHECK(std::max(-box.minX, box.maxX) == mesh.HalfXZ(0).first);
	CHECK(std::max(-box.minZ, box.maxZ) == mesh.HalfXZ(0).second);
	CHECK(box.minX < box.maxX);
	CHECK(box.minZ < box.maxZ);
	CHECK(mesh.YRange(23).first == 0.f);
	CHECK(mesh.YRange(23).second == near(31.557310 / 64));
}

TEST_CASE("the MD3 normal table holds the lat/long formula of every code") {
	const float step = 2.0f * static_cast<float>(M_PI) / 255.0f;
	for (int code = 0; code < 65536; code++) {
		const float azimuth = static_cast<float>(code >> 8) * step;
		const float polar = static_cast<float>(code & 0xFF) * step;
		const float* n = Md3DecodeNormal(static_cast<int16_t>(static_cast<uint16_t>(code)));
		REQUIRE(n[0] == cosf(azimuth) * sinf(polar));
		REQUIRE(n[1] == sinf(azimuth) * sinf(polar));
		REQUIRE(n[2] == cosf(polar));
	}
}

TEST_CASE("the worker pool runs every job and hands back its result") {
	WorkerPool pool(3);
	std::vector<std::future<int>> results;
	for (int i = 0; i < 50; i++)
		results.push_back(pool.Run([i] { return i * i; }));
	for (int i = 0; i < 50; i++)
		CHECK(results[static_cast<size_t>(i)].get() == i * i);
}
