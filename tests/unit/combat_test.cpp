// The fight's rules (plan monster-combat, design.md Combat): MM7's hit chance and its clamp, the dice, a blow or a shot
// by the distance, the damage with the might bonus, recovery and the speed bonus, a kill's experience to each
// able to fight, who a monster bites, the whole party down and its waking. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/item.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/rest.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>
#include <array>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

const Tables& T() { return shipped().tables; }
const PartyTables& P() { return shipped().party; }

// The default party with its starting items in the grids.
Party fitted() {
	Party party = defaultParty(P());
	std::vector<std::string> errors;
	giveStartingItems(T(), P(), TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	return party;
}

void wear(Character& c, const char* id, Slot slot) { c.doll[static_cast<size_t>(slot)] = foundItem(T(), id); }

} // namespace

TEST_CASE("combat: MM7's hit chance, clamped to 5 and 95 %") {
	CHECK(hitChance(0, 0) == doctest::Approx(0.95f)); // 5 / 5: clamped
	CHECK(hitChance(10, 25) == doctest::Approx(25.f / 50.f));
	CHECK(hitChance(5, 15) == doctest::Approx(15.f / 30.f));
	CHECK(hitChance(0, 500) == doctest::Approx(0.05f)); // clamped
	CHECK(hitChance(-3, 5) == hitChance(0, 5)); // a negative attack counts as 0
}

TEST_CASE("combat: dice roll within their range") {
	Rng rng(7);
	const Dice d{2, 6, 1};
	bool low = false, high = false;
	for (int i = 0; i < 2000; i++) {
		const int r = rollDice(d, rng);
		REQUIRE(r >= d.min());
		REQUIRE(r <= d.max());
		low = low || r == d.min();
		high = high || r == d.max();
	}
	CHECK(low);
	CHECK(high);
	CHECK(rollDice(Dice{0, 0, 5}, rng) == 5);
}

TEST_CASE("combat: a blow in reach, a shot with a bow, else nothing") {
	Character c = fitted().members[0];
	CHECK(chooseBlow(T(), c, 1.f, 1.5f) == Blow::Melee);
	CHECK(chooseBlow(T(), c, 2.6f, 2.8f) == Blow::Melee); // as far as the monster bites
	CHECK(chooseBlow(T(), c, 10.f, 1.5f) == Blow::None); // no bow
	wear(c, "bow", Slot::Ranged);
	CHECK(chooseBlow(T(), c, 10.f, 1.5f) == Blow::Shot);
	CHECK(chooseBlow(T(), c, CombatTuning::SHOT_RANGE + 1.f, 1.5f) == Blow::None);
}

TEST_CASE("combat: damage is the weapon's dice, its bonus and the might bonus, a shot's without might") {
	Character darius = fitted().members[0]; // might 25 (+5)
	wear(darius, "sword", Slot::MainHand); // 3d3 +4
	const int might = meleeAttack(T(), P(), darius).might;
	REQUIRE(might > 0);
	Rng rng(3);
	for (int i = 0; i < 300; i++) {
		const int d = rollBlowDamage(T(), P(), darius, Blow::Melee, rng);
		REQUIRE(d >= 3 + 4 + might);
		REQUIRE(d <= 9 + 4 + might);
	}
	wear(darius, "bow", Slot::Ranged); // 1d6, no might
	for (int i = 0; i < 300; i++) {
		const int d = rollBlowDamage(T(), P(), darius, Blow::Shot, rng);
		REQUIRE(d >= 1);
		REQUIRE(d <= 6);
	}
	CHECK(blowAttack(T(), P(), darius, Blow::Melee) == meleeAttack(T(), P(), darius).bonus());
	CHECK(blowAttack(T(), P(), darius, Blow::Shot) == rangedAttack(T(), P(), darius).bonus());
}

TEST_CASE("enchant-weapon-damage: a weapon of Fire adds its fire dice, of Frost water; unidentified none") {
	Character c = fitted().members[0];
	Item sword = foundItem(T(), "sword", "of_fire");
	REQUIRE(!sword.identified);
	c.doll[static_cast<size_t>(Slot::MainHand)] = sword;
	Rng rng(5);
	CHECK(rollEnchantmentDamage(T(), c, Blow::Melee, rng).empty()); // its magic is off
	c.doll[static_cast<size_t>(Slot::MainHand)].identified = true;
	bool low = false, high = false;
	for (int i = 0; i < 300; i++) {
		const std::vector<DamagePart> parts = rollEnchantmentDamage(T(), c, Blow::Melee, rng);
		REQUIRE(parts.size() == 1);
		REQUIRE(parts[0].type == DamageType::Fire);
		REQUIRE(parts[0].amount >= 1);
		REQUIRE(parts[0].amount <= 6); // 1d6
		low = low || parts[0].amount == 1;
		high = high || parts[0].amount == 6;
	}
	CHECK(low);
	CHECK(high);
	CHECK(rollEnchantmentDamage(T(), c, Blow::Shot, rng).empty()); // the sword is not in the shot
	Item bow = foundItem(T(), "bow", "of_frost");
	bow.identified = true;
	c.doll[static_cast<size_t>(Slot::Ranged)] = bow;
	const std::vector<DamagePart> shot = rollEnchantmentDamage(T(), c, Blow::Shot, rng);
	REQUIRE(shot.size() == 1);
	CHECK(shot[0].type == DamageType::Water);
	wear(c, "sword", Slot::MainHand); // plain
	CHECK(rollEnchantmentDamage(T(), c, Blow::Melee, rng).empty());
}

