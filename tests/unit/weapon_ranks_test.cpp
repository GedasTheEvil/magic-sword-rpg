// What the ranks of the weapon and armour skills do (plan weapon-armour-ranks; the table: docs/design.md Party,
// Skills), on the shipped tables: each rank's part at two levels, the hands, the arrows, the cuts in the damage.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/item.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/weapon_ranks.h"
#include "../../src/world/tables.h"
#include <algorithm>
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
const ItemRow& row(const char* id) { return *T().item(id); }
constexpr int at(Slot slot) { return static_cast<int>(slot); }

void know(Character& c, Skill s, int level, Rank rank) { c.skills[static_cast<size_t>(s)] = {level, rank}; }

// Darius, bare, with `skill` at the level and rank.
Character fighter(Skill skill, int level, Rank rank) {
	Character c = defaultParty(P()).members[0];
	c.doll = {};
	c.skills = {};
	know(c, skill, level, rank);
	return c;
}
Character wearing(Character c, const char* id, Slot slot) {
	c.doll[static_cast<size_t>(slot)] = foundItem(T(), id);
	return c;
}

Attack melee(const Character& c) { return meleeAttack(T(), P(), c); }
Attack shot(const Character& c) { return rangedAttack(T(), P(), c); }
int guard(const Character& c) { return armourClass(T(), P(), c).total(); }
float recovery(const Character& c, Blow blow = Blow::Melee) { return recoverySeconds(T(), P(), c, blow); }

struct Weapon {
	Skill skill;
	const char* item;
};
constexpr Weapon WEAPONS[] = {
	{Skill::Sword, "sword"},
	{Skill::Dagger, "dagger"},
	{Skill::Axe, "axe"},
	{Skill::Spear, "spear"},
	{Skill::Mace, "mace"},
	{Skill::Staff, "staff"},
	{Skill::Bow, "bow"},
	{Skill::Crossbow, "crossbow"},
};

} // namespace

TEST_CASE("weapon-armour-ranks: the table's weapon cells at two levels") {
	for (const int L : {4, 10}) {
		CAPTURE(L);
		const auto ranks = [&](Skill s, Rank r) { return weaponRanks(s, {L, r}); };
		CHECK(ranks(Skill::Sword, Rank::Expert).speed == L);
		CHECK(ranks(Skill::Sword, Rank::Master).armour == 0);
		CHECK(ranks(Skill::Sword, Rank::Grandmaster).armour == L);
		CHECK(ranks(Skill::Dagger, Rank::Expert).damage == 0);
		CHECK(ranks(Skill::Dagger, Rank::Master).damage == L);
		CHECK(ranks(Skill::Dagger, Rank::Grandmaster).damage == 2 * L);
		CHECK(ranks(Skill::Axe, Rank::Expert).speed == L);
		CHECK(ranks(Skill::Axe, Rank::Master).damage == L);
		CHECK(ranks(Skill::Axe, Rank::Master).pierce == 0);
		CHECK(ranks(Skill::Axe, Rank::Grandmaster).pierce == 2 * L);
		CHECK(ranks(Skill::Spear, Rank::Expert).damage == L);
		CHECK(ranks(Skill::Spear, Rank::Grandmaster).armour == L);
		CHECK(ranks(Skill::Mace, Rank::Expert).damage == L);
		CHECK(ranks(Skill::Mace, Rank::Master).pierce == 2 * L);
		CHECK(ranks(Skill::Mace, Rank::Grandmaster).damage == 2 * L);
		CHECK(ranks(Skill::Staff, Rank::Expert).armour == L);
		CHECK(ranks(Skill::Staff, Rank::Master).damage == L);
		CHECK(ranks(Skill::Staff, Rank::Grandmaster).damage == 2 * L);
		CHECK(ranks(Skill::Bow, Rank::Expert).speed == L);
		CHECK(ranks(Skill::Bow, Rank::Expert).arrows == 1);
		CHECK(ranks(Skill::Bow, Rank::Master).arrows == 2);
		CHECK(ranks(Skill::Bow, Rank::Grandmaster).damage == L);
		CHECK(ranks(Skill::Crossbow, Rank::Expert).speed == L);
		CHECK(ranks(Skill::Crossbow, Rank::Master).damage == L);
		CHECK(ranks(Skill::Crossbow, Rank::Grandmaster).pierce == 2 * L);
	}
	CHECK(weaponRanks(Skill::Mace, {40, Rank::Master}).pierce == PIERCE_MOST);
	CHECK(piercedArmour(30, 20) == 24);
	CHECK(piercedArmour(30, PIERCE_MOST) == 15);
}

