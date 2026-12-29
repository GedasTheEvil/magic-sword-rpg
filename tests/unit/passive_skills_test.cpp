// The four passive misc skills (plan passive-skills; MM7's rules): Bodybuilding and Meditation raise the maxima by
// their power times the class's gain, Learning adds to the experience given, Armsmaster adds attack, recovery speed and
// damage by rank. A skill's power is skillPower (character.h). On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/item.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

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

// Darius, the default fighter; Egle, the default sorcerer (casts).
Character darius() { return defaultParty(P()).members[0]; }
Character egle() { return defaultParty(P()).members[3]; }

void know(Character& c, Skill s, int level, Rank rank) { c.skills[static_cast<size_t>(s)] = {level, rank}; }
void wear(Character& c, const char* id, Slot slot) { c.doll[static_cast<size_t>(slot)] = foundItem(T(), id); }

int healthMax(Character& c) {
	updateMaxima(T(), P(), c);
	return c.healthMax;
}

} // namespace

TEST_CASE("passive-skills: Bodybuilding adds power x the class's health gain to the maximum") {
	Character c = darius();
	const ClassRow& row = *P().classRow(c.classId);
	const int gain = row.healthGain;
	CHECK(gain > 0);
	know(c, Skill::Bodybuilding, 0, Rank::Normal);
	const int base = healthMax(c);
	CHECK(bodybuildingBonus(row, c) == 0); // not known
	know(c, Skill::Bodybuilding, 5, Rank::Expert); // power 10: 10 x the gain
	CHECK(bodybuildingBonus(row, c) == 10 * gain);
	CHECK(healthMax(c) == base + 10 * gain);
	know(c, Skill::Bodybuilding, 2, Rank::Normal);
	CHECK(bodybuildingBonus(row, c) == 2 * gain);
	know(c, Skill::Bodybuilding, 2, Rank::Master);
	CHECK(bodybuildingBonus(row, c) == 6 * gain);
	know(c, Skill::Bodybuilding, 2, Rank::Grandmaster);
	CHECK(bodybuildingBonus(row, c) == 10 * gain);
}

TEST_CASE("passive-skills: raising Bodybuilding raises the maximum, not the current health") {
	Character c = darius();
	know(c, Skill::Bodybuilding, 1, Rank::Normal);
	updateMaxima(T(), P(), c);
	c.health = c.healthMax;
	const int was = c.health;
	know(c, Skill::Bodybuilding, 2, Rank::Normal);
	updateMaxima(T(), P(), c);
	CHECK(c.healthMax == was + P().classRow(c.classId)->healthGain);
	CHECK(c.health == was);
}

TEST_CASE("passive-skills: Meditation adds power x the class's mana gain; no mana without casting") {
	Character c = egle();
	const ClassRow& row = *P().classRow(c.classId);
	CHECK(row.manaGain > 0);
	know(c, Skill::Meditation, 0, Rank::Normal);
	updateMaxima(T(), P(), c);
	const int base = c.manaMax;
	CHECK(meditationBonus(row, c) == 0);
	know(c, Skill::Meditation, 3, Rank::Master); // power 9
	CHECK(meditationBonus(row, c) == 9 * row.manaGain);
	updateMaxima(T(), P(), c);
	CHECK(c.manaMax == base + 9 * row.manaGain);
	Character f = darius(); // casts none
	know(f, Skill::Meditation, 3, Rank::Master);
	CHECK(meditationBonus(*P().classRow(f.classId), f) == 0);
	updateMaxima(T(), P(), f);
	CHECK(f.manaMax == 0);
}

TEST_CASE("passive-skills: Learning adds (9 + power) percent, rounded down; unknown: none") {
	Character c = egle();
	know(c, Skill::Learning, 0, Rank::Normal);
	CHECK(learningPercent(c) == 0);
	CHECK(learnedExperience(c, 100) == 100);
	know(c, Skill::Learning, 1, Rank::Normal); // 10 %
	CHECK(learningPercent(c) == 10);
	CHECK(learnedExperience(c, 100) == 110);
	CHECK(learnedExperience(c, 19) == 20); // 1.9 down
	know(c, Skill::Learning, 3, Rank::Expert); // power 6: 15 %
	CHECK(learningPercent(c) == 15);
	know(c, Skill::Learning, 2, Rank::Grandmaster); // power 10: 19 %
	CHECK(learningPercent(c) == 19);
}

TEST_CASE("passive-skills: Learning applies per character to a kill and to a quest reward") {
	Party party = defaultParty(P());
	for (Character& m : party.members) {
		m.conditions.reset();
		m.experience = 0;
		know(m, Skill::Learning, 0, Rank::Normal);
	}
	know(party.members[3], Skill::Learning, 1, Rank::Normal); // +10 %
	const std::array<int, PARTY_SIZE> shares = giveKillExperience(P(), party, 100);
	CHECK(shares == std::array<int, PARTY_SIZE>{100, 100, 100, 110});
	CHECK(party.members[0].experience == 100);
	CHECK(party.members[3].experience == 110);
	CHECK(giveExperience(party.members[3], 200) == 220);
	CHECK(giveExperience(party.members[0], 200) == 200);
}

