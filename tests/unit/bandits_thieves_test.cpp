// The bandits and the thieves (plan bandits-thieves): the two families' rows and models, the archer that keeps away,
// the thrown knives, the shout, the poisoned knife, the gold they carry; thieves take none from the party, and killing
// them moves no reputation.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/model_info.h"
#include "../../src/model/skinned_mesh.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/collision.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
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

const PartyTables& partyTables() {
	static const PartyTables t = [] {
		tables(); // the root folder
		std::vector<std::string> errors;
		std::optional<PartyTables> read = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(read.has_value());
		return *std::move(read);
	}();
	return t;
}

const MonsterRow& rowOf(std::string_view id) {
	const MonsterRow* row = tables().monster(id);
	REQUIRE(row != nullptr);
	return *row;
}

constexpr std::array<const char*, 3> BANDITS = {"bandit", "bandit_archer", "bandit_captain"};
constexpr std::array<const char*, 3> THIEVES = {"thief", "thief_cutthroat", "thief_master"};
constexpr std::array<const char*, 6> ALL =
	{"bandit", "bandit_archer", "bandit_captain", "thief", "thief_cutthroat", "thief_master"};

float mean(const Dice& d) { return static_cast<float>(d.min() + d.max()) / 2.f; }

// A flat field of 128 m, the party at its middle, one of them `metres` north of it.
struct Field {
	Region region;
	Party party = defaultParty(partyTables());
	Body body;
	std::vector<Obstacle> decor;
	ModelInfo info;
	FightState fight{3};
	std::vector<std::string> said;
	int whistles = 0;

	Field(const std::string& id, float metres) {
		region.width = region.depth = 64;
		region.heights.assign(64 * 64, 0.f);
		region.surfaces.assign(64 * 64, SurfaceKind::Grass);
		region.text.monsters = {{.id = id, .x = 64.f, .z = 64.f - metres}};
		body.x = body.z = 64.f;
		std::vector<std::string> errors;
		fight.enter(
			MonsterGround(region),
			tables(),
			decor,
			MapState{},
			[this](const MonsterRow&, std::vector<std::string>&) { return &info; },
			errors
		);
		REQUIRE(errors.empty());
	}
	FightParty who() { return {&tables(), &partyTables(), &party, &body, 0.f}; }
	[[nodiscard]] const Monster& it() const { return fight.monsters()[0]; }
	void heal() {
		for (Character& c : party.members)
			c.health = 1000;
	}
	void run(float seconds) {
		const OutdoorGround ground(region);
		for (float t = 0.f; t < seconds; t += 0.02f) {
			fight.update(ground, who(), 0.02f, true);
			for (const FightEvent& e : fight.takeEvents()) {
				if (e.kind == FightEvent::Kind::Message)
					said.push_back(e.text);
				whistles += e.kind == FightEvent::Kind::Notice ? 1 : 0;
			}
		}
	}
	[[nodiscard]] bool heard(const std::string& part) const {
		return std::ranges::any_of(said, [&](const std::string& s) { return s.contains(part); });
	}
};

} // namespace

TEST_CASE("bandits-thieves: two hostile families of three, each tier harder, richer and worth more") {
	for (const auto& family : {BANDITS, THIEVES}) {
		const MonsterRow* last = nullptr;
		for (int k = 0; k < TIERS; k++) {
			const MonsterRow& row = rowOf(family[k]);
			CAPTURE(row.id);
			CHECK(row.family == family[0]);
			CHECK(row.tier == k + 1);
			CHECK(row.temper == Temper::Hostile);
			CHECK_FALSE(row.undead);
			CHECK_FALSE(row.animal);
			CHECK_FALSE(row.shouts.empty());
			CHECK(row.treasureLevel == k + 1);
			if (last != nullptr) {
				CHECK(row.hp > last->hp);
				CHECK(row.xp > last->xp);
				CHECK(mean(row.gold) > mean(last->gold));
			}
			last = &row;
		}
	}
	CHECK(rowOf("bandit_captain").nerve == Nerve::Reckless); // never flees
	for (const char* id : {"bandit", "bandit_archer", "thief", "thief_cutthroat", "thief_master"})
		CHECK(rowOf(id).nerve != Nerve::Reckless);
}

TEST_CASE("bandits-thieves: the thieves are quicker than any bandit, and slower than a party that runs") {
	for (const char* thief : THIEVES) {
		for (const char* bandit : BANDITS)
			CHECK(rowOf(thief).speed > rowOf(bandit).speed);
		CHECK(rowOf(thief).speed < BodyTuning::RUN_SPEED);
	}
}

TEST_CASE(
	"bandits-thieves: people of no land: no walker fights as one of them but their go-between (plan bandit-lair)"
) {
	for (const NpcRow& npc : tables().npcs)
		for (const char* id : ALL)
			CHECK((npc.fights == id) == (npc.id == "kiaune" && std::string(id) == "bandit"));
}