TEST_CASE(
	"weapon-armour-ranks: every weapon's expert and master do something, normal adds its level to the attack alone"
) {
	for (const Weapon& w : WEAPONS) {
		CAPTURE(w.item);
		const ItemRow& item = row(w.item);
		const bool ranged = item.kind == ItemKind::Ranged;
		const Slot slot = ranged ? Slot::Ranged : Slot::MainHand;
		const auto with = [&](int level, Rank rank) { return wearing(fighter(w.skill, level, rank), w.item, slot); };
		const auto attack = [&](const Character& c) { return ranged ? shot(c) : melee(c); };
		const auto changes = [&](Rank rank) {
			const Character a = with(8, static_cast<Rank>(static_cast<int>(rank) - 1)), b = with(8, rank);
			const Attack x = attack(a), y = attack(b);
			const Blow blow = ranged ? Blow::Shot : Blow::Melee;
			return x.damageMin != y.damageMin || x.pierce != y.pierce || x.arrows != y.arrows || guard(a) != guard(b) ||
				   recovery(a, blow) > recovery(b, blow) || offHandWeapon(a, item) != offHandWeapon(b, item) ||
				   takesSlot(a, item, Slot::OffHand) != takesSlot(b, item, Slot::OffHand);
		};
		CHECK(changes(Rank::Expert));
		CHECK(changes(Rank::Master));
		CHECK(changes(Rank::Grandmaster));
		const Attack one = attack(with(1, Rank::Normal)), nine = attack(with(9, Rank::Normal));
		CHECK(nine.bonus() == one.bonus() + 8);
		CHECK(nine.damageMax == one.damageMax);
		CHECK(guard(with(9, Rank::Normal)) == guard(with(1, Rank::Normal)));
	}
}

TEST_CASE("weapon-armour-ranks: a sword's rank shortens the recovery, with Armsmaster never below 30 percent") {
	const Character normal = wearing(fighter(Skill::Sword, 5, Rank::Normal), "sword", Slot::MainHand);
	const Character expert = wearing(fighter(Skill::Sword, 5, Rank::Expert), "sword", Slot::MainHand);
	const float base = row("sword").recovery;
	CHECK(recovery(normal) - recovery(expert) == doctest::Approx(base * 0.1f));
	Character fast = wearing(fighter(Skill::Sword, 30, Rank::Expert), "sword", Slot::MainHand);
	know(fast, Skill::Armsmaster, 30, Rank::Expert);
	CHECK(recovery(fast) == doctest::Approx(base * CombatTuning::MIN_RECOVERY));
}

TEST_CASE("weapon-armour-ranks: a second weapon in the off hand from the dagger's expert and the sword's master") {
	const int off = at(Slot::OffHand);
	Character c = wearing(fighter(Skill::Dagger, 4, Rank::Normal), "dagger", Slot::MainHand);
	know(c, Skill::Sword, 7, Rank::Expert);
	CHECK(canEquip(T(), c, row("dagger"), off) == EquipCheck::WrongSlot);
	CHECK(dollPositionFor(T(), c, row("dagger")) == at(Slot::MainHand));
	know(c, Skill::Dagger, 4, Rank::Expert);
	CHECK(canEquip(T(), c, row("dagger"), off) == EquipCheck::Ok);
	CHECK(dollPositionFor(T(), c, row("dagger")) == off);
	CHECK(canEquip(T(), c, row("sword"), off) == EquipCheck::WrongSlot);
	know(c, Skill::Sword, 7, Rank::Master);
	CHECK(canEquip(T(), c, row("sword"), off) == EquipCheck::Ok);
	CHECK(canEquip(T(), c, row("axe"), off) == EquipCheck::WrongSlot);

	const Attack one = melee(c);
	const float quick = recovery(c);
	REQUIRE(equip(T(), c, foundItem(T(), "sword"), off) == EquipCheck::Ok);
	const Attack two = melee(c);
	CHECK(two.damageMin == one.damageMin + row("sword").damage.min() + row("sword").attack);
	CHECK(two.damageMax == one.damageMax + row("sword").damage.max() + row("sword").attack);
	CHECK(two.bonus() == one.bonus() + row("sword").attack);
	CHECK(recovery(c) > quick); // the slower one's
	CHECK(statInfo(T(), P(), c, StatRow::Damage).contains("Bronze sword in the off hand"));
	// A shield takes its place, a two-handed weapon both.
	know(c, Skill::Shield, 1, Rank::Normal);
	know(c, Skill::Staff, 1, Rank::Normal);
	CHECK(canEquip(T(), c, row("round_shield"), off) == EquipCheck::SlotTaken);
	CHECK(inTheWay(T(), c, row("round_shield"), off) == std::vector<int>{off});
	CHECK(inTheWay(T(), c, row("staff"), at(Slot::MainHand)) == std::vector<int>{at(Slot::MainHand), off});
	// Over a two-handed weapon a second one goes to the main hand.
	c.doll = {};
	c = wearing(c, "staff", Slot::MainHand);
	CHECK(dollPositionFor(T(), c, row("dagger")) == at(Slot::MainHand));
}

