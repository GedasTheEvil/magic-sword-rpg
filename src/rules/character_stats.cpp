#include "character_stats.h"

#include "combat.h"
#include "damage.h"
#include "item.h"
#include "weapon_ranks.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "class_row.h"
#include "party_tables.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <format>

static_assert(attributeEffect(Attribute::Speed) == Effect::Speed, "the attribute effects follow Attribute's order");
static_assert(resistanceEffect(Resistance::Body) == Effect::ResistBody, "the resistance effects follow Resistance's");

namespace {

int bonusOf(const PartyTables& tables, int value) { return attributeBonus(tables, value); }

const ItemRow* wornRow(const Tables& tables, const Character& c, Slot slot) {
	return workingRow(tables, c.doll[static_cast<size_t>(slot)]); // a broken one gives nothing (plan repair-skill)
}

std::string signedText(int n) { return std::format("{:+}", n); }

// " (+3 from the Gem ring of Might, +2 from ...)": the gear's parts of a number; empty without.
std::string gearText(const Tables& tables, const Character& c, Effect effect) {
	std::string text;
	for (const GearPart& p : gearParts(tables, c, effect))
		text += std::format("\n{} from the {}", signedText(p.amount), p.item);
	return text;
}

StatTone toneOf(int current, int base) {
	return current > base ? StatTone::Up : current < base ? StatTone::Down : StatTone::Plain;
}

std::string capitalised(std::string s) {
	if (!s.empty() && s[0] >= 'a' && s[0] <= 'z')
		s[0] = static_cast<char>(s[0] - 'a' + 'A');
	return s;
}

// What an attribute does, MM's.
constexpr std::array<const char*, ATTRIBUTES> ATTRIBUTE_USES = {
	"melee damage",
	"mana (Fire, Air, Water, Earth)",
	"mana (Spirit, Mind, Body)",
	"health",
	"attack, melee and shooting",
	"armour class",
};

// The damage row: what the character deals, the halved range in the lowered tone while weak (plan weak-half-damage).
StatLine damageLine(const Character& c, const Attack& a) {
	const int lo = dealtDamage(c, a.damageMin), hi = dealtDamage(c, a.damageMax);
	const bool weak = c.conditions.test(static_cast<size_t>(Condition::Weak));
	return {"Damage", std::format("{} - {}", lo, hi), {}, weak ? StatTone::Down : StatTone::Plain, {}};
}

} // namespace

// --- The gear bonus ---

std::vector<GearPart> gearParts(const Tables& tables, const Character& c, Effect effect) {
	std::vector<GearPart> parts;
	for (const Item& item : c.doll)
		if (const EnchantmentRow* e = activeEnchantment(tables, item); e != nullptr && e->effect == effect)
			parts.push_back({itemName(tables, item), item.amount});
	return parts;
}

int gearBonus(const Tables& tables, const Character& c, Effect effect) {
	int sum = 0;
	for (const GearPart& p : gearParts(tables, c, effect))
		sum += p.amount;
	return sum;
}

int currentAttribute(const Tables& tables, const Character& c, Attribute a) {
	return c.attribute(a) + gearBonus(tables, c, attributeEffect(a)) +
		   (a == Attribute::Might ? buffAmount(c, SpellEffect::Might) : 0); // plan alchemy-elements
}

int currentResistance(const Tables& tables, const Character& c, Resistance r) {
	// The school's Resist spell (Fire and Water Resistance, plan magic-normal-spells) or potion (plan
	// alchemy-elements) adds to its resistance, the stronger of them.
	const Skill school = resistanceSchool(r);
	return c.resist[static_cast<size_t>(r)] + gearBonus(tables, c, resistanceEffect(r)) +
		   armourResistance(tables, c, r) + // plan weapon-armour-ranks
		   (school != Skill::None ? buffAmount(c, SpellEffect::Resist, school) : 0);
}

void updateMaxima(const Tables& tables, const PartyTables& partyTables, Character& c) {
	const ClassRow* row = partyTables.classRow(c.classId);
	if (row == nullptr)
		return;
	c.skillBonus = row->skillBonus; // plan tier3-perks
	c.flatResist = row->flatResist; // plan light-path-resistances
	const auto current = [&](Attribute a) { return currentAttribute(tables, c, a); };
	c.healthMax = maxHealth(partyTables, *row, c.level, current(Attribute::Endurance)) + bodybuildingBonus(*row, c) +
				  gearBonus(tables, c, Effect::HitPoints) + buffAmount(c, SpellEffect::MaxHealth);
	c.manaMax =
		row->casting == Casting::None
			? 0
			: maxMana(partyTables, *row, c.level, current(Attribute::Intellect), current(Attribute::Personality)) +
				  meditationBonus(*row, c) + gearBonus(tables, c, Effect::SpellPoints) +
				  buffAmount(c, SpellEffect::MaxMana);
	c.health = std::min(c.health, c.healthMax);
	c.mana = std::min(c.mana, c.manaMax);
}

