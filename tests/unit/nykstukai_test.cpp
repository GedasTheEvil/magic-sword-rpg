// The nykštukai (plan nykstukai): the family's three tiers, what they carry, one skinned model for all with the clips a
// chase and the smith's fling need.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/model_info.h"
#include "../../src/model/skinned_mesh.h"
#include "../../src/rules/loot.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> read = loadTables(TABLES_DIR, errors);
		REQUIRE(read.has_value());
		return *std::move(read);
	}();
	return t;
}

const MonsterRow& rowOf(const char* id) {
	const MonsterRow* row = tables().monster(id);
	REQUIRE(row != nullptr);
	return *row;
}

constexpr const char* FAMILY[] = {"nykstukas", "nykstukas_fighter", "nykstukas_smith"};

} // namespace

TEST_CASE("nykstukai: one hostile family of three, the wounded flee, each tier worth more, slower than the party") {
	int xp = rowOf("drowned").xp; // the bog cave's dead, their measure
	for (const char* id : FAMILY) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		CHECK(row.family == "nykstukas");
		CHECK(row.temper == Temper::Hostile);
		CHECK(row.nerve != Nerve::Reckless);
		CHECK_FALSE(row.undead);
		CHECK(row.speed < 3.f);
		CHECK(row.xp > xp);
		xp = row.xp;
	}
	CHECK(rowOf("nykstukas").nerve == Nerve::Coward);
	CHECK(rowOf("nykstukas_fighter").armour > rowOf("nykstukas_smith").armour);
}

TEST_CASE("nykstukai: the smith alone throws, sparks of fire") {
	CHECK(rowOf("nykstukas_smith").casts());
	CHECK(rowOf("nykstukas_smith").shotType == DamageType::Fire);
	CHECK(rowOf("nykstukas_smith").shotRange > rowOf("nykstukas_smith").reach);
	CHECK(rowOf("nykstukas").shotRange == 0.f);
	CHECK(rowOf("nykstukas_fighter").shotRange == 0.f);
}

TEST_CASE("nykstukai: each carries its own find now and then: garnets, foreign coins") {
	const std::pair<const char*, const char*> finds[] =
		{{"nykstukas", "rough_garnet"}, {"nykstukas_fighter", "foreign_coins"}, {"nykstukas_smith", "garnet"}};
	Rng rng(7);
	for (const auto& [id, find] : finds) {
		CAPTURE(id);
		int found = 0;
		for (int k = 0; k < 400; k++) {
			const std::string item = rollLoot(tables(), rowOf(id), rng);
			CHECK((item.empty() || item == find));
			found += item.empty() ? 0 : 1;
		}
		CHECK(found > 60);
		CHECK(found < 240);
		CHECK(tables().item(find)->value > 0);
	}
}

TEST_CASE("nykstukai: one model, its gear cut out by the texture's alpha, with a run and the fling") {
	for (const char* id : FAMILY)
		CHECK(rowOf(id).model == "nykstukas");
	CHECK(rowOf("nykstukas_fighter").texture != rowOf("nykstukas").texture);
	CHECK(rowOf("nykstukas_smith").texture != rowOf("nykstukas_fighter").texture);
	ModelInfo info;
	REQUIRE(LoadClips("monsters/nykstukas", clipFiles(rowOf("nykstukas").clips), info));
	CHECK(info.Clip(ModelState::Run).present);
	CHECK(info.Clip(ModelState::AttackRanged).present);
	CHECK(info.Clip(ModelState::Idle).present);
	SkinnedMesh mesh;
	REQUIRE(mesh.Load(Paths::find(MEDIA_DIR "models/monsters", "nykstukas.glb").c_str()));
	CHECK(mesh.alphaCutoff > 0.f);
}