TEST_CASE(
	"weapon-armour-ranks: a spear master holds the spear in one hand, with a shield; the staff stays two-handed"
) {
	const int off = at(Slot::OffHand);
	Character c = wearing(fighter(Skill::Spear, 7, Rank::Expert), "spear", Slot::MainHand);
	know(c, Skill::Shield, 1, Rank::Normal);
	CHECK(canEquip(T(), c, row("round_shield"), off) == EquipCheck::SlotTaken);
	know(c, Skill::Spear, 7, Rank::Master);
	CHECK(coveredBy(T(), c, off) == -1);
	REQUIRE(equip(T(), c, foundItem(T(), "round_shield"), off) == EquipCheck::Ok);
	const Item spear = unequip(T(), c, at(Slot::MainHand)); // and the other way round, the shield on first
	CHECK(equip(T(), c, spear, at(Slot::MainHand)) == EquipCheck::Ok);
	know(c, Skill::Staff, 7, Rank::Master);
	CHECK(inTheWay(T(), c, row("staff"), at(Slot::MainHand)) == std::vector<int>{at(Slot::MainHand), off});
}

TEST_CASE("weapon-armour-ranks: the armour skills by rank, the worn piece alone, a broken one nothing") {
	CHECK(armourSkillBonus(Skill::LightArmour, {5, Rank::Normal}) == 5);
	CHECK(armourSkillBonus(Skill::LightArmour, {5, Rank::Expert}) == 7); // rounded down
	CHECK(armourSkillBonus(Skill::Shield, {8, Rank::Master}) == 16);
	CHECK(armourSkillBonus(Skill::HeavyArmour, {8, Rank::Master}) == 12);
	const Character normal = wearing(fighter(Skill::MediumArmour, 7, Rank::Normal), "mail_hauberk", Slot::Body);
	const Character master = wearing(fighter(Skill::MediumArmour, 7, Rank::Master), "mail_hauberk", Slot::Body);
	CHECK(guard(master) == guard(normal) + 7);
	CHECK(guard(fighter(Skill::MediumArmour, 7, Rank::Master)) == guard(fighter(Skill::MediumArmour, 1, Rank::Normal)));

	const auto takes = [](Character c) { return damageCharacter(T(), c, DamageType::Physical, 40); };
	const auto harness = [](Rank rank) {
		return wearing(fighter(Skill::HeavyArmour, 10, rank), "plate_armour", Slot::Body);
	};
	CHECK(takes(harness(Rank::Expert)) == 40);
	CHECK(takes(harness(Rank::Master)) == 30);
	CHECK(takes(harness(Rank::Grandmaster)) == 20);
	CHECK(takes(wearing(fighter(Skill::MediumArmour, 10, Rank::Grandmaster), "mail_hauberk", Slot::Body)) == 26);
	Character broken = harness(Rank::Grandmaster);
	broken.doll[static_cast<size_t>(Slot::Body)].broken = true;
	CHECK(takes(broken) == 40);
	CHECK(damageCharacter(T(), broken, DamageType::Fire, 0) == 0);
	CHECK(statInfo(T(), P(), harness(Rank::Master), StatRow::ArmourClass).contains("25% off physical damage"));

	const Character light = wearing(fighter(Skill::LightArmour, 10, Rank::Grandmaster), "leather_armour", Slot::Body);
	const Character less = wearing(fighter(Skill::LightArmour, 10, Rank::Master), "leather_armour", Slot::Body);
	for (const Resistance r : {Resistance::Fire, Resistance::Air, Resistance::Water, Resistance::Earth})
		CHECK(currentResistance(T(), light, r) == currentResistance(T(), less, r) + 10);
	CHECK(currentResistance(T(), light, Resistance::Poison) == currentResistance(T(), less, Resistance::Poison));

	const Character shield = wearing(fighter(Skill::Shield, 10, Rank::Grandmaster), "round_shield", Slot::OffHand);
	CHECK(missileCut(T(), shield) == 50);
	CHECK(missileCut(T(), wearing(fighter(Skill::Shield, 10, Rank::Master), "round_shield", Slot::OffHand)) == 0);
}