// --- Armour class, attack, damage ---

ArmourClass armourClass(const Tables& tables, const PartyTables& partyTables, const Character& c, bool gear) {
	ArmourClass ac;
	for (const Item& item : c.doll) {
		const ItemRow* row = workingRow(tables, item); // a broken piece gives no armour (plan repair-skill)
		if (row == nullptr || row->kind != ItemKind::Armour)
			continue;
		ac.items += row->armour;
		if (row->skill != Skill::None)
			ac.skills += armourSkillBonus(row->skill, c.skill(row->skill));
	}
	if (const ItemRow* main = wornRow(tables, c, Slot::MainHand); main != nullptr)
		ac.weapon = weaponRanks(main->skill, c.skill(main->skill)).armour; // plan weapon-armour-ranks
	if (gear) {
		ac.enchantments = gearBonus(tables, c, Effect::Armour);
		ac.spells = buffAmount(c, SpellEffect::StoneSkin); // plan magic-normal-spells
	}
	const int speed = gear ? currentAttribute(tables, c, Attribute::Speed) : c.attribute(Attribute::Speed);
	ac.speed = bonusOf(partyTables, speed);
	return ac;
}

namespace {

// The weapon's skill on the attack: its level, and what its rank adds (weapon_ranks.h).
void addSkill(Attack& a, Skill skill, const Character& c) {
	const SkillLevel known = c.skill(skill);
	const WeaponRanks ranks = weaponRanks(skill, known);
	a.skill = known.level;
	a.rankDamage = ranks.damage;
	a.rankSpeed = ranks.speed;
	a.pierce = ranks.pierce;
	a.arrows = ranks.arrows;
	a.stun = ranks.stun;
	a.holds = ranks.holds;
}

} // namespace

Attack meleeAttack(const Tables& tables, const PartyTables& partyTables, const Character& c) {
	Attack a;
	a.possible = true;
	a.accuracy = bonusOf(partyTables, currentAttribute(tables, c, Attribute::Accuracy));
	a.spells = buffAmount(c, SpellEffect::Bless); // plan magic-normal-spells
	a.might = bonusOf(partyTables, currentAttribute(tables, c, Attribute::Might));
	const ItemRow* main = wornRow(tables, c, Slot::MainHand);
	const ItemRow* off = wornRow(tables, c, Slot::OffHand);
	if (off != nullptr && off->kind != ItemKind::Melee)
		off = nullptr;
	int lo = 0, hi = 0;
	if (main != nullptr && main->kind == ItemKind::Melee) {
		a.weapon = main->attack;
		if (main->skill != Skill::None)
			addSkill(a, main->skill, c);
		lo += main->damage.min();
		hi += main->damage.max();
	} else {
		lo += 1; // the fist
		hi += 3;
	}
	const bool armed = main != nullptr && main->kind == ItemKind::Melee;
	a.armsmaster = armsmasterAttack(c, armed);
	a.armsDamage = armsmasterDamage(c, armed); // plan passive-skills
	if (off != nullptr) {
		a.weapon += off->attack; // plan weapon-armour-ranks
		lo += off->damage.min();
		hi += off->damage.max();
	}
	a.spellDamage = buffAmount(c, SpellEffect::Damage); // plan alchemy-master
	a.damageMin = std::max(1, lo + a.damageBonus());
	a.damageMax = std::max(1, hi + a.damageBonus());
	return a;
}

Attack rangedAttack(const Tables& tables, const PartyTables& partyTables, const Character& c) {
	Attack a;
	const ItemRow* bow = wornRow(tables, c, Slot::Ranged);
	if (bow == nullptr || bow->kind != ItemKind::Ranged)
		return a;
	a.possible = true;
	a.weapon = bow->attack;
	a.accuracy = bonusOf(partyTables, currentAttribute(tables, c, Attribute::Accuracy));
	a.spells = buffAmount(c, SpellEffect::Bless);
	if (bow->skill != Skill::None)
		addSkill(a, bow->skill, c);
	a.armsmaster = armsmasterAttack(c, true); // plan passive-skills
	a.armsDamage = armsmasterDamage(c, true);
	a.spellDamage = buffAmount(c, SpellEffect::Damage);
	a.damageMin = std::max(1, bow->damage.min() + a.damageBonus());
	a.damageMax = std::max(1, bow->damage.max() + a.damageBonus());
	return a;
}