TEST_CASE("bandits-thieves: a model for each family, the gear cut out by the texture, with a run and a shot") {
	for (const auto& family : {BANDITS, THIEVES}) {
		const std::string model = family[0];
		CAPTURE(model);
		for (int k = 0; k < TIERS; k++) {
			CHECK(rowOf(family[k]).model == model);
			CHECK(rowOf(family[k]).texture == family[k]);
		}
		ModelInfo info;
		REQUIRE(LoadClips(("monsters/" + model).c_str(), clipFiles(rowOf(model).clips), info));
		CHECK(info.Clip(ModelState::Run).present);
		CHECK(info.Clip(ModelState::AttackRanged).present);
		CHECK(info.Clip(ModelState::Idle).present);
		SkinnedMesh mesh;
		REQUIRE(mesh.Load(Paths::find(MEDIA_DIR "models/monsters", model + ".glb").c_str()));
		CHECK(mesh.alphaCutoff > 0.f);
	}
}

TEST_CASE("bandits-thieves: the archer waits at his distance and shoots, he does not come nearer") {
	const MonsterRow& archer = rowOf("bandit_archer");
	Field f("bandit_archer", 15.f);
	f.heal();
	f.run(0.1f);
	const float from = f.it().z;
	f.run(12.f);
	CHECK(f.it().z == doctest::Approx(from).epsilon(0.02));
	CHECK((f.heard("Bandit archer hits") || f.heard("Bandit archer misses")));
	CHECK(f.fight.monsters()[0].state != MonsterState::Attack);
	// Out of his range he comes into it, and no farther.
	Field far("bandit_archer", archer.shotRange + 3.f);
	far.heal();
	far.run(10.f);
	const float d = 64.f - far.it().z;
	CHECK(d < archer.shotRange + 2.f);
	CHECK(d > archer.keep);
}

TEST_CASE("bandits-thieves: the archer backs off from a party that comes near, in reach he strikes") {
	const MonsterRow& archer = rowOf("bandit_archer");
	Field f("bandit_archer", 5.f);
	f.heal();
	f.run(8.f);
	CHECK(64.f - f.it().z > archer.keep);
	CHECK(64.f - f.it().z < archer.shotRange);
	Field caught("bandit_archer", 1.5f);
	caught.heal();
	caught.run(0.1f);
	CHECK(caught.it().state == MonsterState::Attack);
}

TEST_CASE("bandits-thieves: the master throws a knife from afar and comes nearer") {
	const MonsterRow& master = rowOf("thief_master");
	CHECK(master.missile == "dagger");
	CHECK_FALSE(master.casts());
	CHECK(master.keep == 0.f);
	Field f("thief_master", 12.f);
	f.heal();
	bool flew = false;
	for (int k = 0; k < 60; k++) {
		f.run(0.02f);
		for (const FightState::Missile& m : f.fight.missiles())
			flew = flew || (m.from.monster() && !m.glows());
	}
	CHECK(flew);
	f.run(8.f);
	CHECK(f.it().state == MonsterState::Attack);
}

TEST_CASE("bandits-thieves: one of them shouts, once, when they see the party") {
	for (const char* id : ALL) {
		CAPTURE(id);
		Field f(id, 12.f);
		f.heal();
		f.run(3.f);
		const MonsterRow& row = rowOf(id);
		CHECK(f.whistles == 1);
		CHECK(std::ranges::count_if(f.said, [&](const std::string& s) {
				  return std::ranges::any_of(row.shouts, [&](const std::string& line) {
					  return s == row.name + ": \"" + line + "\"";
				  });
			  }) == 1);
	}
}

TEST_CASE("bandits-thieves: the cutthroat's knife poisons") {
	Field f("thief_cutthroat", 2.f);
	bool ill = false;
	for (int k = 0; k < 120 && !ill; k++) {
		f.heal();
		f.run(0.5f);
		ill = std::ranges::any_of(f.party.members, [](const Character& c) {
			return c.conditions.test(static_cast<size_t>(Condition::Poisoned));
		});
	}
	CHECK(ill);
}

TEST_CASE("bandits-thieves: thieves take no gold from the party, dead they leave their own; no reputation moves") {
	for (const char* id : ALL) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		Field f(id, 2.f);
		f.party.gold = 500;
		int before = 0, after = 0;
		for (int k = 0; k < 20; k++) {
			f.heal();
			f.run(1.f);
			for (const Character& c : f.party.members)
				after += c.health;
			before += 1000 * static_cast<int>(f.party.members.size());
		}
		CHECK(after < before); // it hit
		CHECK(f.party.gold == 500);
		f.fight.killNearest(f.who());
		f.run(2.f);
		REQUIRE(f.it().corpse());
		f.body.x = f.it().x;
		f.body.z = f.it().z + 1.f;
		f.fight.loot(f.who(), 0, 0, [](const ItemRow&) { return ItemCells{1, 1}; });
		CHECK(f.party.gold >= 500 + row.gold.min());
		CHECK(f.party.gold <= 500 + row.gold.max());
		CHECK(f.party.standing.empty());
	}
}