TEST_CASE("combat: recovery is the weapon's less the speed bonus, at least 30 % of it") {
	Character c = fitted().members[0];
	wear(c, "sword", Slot::MainHand);
	const ItemRow& sword = *T().item("sword");
	const int speed = attributeBonus(P(), currentAttribute(T(), c, Attribute::Speed));
	CHECK(
		recoverySeconds(T(), P(), c, Blow::Melee) ==
		doctest::Approx(sword.recovery * (1.f - CombatTuning::SPEED_POINT * static_cast<float>(speed)))
	);
	c.doll[static_cast<size_t>(Slot::MainHand)] = {};
	CHECK(recoverySeconds(T(), P(), c, Blow::Melee) > 0.f); // the fist's
	c.attributes[static_cast<size_t>(Attribute::Speed)] = 500; // the table's top bonus: shorter, never below the floor
	const float fast = recoverySeconds(T(), P(), c, Blow::Melee);
	CHECK(fast < CombatTuning::UNARMED_RECOVERY);
	CHECK(fast >= CombatTuning::UNARMED_RECOVERY * CombatTuning::MIN_RECOVERY);
}

TEST_CASE("monster-resistances: a resistance is the share of the damage ignored, rounded down") {
	CHECK(resistedDamage(9, 0) == 9);
	CHECK(resistedDamage(9, 50) == 4);
	CHECK(resistedDamage(10, 50) == 5);
	CHECK(resistedDamage(9, IMMUNE) == 0);
	CHECK(resistedDamage(0, 50) == 0);
	CHECK(resistedDamage(1, 99) == 0);
	CHECK(resistedDamage(9, -50) == 13); // a weakness (plan bog-dead)
	CHECK(resistedDamage(9, WEAKEST) == 18);
	MonsterRow ooze;
	ooze.resist[static_cast<size_t>(DamageType::Physical)] = IMMUNE;
	CHECK(immune(ooze, DamageType::Physical));
	CHECK(!immune(ooze, DamageType::Fire));
	CHECK(resistedDamage(ooze, DamageType::Physical, 12) == 0);
	CHECK(resistedDamage(ooze, DamageType::Fire, 12) == 12);
}

TEST_CASE("combat: a monster's recovery comes from its speed") {
	const MonsterRow& rat = *T().monster("rat");
	const MonsterRow& bat = *T().monster("bat");
	CHECK(monsterRecovery(bat) < monsterRecovery(rat)); // faster
	MonsterRow still = rat;
	still.speed = 0.f;
	CHECK(monsterRecovery(still) == CombatTuning::MONSTER_RECOVERY_MAX);
}

TEST_CASE("kill-experience-minimum: each one able to fight gets the whole xp, never divided") {
	Party party = fitted();
	party.members[1].conditions.set(static_cast<size_t>(Condition::Unconscious));
	party.members[2].conditions.set(static_cast<size_t>(Condition::Paralysed));
	const std::int64_t before0 = party.members[0].experience, before1 = party.members[1].experience;
	const std::array<int, PARTY_SIZE> got = giveKillExperience(P(), party, 31);
	CHECK(got == std::array<int, PARTY_SIZE>{31, 0, 0, 31});
	CHECK(party.members[0].experience == before0 + 31);
	CHECK(party.members[1].experience == before1);
	CHECK(giveKillExperience(P(), party, 1) == std::array<int, PARTY_SIZE>{1, 0, 0, 1});
	CHECK(party.members[0].experience == before0 + 32);
}

TEST_CASE("combat: a monster bites only those able to fight; none: the party is down") {
	Party party = fitted();
	for (int i : {0, 1, 3})
		party.members[static_cast<size_t>(i)].conditions.set(static_cast<size_t>(Condition::Unconscious));
	Rng rng(5);
	for (int i = 0; i < 50; i++)
		REQUIRE(pickVictim(P(), party, rng) == 2);
	CHECK_FALSE(partyDown(P(), party));
	loseHealth(party.members[2], party.members[2].health); // 0: unconscious
	CHECK(pickVictim(P(), party, rng) == -1);
	CHECK(partyDown(P(), party));
}