// --- Experience ---

std::int64_t experienceFor(int level) {
	const std::int64_t l = std::max(level, 1);
	return 1000 * (l - 1) * l / 2;
}

bool canTrain(const Character& c) { return c.experience >= experienceFor(c.level + 1); }

// --- The Stats page's rows ---

namespace {

// The damage type of a flat resistance's row (FIRST_FLAT on).
DamageType flatType(StatRow row) {
	return row == StatRow::Mind ? DamageType::Mind : row == StatRow::Spirit ? DamageType::Spirit : DamageType::Dark;
}

} // namespace

bool hasFlatResistance(const Character& c) {
	return std::ranges::any_of(c.flatResist, [](int percent) { return percent > 0; });
}

StatLine statLine(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	StatRow row,
	const std::string& reputation
) {
	const int r = static_cast<int>(row);
	if (row <= StatRow::Speed) {
		const auto a = static_cast<Attribute>(r);
		const int now = currentAttribute(tables, c, a);
		return {
			capitalised(ATTRIBUTE_NAMES[static_cast<size_t>(a)]),
			std::to_string(now),
			std::to_string(c.attribute(a)),
			toneOf(now, c.attribute(a)),
			{}
		};
	}
	if (row >= FIRST_FLAT) {
		const DamageType type = flatType(row);
		return {
			capitalised(DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]),
			std::format("{}%", c.flatResist[static_cast<size_t>(type)]),
			{},
			StatTone::Plain,
			{}
		};
	}
	if (row >= StatRow::Fire) {
		const auto res = static_cast<Resistance>(r - static_cast<int>(StatRow::Fire));
		const int now = currentResistance(tables, c, res);
		const int base = c.resist[static_cast<size_t>(res)];
		return {
			capitalised(RESISTANCE_NAMES[static_cast<size_t>(res)]),
			std::to_string(now),
			std::to_string(base),
			toneOf(now, base),
			{}
		};
	}
	switch (row) {
	case StatRow::Health:
		return {"Health", std::to_string(c.health), std::to_string(c.healthMax), StatTone::Plain, {}};
	case StatRow::Mana:
		return {"Mana", std::to_string(c.mana), std::to_string(c.manaMax), StatTone::Plain, {}};
	case StatRow::ArmourClass: {
		const int now = armourClass(tables, partyTables, c).total();
		const int base = armourClass(tables, partyTables, c, false).total();
		return {"Armour class", std::to_string(now), std::to_string(base), toneOf(now, base), {}};
	}
	case StatRow::Condition: {
		const ConditionRow& worst = partyTables.condition(worstCondition(partyTables, c.conditions));
		return {"Condition:", worst.name, {}, StatTone::Plain, worst.colour};
	}
	case StatRow::QuickSpell: { // plan magic-normal-spells
		const SpellRow* spell = tables.spell(c.quickSpell);
		return {"Quick spell:", spell != nullptr ? spell->name : "None", {}, StatTone::Plain, {}};
	}
	case StatRow::Homeland:
		return {"Homeland:", homelandName(c.homeland), {}, StatTone::Plain, {}};
	case StatRow::Reputation:
		return {"Reputation:", reputation, {}, StatTone::Plain, {}};
	case StatRow::Age:
		return {"Age", std::to_string(c.age), {}, StatTone::Plain, {}};
	case StatRow::Level:
		return {"Level", std::to_string(c.level), {}, StatTone::Plain, {}};
	case StatRow::Experience:
		return {"Experience", std::to_string(c.experience), {}, canTrain(c) ? StatTone::Up : StatTone::Plain, {}};
	case StatRow::Attack:
		return {"Attack", signedText(meleeAttack(tables, partyTables, c).bonus()), {}, StatTone::Plain, {}};
	case StatRow::Damage:
		return damageLine(c, meleeAttack(tables, partyTables, c));
	case StatRow::Shoot: {
		const Attack a = rangedAttack(tables, partyTables, c);
		return {"Shoot", a.possible ? signedText(a.bonus()) : "N/A", {}, StatTone::Plain, {}};
	}
	case StatRow::ShootDamage: {
		const Attack a = rangedAttack(tables, partyTables, c);
		return a.possible ? damageLine(c, a) : StatLine{"Damage", "N/A", {}, StatTone::Plain, {}};
	}
	default:
		return {};
	}
}

