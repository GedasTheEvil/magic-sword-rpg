// Skinned models (plan skeletal-models): the .glb loader, its poses, the normalization from a posed frame 0, the
// attachment point on a named joint and LoadClips taking a .glb before the MD3 files. The fixture:
// tests/unit/data/make_glb_fixture.py.
#include "../../external/doctest/doctest.h"
#include "../../src/model/model_info.h"
#include "../../src/model/skinned_mesh.h"
#include <array>
#include <cmath>
#include <vector>

namespace {
const char* const FIXTURE = "tests/unit/data/skin.glb";
// LoadClips' name for it: media/models/<name>.glb.
const char* const FIXTURE_NAME = "../../tests/unit/data/skin";

std::array<float, 3> vertexOf(const std::vector<float>& v, size_t i) { return {v[i * 3], v[i * 3 + 1], v[i * 3 + 2]}; }

void checkNear(const std::array<float, 3>& got, const std::array<float, 3>& want) {
	for (size_t k = 0; k < 3; k++)
		CHECK(got[k] == doctest::Approx(want[k]).epsilon(1e-5));
}
} // namespace

TEST_CASE("a clip's animation name in a .glb comes from its MD3 file suffix") {
	CHECK(SkinClipName("") == "base");
	CHECK(SkinClipName("_att") == "att");
	CHECK(SkinClipName("_att_ranged") == "att_ranged");
}

TEST_CASE("a skinned .glb loads its mesh, its joints parent first and its clips one pose a frame") {
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(FIXTURE));
	CHECK(mesh.vertexCount == 3);
	CHECK(mesh.TriangleCount() == 1);
	REQUIRE(mesh.JointCount() == 2);
	CHECK(mesh.jointNames[0] == "root"); // listed second in the file, its parent first here
	CHECK(mesh.parents[0] == -1);
	CHECK(mesh.parents[1] == 0);
	CHECK(mesh.JointIndex("hand.R") == 1);
	CHECK(mesh.JointIndex("tail") == -1);
	// The joint indices of the vertices follow the new order.
	CHECK(mesh.joints[0] == 0);
	CHECK(mesh.joints[4] == 1);
	REQUIRE(mesh.clips.size() == 2);
	CHECK(mesh.clips[static_cast<size_t>(mesh.ClipIndex("base"))].frames == 2);
	CHECK(mesh.clips[static_cast<size_t>(mesh.ClipIndex("att"))].frames == 3);
	CHECK(mesh.ClipIndex("die") == -1);
	CHECK_FALSE(SkinnedMesh{}.Load("tests/unit/data/no-such.glb"));
}

TEST_CASE("a .glb whose material is alphaMode MASK loads with its cutoff (plan mpfb-brows-walkers)") {
	SkinnedMesh plain, cards;
	REQUIRE(plain.Load(FIXTURE));
	CHECK(plain.alphaCutoff < 0.f); // no material: opaque, the alpha a metal mask
	REQUIRE(cards.Load("tests/unit/data/skin_mask.glb"));
	CHECK(cards.alphaCutoff == doctest::Approx(0.4f));
	CHECK(cards.vertexCount == 3);
}

TEST_CASE("a vertex is skinned by its joints' weights at a known pose") {
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(FIXTURE));
	const int base = mesh.ClipIndex("base");
	const int att = mesh.ClipIndex("att");
	// Frame 0 of base is the bind pose.
	checkNear(vertexOf(mesh.Posed(base, 0), 2), {0.5f, 1.f, 0.f});
	// The hand turned 90 degrees: its vertex stays at the joint, the half-weighted one goes halfway.
	const std::vector<float> turned = mesh.Posed(base, 1);
	checkNear(vertexOf(turned, 1), {0.f, 1.f, 0.f});
	checkNear(vertexOf(turned, 2), {0.25f, 1.25f, 0.f});
	// The root carries all of them.
	const std::vector<float> moved = mesh.Posed(att, 2);
	checkNear(vertexOf(moved, 0), {3.f, 0.f, 0.f});
	checkNear(vertexOf(moved, 2), {3.5f, 1.f, 0.f});
}