TEST_CASE("passive-skills: Armsmaster by rank, with a melee weapon, not unarmed") {
	Character c = darius();
	know(c, Skill::Armsmaster, 0, Rank::Normal);
	CHECK(armsmasterAttack(c, true) == 0);
	know(c, Skill::Armsmaster, 3, Rank::Normal);
	CHECK(armsmasterAttack(c, true) == 3);
	CHECK(armsmasterSpeed(c, true) == 0);
	CHECK(armsmasterDamage(c, true) == 0);
	know(c, Skill::Armsmaster, 3, Rank::Expert);
	CHECK(armsmasterAttack(c, true) == 3);
	CHECK(armsmasterSpeed(c, true) == 3);
	CHECK(armsmasterDamage(c, true) == 0);
	know(c, Skill::Armsmaster, 3, Rank::Master);
	CHECK(armsmasterDamage(c, true) == 3);
	know(c, Skill::Armsmaster, 3, Rank::Grandmaster);
	CHECK(armsmasterAttack(c, true) == 6);
	CHECK(armsmasterDamage(c, true) == 6);
	CHECK(armsmasterSpeed(c, true) == 3);
	CHECK(armsmasterAttack(c, false) == 0); // unarmed
	CHECK(armsmasterDamage(c, false) == 0);
	CHECK(armsmasterSpeed(c, false) == 0);
}

TEST_CASE("passive-skills: Armsmaster on the Stats page's attack and damage, melee") {
	Character c = darius();
	know(c, Skill::Armsmaster, 0, Rank::Normal);
	wear(c, "sword", Slot::MainHand);
	const Attack plain = meleeAttack(T(), P(), c);
	know(c, Skill::Armsmaster, 2, Rank::Master);
	const Attack melee = meleeAttack(T(), P(), c);
	CHECK(melee.bonus() == plain.bonus() + 2);
	CHECK(melee.damageMin == plain.damageMin + 2);
	CHECK(melee.damageMax == plain.damageMax + 2);
	// The fist gets nothing.
	Character fist = darius();
	know(fist, Skill::Armsmaster, 2, Rank::Master);
	Character fist0 = darius();
	know(fist0, Skill::Armsmaster, 0, Rank::Normal);
	CHECK(meleeAttack(T(), P(), fist).bonus() == meleeAttack(T(), P(), fist0).bonus());
	CHECK(meleeAttack(T(), P(), fist).damageMax == meleeAttack(T(), P(), fist0).damageMax);
}

TEST_CASE("passive-skills: Armsmaster expert shortens the recovery, within the minimum") {
	Character c = darius();
	wear(c, "sword", Slot::MainHand);
	know(c, Skill::Armsmaster, 0, Rank::Normal);
	const float base = recoverySeconds(T(), P(), c, Blow::Melee);
	know(c, Skill::Armsmaster, 5, Rank::Expert);
	const float quick = recoverySeconds(T(), P(), c, Blow::Melee);
	CHECK(quick < base);
	know(c, Skill::Armsmaster, 200, Rank::Grandmaster); // far past the floor
	const ItemRow& sword = *T().item("sword");
	CHECK(recoverySeconds(T(), P(), c, Blow::Melee) == doctest::Approx(sword.recovery * CombatTuning::MIN_RECOVERY));
	// Unarmed: no gain.
	Character fist = darius();
	know(fist, Skill::Armsmaster, 0, Rank::Normal);
	const float fist0 = recoverySeconds(T(), P(), fist, Blow::Melee);
	know(fist, Skill::Armsmaster, 5, Rank::Expert);
	CHECK(recoverySeconds(T(), P(), fist, Blow::Melee) == fist0);
}

TEST_CASE("armsmaster-melee: at each rank a shot gets nothing of Armsmaster, a sword all of it") {
	for (const Rank rank : {Rank::Normal, Rank::Expert, Rank::Master, Rank::Grandmaster}) {
		CAPTURE(static_cast<int>(rank));
		for (const char* weapon : {"bow", "crossbow"}) {
			CAPTURE(weapon);
			Character c = darius();
			wear(c, weapon, Slot::Ranged);
			know(c, Skill::Armsmaster, 0, Rank::Normal);
			const Attack plain = rangedAttack(T(), P(), c);
			const float recovery = recoverySeconds(T(), P(), c, Blow::Shot);
			REQUIRE(plain.possible);
			know(c, Skill::Armsmaster, 5, rank);
			const Attack shot = rangedAttack(T(), P(), c);
			CHECK(shot.bonus() == plain.bonus());
			CHECK(shot.damageMin == plain.damageMin);
			CHECK(shot.damageMax == plain.damageMax);
			CHECK(recoverySeconds(T(), P(), c, Blow::Shot) == recovery);
		}
		Character c = darius();
		wear(c, "sword", Slot::MainHand);
		know(c, Skill::Armsmaster, 0, Rank::Normal);
		const Attack plain = meleeAttack(T(), P(), c);
		const float recovery = recoverySeconds(T(), P(), c, Blow::Melee);
		know(c, Skill::Armsmaster, 5, rank);
		const Attack blow = meleeAttack(T(), P(), c);
		CHECK(blow.bonus() > plain.bonus());
		CHECK((blow.damageMax > plain.damageMax) == (rank >= Rank::Master));
		CHECK((recoverySeconds(T(), P(), c, Blow::Melee) < recovery) == (rank >= Rank::Expert));
	}
}

TEST_CASE("armsmaster-melee: the Stats page names Armsmaster on Attack and its damage, not on Shoot's") {
	Character c = darius();
	wear(c, "sword", Slot::MainHand);
	wear(c, "bow", Slot::Ranged);
	know(c, Skill::Armsmaster, 5, Rank::Grandmaster);
	const auto says = [&c](StatRow row) { return statInfo(T(), P(), c, row).find("Armsmaster") != std::string::npos; };
	CHECK(says(StatRow::Attack));
	CHECK(says(StatRow::Damage));
	CHECK_FALSE(says(StatRow::Shoot));
	CHECK_FALSE(says(StatRow::ShootDamage));
}