TEST_CASE("combat: the party wakes with 1 health each, the dead too, half its gold lost") {
	Party party = fitted();
	party.gold = 101;
	loseHealth(party.members[0], 1000); // dead
	loseHealth(party.members[1], party.members[1].health); // unconscious
	wakeParty(party);
	for (const Character& c : party.members) {
		CHECK(c.health == 1);
		CHECK(ableToFight(P(), c));
	}
	CHECK(party.gold == 50);
}

// --- A weak character does half damage (plan weak-half-damage) ---

namespace {
void weaken(Character& c) { c.conditions.set(static_cast<size_t>(Condition::Weak)); }
} // namespace

TEST_CASE("weak-half-damage: weak deals half, rounded down, at least 1 of what was at least 1") {
	Character c;
	CHECK(dealtDamage(c, 7) == 7);
	weaken(c);
	CHECK(dealtDamage(c, 8) == 4);
	CHECK(dealtDamage(c, 7) == 3);
	CHECK(dealtDamage(c, 2) == 1);
	CHECK(dealtDamage(c, 1) == 1);
	CHECK(dealtDamage(c, 0) == 0);
}

TEST_CASE("weak-half-damage: a weak one's blow, shot, enchantment and oil are half of the fit one's rolls") {
	Party party = fitted();
	Character fit = party.members[0];
	wear(fit, "sword", Slot::MainHand);
	wear(fit, "bow", Slot::Ranged);
	fit.doll[static_cast<size_t>(Slot::MainHand)] = foundItem(T(), "sword", "of_fire");
	fit.doll[static_cast<size_t>(Slot::MainHand)].identified = true;
	fit.doll[static_cast<size_t>(Slot::Ranged)].coat = {DamageType::Poison, 5, 1e9, true}; // a wasting oil's drain
	Character weak = fit;
	weaken(weak);
	for (unsigned seed = 1; seed < 30; seed++) {
		for (const Blow blow : {Blow::Melee, Blow::Shot}) {
			Rng a(seed), b(seed);
			const int full = rollBlowDamage(T(), P(), fit, blow, a);
			CHECK(rollBlowDamage(T(), P(), weak, blow, b) == std::max(1, full / 2));
			const std::vector<DamagePart> parts = rollEnchantmentDamage(T(), fit, blow, a);
			const std::vector<DamagePart> halved = rollEnchantmentDamage(T(), weak, blow, b);
			REQUIRE(parts.size() == 1);
			REQUIRE(halved.size() == 1);
			CHECK(halved[0].amount == std::max(1, parts[0].amount / 2));
			CHECK(halved[0].drain == parts[0].drain);
		}
	}
}

TEST_CASE("weak-half-damage: the Stats page shows the halved damage, lowered, and says why") {
	Party party = fitted();
	Character c = party.members[0];
	wear(c, "sword", Slot::MainHand);
	wear(c, "bow", Slot::Ranged);
	const Attack melee = meleeAttack(T(), P(), c), shot = rangedAttack(T(), P(), c);
	CHECK(statLine(T(), P(), c, StatRow::Damage).tone == StatTone::Plain);
	CHECK(statInfo(T(), P(), c, StatRow::Damage).find("weak") == std::string::npos);
	weaken(c);
	for (const auto& [row, a] : {std::pair{StatRow::Damage, melee}, std::pair{StatRow::ShootDamage, shot}}) {
		const StatLine line = statLine(T(), P(), c, row);
		CHECK(
			line.value ==
			std::to_string(dealtDamage(c, a.damageMin)) + " - " + std::to_string(dealtDamage(c, a.damageMax))
		);
		CHECK(line.value != std::to_string(a.damageMin) + " - " + std::to_string(a.damageMax));
		CHECK(line.tone == StatTone::Down);
		CHECK(statInfo(T(), P(), c, row).find("Halved: weak") != std::string::npos);
	}
}

TEST_CASE("weak-half-damage: a heal is unchanged; Cure Weakness and a rest bring the full damage back") {
	Party party = fitted();
	const SpellRow* heal = T().spell("heal");
	const SpellRow* cure = T().spell("cure_weakness");
	REQUIRE(heal != nullptr);
	REQUIRE(cure != nullptr);
	auto healed = [&](bool weak) {
		Party p = party;
		p.members[1].health = 1;
		if (weak)
			weaken(p.members[0]);
		Rng rng(5);
		REQUIRE(castOnParty(T(), P(), p, 0, 1, *heal, 0.0, rng, SkillLevel{2, Rank::Normal}).worked);
		return p.members[1].health;
	};
	CHECK(healed(true) == healed(false));
	Character& c = party.members[1];
	weaken(c);
	Rng rng(5);
	REQUIRE(castOnParty(T(), P(), party, 0, 1, *cure, 0.0, rng, SkillLevel{2, Rank::Normal}).worked);
	CHECK(dealtDamage(c, 8) == 8);
	weaken(c);
	rested(party);
	CHECK(dealtDamage(c, 8) == 8);
}
