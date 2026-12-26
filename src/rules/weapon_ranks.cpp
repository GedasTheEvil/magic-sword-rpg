#include "weapon_ranks.h"

#include "item.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include <algorithm>

namespace {

// The worn, unbroken item in the slot; null without one.
const ItemRow* wornIn(const Tables& tables, const Character& c, Slot slot) {
	return workingRow(tables, c.doll[static_cast<size_t>(slot)]);
}

} // namespace

WeaponRanks weaponRanks(Skill skill, SkillLevel known) {
	WeaponRanks out;
	const int level = known.level;
	if (level < 1)
		return out;
	const bool expert = known.rank >= Rank::Expert, master = known.rank >= Rank::Master;
	const bool grandmaster = known.rank >= Rank::Grandmaster;
	const int pierce = std::min(PIERCE_MOST, PIERCE_PER_LEVEL * level);
	switch (skill) {
	case Skill::Sword: // master: a second one in the off hand (offHandWeapon)
		out.speed = expert ? level : 0;
		out.armour = grandmaster ? level : 0;
		break;
	case Skill::Dagger: // expert: one in the off hand
		out.damage = grandmaster ? 2 * level : master ? level : 0;
		break;
	case Skill::Axe:
	case Skill::Crossbow:
		out.speed = expert ? level : 0;
		out.damage = master ? level : 0;
		out.pierce = grandmaster ? pierce : 0;
		break;
	case Skill::Spear: // master: in one hand (takesSlot)
		out.damage = expert ? level : 0;
		out.armour = grandmaster ? level : 0;
		break;
	case Skill::Mace:
		out.damage = grandmaster ? 2 * level : expert ? level : 0;
		out.pierce = master ? pierce : 0;
		out.stun = master ? std::min(STUN_MOST, level) : 0;
		out.holds = grandmaster;
		break;
	case Skill::Staff:
		out.armour = expert ? level : 0;
		out.stun = master ? std::min(STUN_MOST, level) : 0;
		out.damage = grandmaster ? 2 * level : master ? level : 0;
		break;
	case Skill::Bow:
		out.speed = expert ? level : 0;
		out.arrows = master ? 2 : 1;
		out.damage = grandmaster ? level : 0;
		break;
	default:
		break;
	}
	return out;
}

int piercedArmour(int armour, int percent) { return armour - armour * std::clamp(percent, 0, 100) / 100; }

int armourSkillBonus(Skill skill, SkillLevel known) {
	if (known.rank == Rank::Normal)
		return known.level;
	if (known.rank == Rank::Expert || skill == Skill::HeavyArmour)
		return known.level * 3 / 2;
	return known.level * 2;
}

int physicalCut(const Tables& tables, const Character& c) {
	const ItemRow* body = wornIn(tables, c, Slot::Body);
	if (body == nullptr)
		return 0;
	const Rank rank = c.skill(body->skill).rank;
	if (body->skill == Skill::MediumArmour)
		return rank == Rank::Grandmaster ? 33 : 0;
	if (body->skill == Skill::HeavyArmour)
		return rank == Rank::Grandmaster ? 50 : rank == Rank::Master ? 25 : 0;
	return 0;
}

int missileCut(const Tables& tables, const Character& c) {
	const ItemRow* shield = wornIn(tables, c, Slot::OffHand);
	return shield != nullptr && shield->skill == Skill::Shield && c.skill(Skill::Shield).rank == Rank::Grandmaster ? 50
																												   : 0;
}

int armourResistance(const Tables& tables, const Character& c, Resistance r) {
	if (r > Resistance::Earth)
		return 0;
	const ItemRow* body = wornIn(tables, c, Slot::Body);
	const SkillLevel known = c.skill(Skill::LightArmour);
	return body != nullptr && body->skill == Skill::LightArmour && known.rank == Rank::Grandmaster ? known.level : 0;
}

bool offHandWeapon(const Character& c, const ItemRow& item) {
	if (item.kind != ItemKind::Melee || item.twoHanded)
		return false;
	const SkillLevel known = c.skill(item.skill);
	if (known.level < 1)
		return false;
	return (item.skill == Skill::Sword && known.rank >= Rank::Master) ||
		   (item.skill == Skill::Dagger && known.rank >= Rank::Expert);
}

bool takesSlot(const Character& c, const ItemRow& item, Slot slot) {
	if (!std::ranges::contains(item.covers, slot))
		return false;
	return slot != Slot::OffHand || item.skill != Skill::Spear || item.kind != ItemKind::Melee ||
		   c.skill(Skill::Spear).rank < Rank::Master;
}
