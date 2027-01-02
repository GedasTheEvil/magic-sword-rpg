// The walkers' hands (plan villager-hands): every shipped villager model has hands with fingers, a right hand that
// opens and closes, and, but for children and clerics, something in it to strike with.
#include "../../external/doctest/doctest.h"
#include "../../src/model/skinned_mesh.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {
const std::set<std::string> UNARMED = {"boy_1", "boy_2", "girl_1", "monk_1", "monk_2", "slav_priest_1", "vaidilute_1"};

// The joint that moves vertex v most.
const std::string& mainJoint(const SkinnedMesh& m, size_t v) {
	const auto first = m.weights.begin() + static_cast<std::ptrdiff_t>(v * SkinnedMesh::WEIGHTS);
	const auto k = static_cast<size_t>(std::max_element(first, first + SkinnedMesh::WEIGHTS) - first);
	return m.jointNames[m.joints[v * SkinnedMesh::WEIGHTS + k]];
}

bool inHand(const std::string& joint, char side) {
	return joint.back() == side &&
		   (joint.starts_with("wrist") || joint.starts_with("finger") || joint.starts_with("metacarpal"));
}

int handTriangles(const SkinnedMesh& m, char side) {
	int n = 0;
	for (size_t i = 0; i + 2 < m.indices.size(); i += 3)
		n += inHand(mainJoint(m, m.indices[i]), side) ? 1 : 0;
	return n;
}

// The widest angle (radians) between the joint's pose in frame 0 of two clips.
float turned(const SkinnedMesh& m, const std::string& joint, const std::string& clipA, const std::string& clipB) {
	const auto j = static_cast<size_t>(m.JointIndex(joint));
	std::array<std::array<float, 4>, 2> q{};
	for (const SkinClip& c : m.clips) {
		if (c.name == clipA)
			q[0] = c.poses[j].r;
		if (c.name == clipB)
			q[1] = c.poses[j].r;
	}
	float dot = 0.f;
	for (size_t k = 0; k < 4; k++)
		dot += q[0][k] * q[1][k];
	return 2.f * std::acos(std::min(1.f, std::abs(dot)));
}
} // namespace

TEST_CASE(
	"villager-hands: every walker has fingers, closes the right hand to strike, and is armed unless a child or a cleric"
) {
	int models = 0;
	for (const auto& file : std::filesystem::recursive_directory_iterator("media/models/villagers")) {
		if (file.path().extension() != ".glb")
			continue;
		const std::string name = file.path().stem().string();
		CAPTURE(name);
		SkinnedMesh m;
		REQUIRE(m.Load(file.path().string().c_str()));
		models++;
		CHECK(m.JointCount() <= SkinnedMesh::MAX_JOINTS);
		CHECK(handTriangles(m, 'L') > 400); // 9 to 23 before the plan
		CHECK(handTriangles(m, 'R') > 400);
		REQUIRE(m.JointIndex("finger3-2.R") >= 0);
		CHECK(turned(m, "finger3-2.R", "base", "att") > 0.3f);
		CHECK((m.JointIndex("prop_axe") >= 0) != UNARMED.contains(name)); // the knife, axe, spear; vaidila_1's bowl
	}
	CHECK(models >= 38);
}

TEST_CASE("villager-hands: a villager and a guard hit, an animal bites, unless the verb column says otherwise") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables("content/tables", errors);
	REQUIRE(tables);
	for (const char* id : {"villager", "baltic_guard", "leitis_guard", "order_guard", "slav_guard"}) {
		CAPTURE(id);
		REQUIRE(tables->monster(id) != nullptr);
		CHECK(tables->monster(id)->verb == "hits");
	}
	CHECK(tables->monster("wolf")->verb == "bites");
	CHECK(tables->monster("thief")->verb == "stabs");
}