namespace {
// A stat's line for the buff that adds to it: "\n+7 from the Potion of fire resistance", "\n+4 from Bless"; empty
// without one.
std::string buffText(const Tables& tables, const Buff* buff) {
	if (buff == nullptr)
		return {};
	const char* the = tables.spell(buff->spell) == nullptr ? "the " : "";
	return std::format("\n{} from {}{}", signedText(buff->amount), the, buffName(tables, *buff));
}

// "\n+4 from the skill's rank"; empty for 0.
std::string partText(int amount, const char* from) {
	return amount != 0 ? std::format("\n{} from {}", signedText(amount), from) : std::string();
}

// What the ranks of the armour worn take off the damage (plan weapon-armour-ranks); empty without.
std::string cutText(const Tables& tables, const Character& c) {
	std::string text;
	if (const int cut = physicalCut(tables, c); cut > 0)
		text += std::format("\nThe body armour takes {}% off physical damage", cut);
	if (const int cut = missileCut(tables, c); cut > 0)
		text += std::format("\nThe shield takes {}% off a missile's damage", cut);
	if (const Buff* guard = strongestBuff(c, SpellEffect::MissileGuard); guard != nullptr) // plan magic-expert-effects
		text += std::format("\n{} takes {}% off a missile's damage", buffName(tables, *guard), guard->amount);
	return text;
}

// What the weapon skill's rank does beside the damage.
std::string rankText(const Attack& a) {
	std::string text;
	if (a.rankSpeed > 0)
		text += std::format("\nThe skill's rank: {} speed points off the recovery", a.rankSpeed);
	if (a.pierce > 0)
		text += std::format("\nThe skill's rank: {}% of the target's armour does not count", a.pierce);
	if (a.arrows > 1)
		text += std::format("\nThe skill's rank: {} arrows a shot", a.arrows);
	return text;
}

// The mace's and the staff's stun (plan monster-conditions); empty without.
std::string stunText(const Attack& a) {
	if (a.stun <= 0)
		return {};
	return std::format(
		"\nThe skill's rank: {}% of the hits {} for {:g} seconds",
		a.stun,
		a.holds ? "hold the target" : "stun",
		a.holds ? HOLD_SECONDS : STUN_SECONDS
	);
}

// "\nWith the Sword's dice in the off hand"; empty without a weapon there.
std::string offHandText(const Tables& tables, const Character& c) {
	const ItemRow* off = wornRow(tables, c, Slot::OffHand);
	return off != nullptr && off->kind == ItemKind::Melee
			   ? std::format("\nWith the dice of the {} in the off hand", off->name)
			   : std::string();
}
} // namespace