TEST_CASE("weapon-armour-ranks: the blow meets a pierced armour; the damage roll holds the rank's part") {
	Character c = wearing(fighter(Skill::Mace, 10, Rank::Master), "mace", Slot::MainHand);
	CHECK(blowArmour(T(), P(), c, Blow::Melee, 30) == 24);
	CHECK(blowArmour(T(), P(), c, Blow::Shot, 30) == 30); // no bow
	const Attack a = melee(c);
	Rng rng(1);
	int lo = 1000, hi = 0;
	for (int i = 0; i < 500; i++) {
		const int d = rollBlowDamage(T(), P(), c, Blow::Melee, rng);
		lo = std::min(lo, d);
		hi = std::max(hi, d);
	}
	CHECK(lo == a.damageMin);
	CHECK(hi == a.damageMax);
	CHECK(statInfo(T(), P(), c, StatRow::Damage).contains("+10 from the skill's rank"));
	CHECK(statInfo(T(), P(), c, StatRow::Attack).contains("20% of the target's armour"));
}

TEST_CASE("weapon-armour-ranks: the skill's text says each rank's part on a line of its own") {
	for (const Skill s :
		 {Skill::Sword,
		  Skill::Dagger,
		  Skill::Axe,
		  Skill::Spear,
		  Skill::Mace,
		  Skill::Staff,
		  Skill::Bow,
		  Skill::Crossbow,
		  Skill::LightArmour,
		  Skill::MediumArmour,
		  Skill::HeavyArmour,
		  Skill::Shield}) {
		const std::string text = skillText(P().skill(s));
		CAPTURE(text);
		CHECK(text.contains("\nExpert: "));
		CHECK(text.contains("\nMaster: "));
		CHECK(text.contains("\nGrandmaster: "));
	}
}

TEST_CASE("monster-conditions: the mace's and the staff's stun: a percent a level from master, 30 at most, told") {
	const auto with = [](Skill skill, int level, Rank rank, const char* weapon) {
		return melee(wearing(fighter(skill, level, rank), weapon, Slot::MainHand));
	};
	CHECK(with(Skill::Mace, 12, Rank::Expert, "mace").stun == 0);
	CHECK(with(Skill::Mace, 12, Rank::Master, "mace").stun == 12);
	CHECK(with(Skill::Mace, 40, Rank::Master, "mace").stun == STUN_MOST);
	CHECK_FALSE(with(Skill::Mace, 12, Rank::Master, "mace").holds);
	CHECK(with(Skill::Mace, 12, Rank::Grandmaster, "mace").holds);
	CHECK(with(Skill::Staff, 9, Rank::Master, "staff").stun == 9);
	CHECK_FALSE(with(Skill::Staff, 9, Rank::Grandmaster, "staff").holds);
	CHECK(with(Skill::Sword, 12, Rank::Grandmaster, "sword").stun == 0);
	const auto box = [](Rank rank) {
		return statInfo(T(), P(), wearing(fighter(Skill::Mace, 12, rank), "mace", Slot::MainHand), StatRow::Damage);
	};
	CHECK(box(Rank::Master).find("12% of the hits stun for 2 seconds") != std::string::npos);
	CHECK(box(Rank::Grandmaster).find("12% of the hits hold the target for 5 seconds") != std::string::npos);
}