TEST_CASE("a pose between two frames turns its joints by slerp") {
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(FIXTURE));
	std::vector<Mat4f> joints;
	mesh.JointMatrices(mesh.ClipIndex("base"), 0, 1, 0.5f, joints);
	const Mat4f& hand = joints[1];
	const float half = std::sqrt(0.5f);
	CHECK(hand[0] == doctest::Approx(half)); // 45 degrees: the x axis halfway to y, still unit length
	CHECK(hand[1] == doctest::Approx(half));
	CHECK(hand[2] == doctest::Approx(0.f));
}

TEST_CASE("an attachment follows its named joint") {
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(FIXTURE));
	std::vector<Mat4f> joints;
	mesh.JointMatrices(mesh.ClipIndex("att"), 1, 1, 0.f, joints);
	const Mat4f& hand = joints[static_cast<size_t>(mesh.JointIndex("hand.R"))];
	checkNear(TransformPoint(hand, {0.f, 0.f, 0.f}), {2.f, 1.f, 0.f}); // the root at x 2, the hand one up
	checkNear(TransformPoint(hand, {0.f, 0.5f, 0.f}), {2.f, 1.5f, 0.f}); // a held item's tip along the hand
}

TEST_CASE("the normalization comes from the reference clip's posed frame 0, not the bind pose") {
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(FIXTURE));
	const int att = mesh.ClipIndex("att");
	const ModelNormalization n = mesh.Centrify(att);
	CHECK(n.scale == doctest::Approx(1.f)); // 1 high, 0.5 wide
	CHECK(n.x == doctest::Approx(-1.25f)); // frame 0 spans x 1 .. 1.5; the bind pose would give -0.25
	CHECK(n.y == doctest::Approx(0.f));
	checkNear(vertexOf(mesh.Posed(att, 0), 0), {-0.25f, 0.f, 0.f});
	const auto [bottom, top] = mesh.YRange(att, 0);
	CHECK(bottom == doctest::Approx(0.f));
	CHECK(top == doctest::Approx(1.f));
	CHECK(mesh.HalfXZ(att, 0).first == doctest::Approx(0.25f));
	// Every clip shares it.
	checkNear(vertexOf(mesh.Posed(mesh.ClipIndex("base"), 0), 0), {-1.25f, 0.f, 0.f});
}

TEST_CASE("LoadClips takes a model's .glb before its MD3 files, its clips by name") {
	const ClipFiles files = {
		{ModelState::Attack, "_att", true, true},
		{ModelState::Move, "", true, true},
		{ModelState::Idle, "_idle", false, true}
	};
	ModelInfo info;
	ClipMeshes meshes;
	REQUIRE(LoadClips(FIXTURE_NAME, files, info, &meshes));
	REQUIRE(meshes.skinned != nullptr);
	CHECK(info.reference == ModelState::Attack);
	CHECK(info.Clip(ModelState::Attack).frames == 3);
	CHECK(info.Clip(ModelState::Move).frames == 2);
	CHECK_FALSE(info.Clip(ModelState::Idle).present);
	CHECK(meshes.skinClip[static_cast<size_t>(ModelState::Move)] == meshes.skinned->ClipIndex("base"));
	// Normalized by the reference clip's frame 0: the attack's.
	CHECK(meshes.skinned->normalization.x == doctest::Approx(-1.25f));
	CHECK(info.referenceTop == doctest::Approx(1.f));
	CHECK(info.halfX == doctest::Approx(0.25f));
}

TEST_CASE("LoadClips reads the MD3 files of a model without a .glb") {
	ModelInfo info;
	ClipMeshes meshes;
	REQUIRE(LoadClips("monsters/bat", MONSTER_CLIPS, info, &meshes));
	CHECK(meshes.skinned == nullptr);
	CHECK(meshes.md3[static_cast<size_t>(ModelState::Move)].frameCount == info.Clip(ModelState::Move).frames);
}