std::string statInfo(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	StatRow row,
	const std::string& reputation
) {
	const int r = static_cast<int>(row);
	const StatLine line = statLine(tables, partyTables, c, row, reputation);
	if (row <= StatRow::Speed) {
		const auto a = static_cast<Attribute>(r);
		return std::format(
			"{} {} / {}: bonus {}, to {}{}",
			line.label,
			line.value,
			line.base,
			signedText(attributeBonus(partyTables, currentAttribute(tables, c, a))),
			ATTRIBUTE_USES[static_cast<size_t>(a)],
			gearText(tables, c, attributeEffect(a)) +
				(a == Attribute::Might ? buffText(tables, strongestBuff(c, SpellEffect::Might)) : "")
		);
	}
	if (row >= FIRST_FLAT)
		return std::format(
			"{} resistance {}: less {} damage taken\nFrom the class; gear and spells add nothing",
			line.label,
			line.value,
			DAMAGE_TYPE_NAMES[static_cast<size_t>(flatType(row))]
		);
	if (row >= StatRow::Fire) {
		const auto res = static_cast<Resistance>(r - static_cast<int>(StatRow::Fire));
		const Skill school = resistanceSchool(res);
		return std::format(
			"{} resistance {} / {}: less {} damage taken\nThe class's base {}{}",
			line.label,
			line.value,
			line.base,
			RESISTANCE_NAMES[static_cast<size_t>(res)],
			line.base,
			gearText(tables, c, resistanceEffect(res)) +
				partText(armourResistance(tables, c, res), "the light armour") +
				(school != Skill::None ? buffText(tables, strongestBuff(c, SpellEffect::Resist, school)) : "")
		);
	}
	switch (row) {
	case StatRow::Health:
		return std::format(
			"Health {} / {}: at 0 unconscious, at minus endurance dead\nFrom the class, the level and endurance{}",
			c.health,
			c.healthMax,
			gearText(tables, c, Effect::HitPoints)
		);
	case StatRow::Mana:
		return c.manaMax > 0 || c.mana > 0 ? std::format(
												 "Mana {} / {}: spells cost it\nFrom the class, the level and the "
												 "casting attribute{}",
												 c.mana,
												 c.manaMax,
												 gearText(tables, c, Effect::SpellPoints)
											 )
										   : std::string("No mana: the class casts no spells");
	case StatRow::ArmourClass: {
		const ArmourClass ac = armourClass(tables, partyTables, c);
		return std::format(
			"Armour class {} / {}: harder to hit\n{} from the armour worn\n{} from its skills\n{} from speed{}{}{}{}",
			line.value,
			line.base,
			signedText(ac.items),
			signedText(ac.skills),
			signedText(ac.speed),
			partText(ac.weapon, "the weapon's rank"),
			gearText(tables, c, Effect::Armour),
			buffText(tables, strongestBuff(c, SpellEffect::StoneSkin)),
			cutText(tables, c)
		);
	}
	case StatRow::Condition:
		return std::format("Condition: {}, the worst one", line.value);
	case StatRow::QuickSpell:
		return std::format("Quick spell: {}\nZ casts it; the spellbook (C) sets it", line.value);
	case StatRow::Homeland:
		return std::format(
			"Homeland: {}\nWhere the character comes from: its tongue and what it knows from birth (the "
			"Awards page)",
			line.value
		);
	case StatRow::Reputation:
		return std::format(
			"Reputation: {}\nThe whole party's name with the lords of this land, in all their regions: quests and "
			"donations "
			"raise it, attacks on their people lower it. It moves the prices; the hated are attacked",
			line.value
		);
	case StatRow::Age:
		return std::format("Age {}: no ageing yet", c.age);
	case StatRow::Level:
		return std::format("Level {}: a hall trains the next one for gold", c.level);
	case StatRow::Experience:
		return std::format(
			"Experience {}: level {} needs {}{}",
			c.experience,
			c.level + 1,
			experienceFor(c.level + 1),
			canTrain(c) ? "\nEnough: a training hall trains it" : ""
		);
	case StatRow::Attack:
	case StatRow::Shoot: {
		const Attack a = row == StatRow::Attack ? meleeAttack(tables, partyTables, c)
												: rangedAttack(tables, partyTables, c);
		if (!a.possible)
			return "Shoot: no bow or crossbow worn";
		return std::format(
			"{} {}: the chance to hit\n{} from the weapon\n{} from accuracy\n{} from the skill{}{}{}",
			line.label,
			line.value,
			signedText(a.weapon),
			signedText(a.accuracy),
			signedText(a.skill),
			a.armsmaster != 0 ? "\n" + signedText(a.armsmaster) + " from Armsmaster" : "",
			buffText(tables, strongestBuff(c, SpellEffect::Bless)),
			rankText(a)
		);
	}
	case StatRow::Damage: {
		const Attack a = meleeAttack(tables, partyTables, c);
		return std::format(
			"Damage {}: a melee hit's\nThe weapon's dice (the fist 1 - 3), {} from might, {} from Armsmaster{}{}{}{}{}",
			line.value,
			signedText(a.might),
			signedText(a.armsDamage),
			partText(a.rankDamage, "the skill's rank"),
			stunText(a),
			offHandText(tables, c),
			buffText(tables, strongestBuff(c, SpellEffect::Damage)),
			line.tone == StatTone::Down ? "\nHalved: weak" : ""
		);
	}
	case StatRow::ShootDamage:
		return rangedAttack(tables, partyTables, c).possible
				   ? std::format(
						 "Damage {}: a shot's, the weapon's dice (no might), {} from Armsmaster{}{}{}",
						 line.value,
						 signedText(rangedAttack(tables, partyTables, c).armsDamage),
						 partText(rangedAttack(tables, partyTables, c).rankDamage, "the skill's rank"),
						 buffText(tables, strongestBuff(c, SpellEffect::Damage)),
						 line.tone == StatTone::Down ? "\nHalved: weak" : ""
					 )
				   : "Damage: no bow or crossbow worn";
	default:
		return {};
	}
}
