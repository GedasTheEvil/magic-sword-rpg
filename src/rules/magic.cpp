#include "magic.h"
#include "character_stats.h"
#include "afflictions.h"
#include "combat.h"
#include "damage.h"
#include "reading.h"
#include "../world/game_time.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tsv.h"
#include "party_tables.h"
#include "class_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <ranges>
#include <utility>
#include <array>

namespace {

size_t rankIndex(Rank r) { return static_cast<size_t>(r); }

// "an hour", "3 hours", "1 day 4 hours", "45 minutes".
std::string lengthText(double minutes) {
	const auto m = static_cast<int>(std::lround(minutes));
	const int days = m / MINUTES_PER_DAY, hours = m % MINUTES_PER_DAY / 60, mins = m % 60;
	std::string text;
	const auto add = [&](int n, const char* unit) {
		if (n == 0)
			return;
		text += std::format("{}{} {}{}", text.empty() ? "" : " ", n, unit, n == 1 ? "" : "s");
	};
	add(days, "day");
	add(hours, "hour");
	add(mins, "minute");
	return text.empty() ? "0 minutes" : text;
}

// Who a cast on the party reaches: everyone, or the one target.
std::vector<int> reached(const SpellRow& spell, Rank rank, int target) {
	if (wholeParty(spell, rank))
		return {0, 1, 2, 3};
	return target >= 0 && target < PARTY_SIZE ? std::vector<int>{target} : std::vector<int>{};
}

} // namespace

Rgb spellColour(Skill school) {
	switch (school) {
	case Skill::Fire:
		return {1.f, 0.45f, 0.12f};
	case Skill::Air:
		return {0.55f, 0.8f, 1.f};
	case Skill::Water:
		return {0.2f, 0.5f, 1.f};
	case Skill::Earth:
		return {0.7f, 0.55f, 0.3f};
	case Skill::Spirit:
		return {1.f, 0.9f, 0.5f};
	case Skill::Mind:
		return {0.75f, 0.4f, 1.f};
	case Skill::Body:
		return {1.f, 0.3f, 0.35f};
	default:
		return {1.f, 1.f, 1.f};
	}
}

Rgb damageColour(DamageType type) {
	if (type == DamageType::Poison)
		return {0.45f, 0.95f, 0.15f};
	return spellColour(DAMAGE_KINDS[static_cast<size_t>(type)].school);
}

SkillLevel schoolSkill(const Character& c, Skill school) { return c.skill(school); }

bool knowsSpell(const Character& c, std::string_view spell) { return std::ranges::contains(c.spells, spell); }

// --- Learning ---

SpellLearnCheck canLearn(const Tables& tables, const Character& c, const ItemRow& item) {
	const SpellRow* spell = tables.spell(item.teaches);
	if (spell == nullptr)
		return SpellLearnCheck::NotASpell;
	if (knowsSpell(c, spell->id))
		return SpellLearnCheck::Known;
	if (c.conditions.test(static_cast<size_t>(Condition::Dead)) ||
		c.conditions.test(static_cast<size_t>(Condition::Stoned)))
		return SpellLearnCheck::Dead;
	const SkillLevel known = schoolSkill(c, spell->school);
	if (known.level <= 0)
		return SpellLearnCheck::NoSkill;
	if (known.rank < spell->rank)
		return SpellLearnCheck::RankTooLow;
	if (canRead(c, item) != ReadCheck::Ok) // plan letters-runes: after the skill, the more basic need
		return SpellLearnCheck::CannotRead;
	return SpellLearnCheck::Ok;
}

Learn learnSpell(const Tables& tables, const PartyTables& partyTables, Character& c, const ItemRow& item) {
	const SpellRow* spell = tables.spell(item.teaches);
	const SpellLearnCheck check = canLearn(tables, c, item);
	if (spell == nullptr)
		return {false, std::format("The {} teaches no spell", item.name)};
	const std::string& school = partyTables.skill(spell->school).name;
	switch (check) {
	case SpellLearnCheck::Ok:
		c.spells.push_back(spell->id);
		return {true, std::format("{} learns {}", c.name, spell->name)};
	case SpellLearnCheck::NotASpell:
		break;
	case SpellLearnCheck::Known:
		return {false, std::format("{} knows {} already", c.name, spell->name)};
	case SpellLearnCheck::Dead:
		return {false, std::format("{} cannot learn now", c.name)};
	case SpellLearnCheck::CannotRead: // plan letters-runes
		return {false, readRefusal(partyTables, c, item, canRead(c, item))};
	case SpellLearnCheck::NoSkill:
		return {false, std::format("{} needs the {} skill", spell->name, school)};
	case SpellLearnCheck::RankTooLow:
		return {
			false,
			std::format(
				"{} needs {} at {}: {} is at {}",
				spell->name,
				school,
				partyTables.rankName[rankIndex(spell->rank)],
				c.name,
				partyTables.rankName[rankIndex(schoolSkill(c, spell->school).rank)]
			)
		};
	}
	return {false, std::format("The {} teaches no spell", item.name)};
}

const SpellRow* firstSpell(const Tables& tables, Skill school) {
	const SpellRow* best = nullptr;
	for (const SpellRow& s : tables.spells)
		if (s.school == school && s.rank == Rank::Normal && (best == nullptr || s.mana < best->mana))
			best = &s;
	return best;
}

const ItemRow* teacherOf(const Tables& tables, std::string_view spell, const Character* reader) {
	const ItemRow* book = nullptr;
	for (const ItemRow& item : tables.items) {
		if (item.teaches != spell || (reader != nullptr && canRead(*reader, item) != ReadCheck::Ok))
			continue;
		if (item.kind == ItemKind::Rune)
			return &item;
		if (book == nullptr)
			book = &item;
	}
	return book;
}

// --- Casting ---

CastCheck canCast(const PartyTables& partyTables, const Character& c, const SpellRow& spell, bool recovering) {
	if (!knowsSpell(c, spell.id))
		return CastCheck::NotKnown;
	if (!ableToFight(partyTables, c))
		return CastCheck::CannotAct;
	if (c.conditions.test(static_cast<size_t>(Condition::Insane))) // plan party-conditions
		return CastCheck::Insane;
	if (recovering)
		return CastCheck::Recovering;
	if (c.mana < spell.mana)
		return CastCheck::Mana;
	return CastCheck::Ok;
}

std::string castRefusal(const Character& c, const SpellRow& spell, CastCheck check) {
	switch (check) {
	case CastCheck::Ok:
		return {};
	case CastCheck::NotKnown:
		return std::format("{} does not know {}", c.name, spell.name);
	case CastCheck::CannotAct:
		return std::format("{} cannot cast now", c.name);
	case CastCheck::Insane:
		return std::format("{} is insane and cannot cast", c.name);
	case CastCheck::Mana:
		return std::format("{} has too little mana for {} ({} of {})", c.name, spell.name, c.mana, spell.mana);
	case CastCheck::Recovering:
		return std::format("{} is not ready yet", c.name);
	case CastCheck::CannotRead:
	case CastCheck::NoScroll:
		break; // scrollRefusal's (scrolls.h)
	}
	return {};
}

bool wholeParty(const SpellRow& spell, Rank rank) {
	return spell.target == SpellTarget::Party || (spell.partyFrom && rank >= *spell.partyFrom);
}

int rollAmount(const SpellAmount& amount, int level, int healthMax, Rng& rng) {
	if (!amount.set)
		return 0;
	int total = rollDice(amount.base, rng);
	for (int i = 0; i < level; i++)
		total += rollDice(amount.perLevel, rng);
	return std::max(0, total + amount.percent * healthMax / 100);
}

int rollAmount(const SpellRow& spell, SkillLevel known, int healthMax, Rng& rng) {
	return rollAmount(spell.amount[rankIndex(known.rank)], known.level, healthMax, rng);
}

std::pair<int, int> amountRange(const SpellAmount& amount, int level) {
	if (!amount.set)
		return {0, 0};
	return {
		std::max(0, amount.base.min() + level * amount.perLevel.min()),
		std::max(0, amount.base.max() + level * amount.perLevel.max())
	};
}

float slowDivisor(const SpellRow& spell, Rank rank) {
	if (spell.afflicts != MonsterCondition::Slowed)
		return 1.f;
	return spell.effect == SpellEffect::Afflict ? spell.size[static_cast<size_t>(rank)].value_or(SLOW_DIVISOR)
												: SLOW_DIVISOR;
}

double lengthMinutes(const SpellRow& spell, SkillLevel known) {
	const SpellLength& l = spell.length[rankIndex(known.rank)];
	return l.set ? static_cast<double>(l.minutes + l.perLevel * known.level) : 0.0;
}

float spellRecovery(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const SpellRow& spell,
	Rank rank
) {
	const float base = spell.recovery[rankIndex(rank)];
	const int speed = attributeBonus(partyTables, currentAttribute(tables, c, Attribute::Speed)) +
					  buffAmount(c, SpellEffect::Haste); // plan magic-expert-effects
	return base * std::max(CombatTuning::MIN_RECOVERY, 1.f - CombatTuning::SPEED_POINT * static_cast<float>(speed));
}

namespace {

// A cast on the party as its effect's function sees it: the caster and its skill, whom it reaches, how long it lasts.
struct PartySpell {
	Party& party;
	const Character& caster;
	const SpellRow& spell;
	SkillLevel known;
	std::vector<int> whom; // the characters it reaches (reached)
	std::string on; // "the party", "no one" or the one target's name
	double now = 0.0, until = 0.0;
	Rng& rng;

	[[nodiscard]] Buff buff(int amount) const {
		return Buff{spell.id, spell.effect, spell.school, known.rank, amount, until, spell.condition};
	}
	[[nodiscard]] Character& member(int i) const { return party.members[static_cast<size_t>(i)]; }
	[[nodiscard]] std::string lasting() const { return lengthText(until - now); }
};

// Torchlight: a light round the party, its size the radius.
PartyCast castLight(const PartySpell& s) {
	addBuff(s.party.buffs, s.buff(static_cast<int>(s.spell.size[rankIndex(s.known.rank)].value_or(6.f))));
	return {true, std::format("{} casts {}: a light round the party", s.caster.name, s.spell.name)};
}

// Far Sight, Feather Fall, See Life: a buff on the party, no number.
PartyCast castPartyBuff(const PartySpell& s) {
	addBuff(s.party.buffs, s.buff(0));
	return {true, std::format("{} casts {} on the party, for {}", s.caster.name, s.spell.name, s.lasting())};
}

// Burning Cloak (plan magic-master): its number rolled once, halved by a weak caster as any damage.
PartyCast castCloak(const PartySpell& s) {
	const int amount = dealtDamage(s.caster, rollAmount(s.spell, s.known, 0, s.rng));
	addBuff(s.party.buffs, s.buff(amount));
	return {
		true,
		std::format(
			"{} casts {}: {} damage to every enemy near, for {}",
			s.caster.name,
			s.spell.name,
			amount,
			s.lasting()
		)
	};
}

// What a buff of `amount` does, for the message line: "+3", "missiles do 50 % less".
std::string buffPhrase(SpellEffect effect, int amount) {
	switch (effect) { // plan magic-expert-effects
	case SpellEffect::Haste:
		return std::format("{} speed points off every recovery", amount);
	case SpellEffect::MissileGuard:
		return std::format("missiles do {} % less", amount);
	case SpellEffect::HoldSoul:
		return "no blow kills";
	case SpellEffect::Ward:
		return std::format("{} ills kept off each", amount);
	case SpellEffect::Regen:
		return std::format("+{} health every {} minutes", amount, REGEN_MINUTES);
	case SpellEffect::RegenMana:
		return std::format("+{} mana every {} minutes", amount, REGEN_MINUTES);
	default:
		return std::format("+{}", amount);
	}
}

// Resist, Life Water, Stone Skin, Bless, Strong Mind, ...: the amount on each one reached.
PartyCast castCharacterBuff(const PartySpell& s) {
	const int amount = rollAmount(s.spell, s.known, 0, s.rng);
	for (const int i : s.whom)
		addBuff(s.member(i).buffs, s.buff(amount));
	return {
		!s.whom.empty(),
		std::format(
			"{} casts {} on {}: {} for {}",
			s.caster.name,
			s.spell.name,
			s.on,
			buffPhrase(s.spell.effect, amount),
			s.lasting()
		)
	};
}

// The worn, whole weapons of `c` that take a coat (plan magic-expert-effects): both hands' and the bow.
std::vector<Item*> coatable(const Tables& tables, Character& c) {
	std::vector<Item*> out;
	for (const Slot slot : {Slot::MainHand, Slot::OffHand, Slot::Ranged}) {
		Item& item = c.doll[static_cast<size_t>(slot)];
		const ItemRow* row = tables.item(item.id);
		if (row != nullptr && !item.broken && (row->kind == ItemKind::Melee || row->kind == ItemKind::Ranged))
			out.push_back(&item);
	}
	return out;
}

// Burning Blade (plan magic-expert-effects): the school's damage on every weapon worn, as an oil coats one.
PartyCast castCoat(const Tables& tables, const PartySpell& s) {
	const int amount = rollAmount(s.spell, s.known, 0, s.rng);
	int coated = 0;
	for (const int i : s.whom)
		for (Item* weapon : coatable(tables, s.member(i))) {
			weapon->coat = {schoolDamage(s.spell.school), amount, s.until};
			coated++;
		}
	if (coated == 0)
		return {false, std::format("{}: {} holds no weapon", s.spell.name, s.on)};
	return {
		true,
		std::format(
			"{} casts {}: {}'s {} {} damage +{} for {}",
			s.caster.name,
			s.spell.name,
			s.on,
			coated > 1 ? "weapons do" : "weapon does",
			DAMAGE_TYPE_NAMES[static_cast<size_t>(schoolDamage(s.spell.school))],
			amount,
			s.lasting()
		)
	};
}

// Health back, never past the maximum; not on the dead or stoned.
PartyCast castHeal(const PartySpell& s) {
	std::string healed;
	for (const int i : s.whom) {
		Character& t = s.member(i);
		if (t.conditions.test(static_cast<size_t>(Condition::Dead)) ||
			t.conditions.test(static_cast<size_t>(Condition::Stoned)))
			return {false, std::format("{}: {} is beyond a heal", s.spell.name, t.name)};
		const int amount = rollAmount(s.spell, s.known, t.healthMax, s.rng);
		const int before = t.health;
		t.health = std::min(t.healthMax, t.health + amount);
		updateHealthConditions(t);
		healed = std::format("{} heals {} for {}", s.caster.name, t.name, t.health - before);
	}
	return {!s.whom.empty(), healed};
}

// The spell's condition off each one reached who has it, set in at most size minutes per level ago (no size: any
// age); with a length a guard against it on each (plan fight-damage-paths: Steady Mind, Cure Weakness).
PartyCast castCure(const PartySpell& s) {
	if (s.whom.empty())
		return {false, std::format("{}: no one to cure", s.spell.name)};
	const auto condition = static_cast<size_t>(s.spell.condition);
	const char* name = CONDITION_NAMES[condition];
	const std::optional<float> limit = s.spell.size[rankIndex(s.known.rank)]; // minutes a level; none: any age
	const double oldest = limit ? static_cast<double>(*limit) * s.known.level : 0.0;
	int cured = 0;
	const Character* tooOld = nullptr;
	for (const int i : s.whom) {
		Character& t = s.member(i);
		if (!t.conditions.test(condition))
			continue;
		if (limit && s.now - t.conditionSince[condition] > oldest) {
			tooOld = tooOld != nullptr ? tooOld : &t;
			continue;
		}
		t.conditions.reset(condition);
		cured++;
	}
	if (s.until > s.now) {
		for (const int i : s.whom)
			addBuff(s.member(i).buffs, s.buff(0));
		return {
			true,
			std::format("{} casts {} on {}: not {} for {}", s.caster.name, s.spell.name, s.on, name, s.lasting())
		};
	}
	if (cured > 0)
		return {true, std::format("{} casts {}: {} is no longer {}", s.caster.name, s.spell.name, s.on, name)};
	if (tooOld != nullptr)
		return {
			false,
			std::format("{}: {} was {} too long ago (at most {})", s.spell.name, tooOld->name, name, lengthText(oldest))
		};
	return {false, std::format("{} casts {}: {} is not {}", s.caster.name, s.spell.name, s.on, name)};
}

// Call Back (plan magic-master-self): who may be raised, targetRefusal said.
PartyCast castRaise(const PartySpell& s) {
	for (const int i : s.whom) {
		Character& t = s.member(i);
		t.conditions.reset(static_cast<size_t>(Condition::Dead));
		t.health = 1;
		updateHealthConditions(t);
		setCondition(t, Condition::Weak, s.now);
	}
	return {!s.whom.empty(), std::format("{} casts {}: {} lives again, barely", s.caster.name, s.spell.name, s.on)};
}

// Those whose health Shared Bread pools: not the dead, not the stoned.
std::vector<size_t> sharers(const Party& party) {
	std::vector<size_t> out;
	for (size_t i = 0; i < party.members.size(); i++)
		if (const auto& on = party.members[i].conditions;
			!on.test(static_cast<size_t>(Condition::Dead)) && !on.test(static_cast<size_t>(Condition::Stoned)))
			out.push_back(i);
	return out;
}

int pooled(const Party& party) {
	int pot = 0;
	for (const size_t i : sharers(party))
		pot += party.members[i].health;
	return pot;
}

PartyCast castShare(const PartySpell& s) {
	const int more = rollAmount(s.spell, s.known, 0, s.rng);
	const std::vector<size_t> who = sharers(s.party);
	std::vector<int> room;
	room.reserve(who.size());
	for (const size_t i : who)
		room.push_back(std::max(1, s.party.members[i].healthMax));
	const std::vector<int> shares = evenShares(pooled(s.party) + more, room);
	for (size_t k = 0; k < who.size(); k++) {
		Character& t = s.party.members[who[k]];
		t.health = shares[k];
		updateHealthConditions(t); // an unconscious one wakes
	}
	return {
		true,
		std::format("{} casts {}: the party's health and {} more, dealt out evenly", s.caster.name, s.spell.name, more)
	};
}

} // namespace

std::vector<int> evenShares(int pot, const std::vector<int>& room) {
	std::vector<int> out(room.size(), 0);
	for (bool dealt = true; dealt && pot > 0;) {
		const auto open = std::ranges::count_if(std::views::iota(size_t{0}, room.size()), [&](size_t i) {
			return out[i] < room[i];
		});
		dealt = open > 0;
		const int each = dealt ? std::max(1, pot / static_cast<int>(open)) : 0;
		for (size_t i = 0; i < room.size() && pot > 0; i++) {
			const int part = std::min({each, room[i] - out[i], pot});
			out[i] += part;
			pot -= part;
		}
	}
	return out;
}

std::string targetRefusal(
	const Tables& tables,
	const Party& party,
	const SpellRow& spell,
	int target,
	SkillLevel known,
	double now
) {
	if (spell.effect == SpellEffect::Share && pooled(party) + spell.amount[rankIndex(known.rank)].base.min() +
													  known.level * spell.amount[rankIndex(known.rank)].perLevel.min() <
												  static_cast<int>(sharers(party).size()))
		return spell.name + ": there is too little health left to share";
	if (spell.target != SpellTarget::Character || target < 0 || target >= PARTY_SIZE)
		return {};
	Character c = party.members[static_cast<size_t>(target)];
	if (spell.effect == SpellEffect::Coat && coatable(tables, c).empty())
		return std::format("{}: {} holds no weapon", spell.name, c.name);
	if (spell.effect == SpellEffect::HoldSoul && c.conditions.test(static_cast<size_t>(Condition::Dead)))
		return std::format("{}: {} is dead already", spell.name, c.name);
	if (spell.effect == SpellEffect::Raise) { // plan magic-master-self
		constexpr auto DEAD = static_cast<size_t>(Condition::Dead);
		const std::optional<float> limit = spell.size[rankIndex(known.rank)]; // minutes a level; none: any time
		if (!c.conditions.test(DEAD))
			return std::format("{}: {} is not dead", spell.name, c.name);
		if (c.conditions.test(static_cast<size_t>(Condition::Stoned)))
			return std::format("{}: {} is stone", spell.name, c.name);
		if (const double oldest = static_cast<double>(limit.value_or(0.f)) * known.level;
			limit && now - c.conditionSince[DEAD] > oldest)
			return std::format("{}: {} died too long ago (at most {})", spell.name, c.name, lengthText(oldest));
	}
	return {};
}

PartyCast castOnParty(
	const Tables& tables,
	const PartyTables& /*partyTables*/,
	Party& party,
	int caster,
	int target,
	const SpellRow& spell,
	double now,
	Rng& rng,
	std::optional<SkillLevel> skill
) {
	const Character& c = party.members[static_cast<size_t>(caster)];
	const SkillLevel known = skill.value_or(schoolSkill(c, spell.school));
	std::vector<int> whom = reached(spell, known.rank, target);
	std::string on = wholeParty(spell, known.rank) ? "the party"
					 : whom.empty()				   ? "no one"
												   : party.members[static_cast<size_t>(whom[0])].name;
	const PartySpell
		s{party, c, spell, known, std::move(whom), std::move(on), now, now + lengthMinutes(spell, known), rng};
	switch (spell.effect) {
	case SpellEffect::Light:
		return castLight(s);
	case SpellEffect::FarSight:
	case SpellEffect::FeatherFall:
	case SpellEffect::SeeLife:
	case SpellEffect::WaterWalk:
	case SpellEffect::Unseen:
		return castPartyBuff(s);
	case SpellEffect::Cloak:
		return castCloak(s);
	case SpellEffect::Resist:
	case SpellEffect::MaxHealth:
	case SpellEffect::StoneSkin:
	case SpellEffect::Bless:
	case SpellEffect::MaxMana:
	case SpellEffect::Might:
	case SpellEffect::Damage:
	case SpellEffect::Haste:
	case SpellEffect::MissileGuard:
	case SpellEffect::HoldSoul:
	case SpellEffect::Regen:
	case SpellEffect::RegenMana:
	case SpellEffect::Ward:
		return castCharacterBuff(s);
	case SpellEffect::Raise:
		return castRaise(s);
	case SpellEffect::Share:
		return castShare(s);
	case SpellEffect::Coat:
		return castCoat(tables, s);
	case SpellEffect::Heal:
		return castHeal(s);
	case SpellEffect::Cure:
		return castCure(s);
	case SpellEffect::Bolt:
	case SpellEffect::Sparks:
	case SpellEffect::Tremor:
	case SpellEffect::TurnUndead:
	case SpellEffect::Ring:
	case SpellEffect::Burst:
	case SpellEffect::Cone:
	case SpellEffect::Afflict:
	case SpellEffect::Rain:
	case SpellEffect::Sight:
	case SpellEffect::Strike:
	case SpellEffect::WayHome:
	case SpellEffect::AfflictAll:
		break; // the fight's (fight_spells.cpp)
	}
	return {false, {}};
}

namespace {

// "4 + 1 a level", "1d3 a level", "1d9+3"; empty for none.
std::string amountPhrase(const SpellAmount& a) {
	const bool base = a.base != Dice{}, per = a.perLevel != Dice{};
	if (base && per)
		return std::format("{} + {} a level", diceText(a.base), diceText(a.perLevel));
	if (per)
		return diceText(a.perLevel) + " a level";
	return base ? diceText(a.base) : std::string{};
}

// "1 hour a level", "1 hour + 5 minutes a level", "2 hours".
std::string lengthPhrase(const SpellLength& l) {
	if (l.minutes > 0 && l.perLevel > 0)
		return std::format("{} + {} a level", lengthText(l.minutes), lengthText(l.perLevel));
	if (l.perLevel > 0)
		return lengthText(l.perLevel) + " a level";
	return lengthText(l.minutes);
}

// One rank's numbers.
std::string rankPhrase(const SpellRow& s, size_t k) {
	std::vector<std::string> parts;
	if (const SpellAmount& a = s.amount[k]; a.set) {
		std::string what = amountPhrase(a);
		if (a.percent > 0)
			what = std::format("{} % of the maximum health{}", a.percent, what.empty() ? "" : " + " + what);
		switch (s.effect) {
		case SpellEffect::Bolt:
		case SpellEffect::Sparks:
		case SpellEffect::Tremor:
		case SpellEffect::TurnUndead:
		case SpellEffect::Ring:
		case SpellEffect::Burst:
		case SpellEffect::Cone:
		case SpellEffect::Sight:
		case SpellEffect::Strike:
			parts.push_back(what + " damage");
			break;
		case SpellEffect::Rain:
			parts.push_back(what + " damage each");
			break;
		case SpellEffect::Cloak:
			parts.push_back(what + " damage every 3 seconds");
			break;
		case SpellEffect::Share:
			parts.push_back(what + " health more to share");
			break;
		case SpellEffect::Ward:
			parts.push_back(what + " ills kept off each one");
			break;
		case SpellEffect::Coat:
			parts.push_back(
				std::format("{} damage +{}", DAMAGE_TYPE_NAMES[static_cast<size_t>(schoolDamage(s.school))], what)
			);
			break;
		case SpellEffect::Haste:
			parts.push_back(what + " speed points off every recovery");
			break;
		case SpellEffect::MissileGuard:
			parts.push_back(what + " % off a missile's damage");
			break;
		case SpellEffect::Regen:
			parts.push_back(std::format("{} health every {} minutes", what, REGEN_MINUTES));
			break;
		case SpellEffect::RegenMana:
			parts.push_back(std::format("{} mana every {} minutes", what, REGEN_MINUTES));
			break;
		case SpellEffect::Heal:
			parts.push_back(what + " health");
			break;
		case SpellEffect::Resist:
			parts.push_back("resistance +" + what);
			break;
		case SpellEffect::MaxHealth:
			parts.push_back("maximum health +" + what);
			break;
		case SpellEffect::MaxMana:
			parts.push_back("maximum mana +" + what);
			break;
		case SpellEffect::StoneSkin:
			parts.push_back("armour class +" + what);
			break;
		case SpellEffect::Bless:
			parts.push_back("attack +" + what);
			break;
		case SpellEffect::Might:
			parts.push_back("might +" + what);
			break;
		case SpellEffect::Damage:
			parts.push_back("damage +" + what);
			break;
		default:
			parts.push_back(what);
		}
	}
	if (const std::optional<float> size = s.size[k]; size && s.effect != SpellEffect::Afflict) {
		const auto n = static_cast<int>(std::lround(*size));
		switch (s.effect) {
		case SpellEffect::Sparks:
			parts.push_back(std::format("{} sparks", n));
			break;
		case SpellEffect::Rain:
			parts.push_back(std::format("{} balls", n));
			break;
		case SpellEffect::Raise:
			parts.push_back(std::format("dead for at most {} a level", lengthText(*size)));
			break;
		case SpellEffect::Cone:
		case SpellEffect::Sight:
		case SpellEffect::Strike:
		case SpellEffect::AfflictAll:
			parts.push_back(std::format("reach {} m", n));
			break;
		case SpellEffect::Cure:
			parts.push_back(
				std::format(
					"{} for at most {} a level",
					CONDITION_NAMES[static_cast<size_t>(s.condition)],
					lengthText(*size)
				)
			);
			break;
		default:
			parts.push_back(std::format("radius {} m", n));
		}
	} else if (s.effect == SpellEffect::Cure &&
			   std::ranges::any_of(s.size, [](const auto& z) { return z.has_value(); }))
		parts.push_back(std::format("{} for any time", CONDITION_NAMES[static_cast<size_t>(s.condition)]));
	else if (s.effect == SpellEffect::Raise)
		parts.emplace_back("dead for any time");
	if (const SpellLength& l = s.length[k]; l.set && s.afflicts) // plan monster-conditions
		parts.push_back(
			std::format(
				"{}{} for {}",
				MONSTER_CONDITION_IDS[static_cast<size_t>(*s.afflicts)],
				s.afflicts == MonsterCondition::Slowed
					? std::format(" to 1/{:g} of its speed", slowDivisor(s, static_cast<Rank>(k)))
					: "",
				lengthPhrase(l)
			)
		);
	else if (l.set)
		parts.push_back("lasts " + lengthPhrase(l));
	if (s.target == SpellTarget::Character)
		parts.emplace_back(wholeParty(s, static_cast<Rank>(k)) ? "the whole party" : "one character");
	const float slowest = s.recovery[rankIndex(s.rank)];
	if (const auto times = static_cast<int>(std::lround(slowest / s.recovery[k])); times > 1)
		parts.push_back(std::format("{} times faster", times));
	else if (s.recovery[k] < slowest) // plan magic-expert: a master's bolts, a little sooner
		parts.push_back(std::format("ready again after {:g} seconds", s.recovery[k]));
	std::string text;
	for (const std::string& p : parts)
		text += (text.empty() ? "" : ", ") + p;
	return text.empty() ? "-" : text;
}

} // namespace

SpellInfoBox spellInfoBox(const PartyTables& partyTables, const SpellRow& spell) {
	SpellInfoBox box{spell.name, partyTables.skill(spell.school).name, std::format("Mana {}", spell.mana), spell.text};
	for (size_t k = 0; k < RANKS; k++)
		box.ranks[k] = partyTables.rankName[k] + ": " + (k < rankIndex(spell.rank) ? "-" : rankPhrase(spell, k));
	return box;
}

bool quickAsks(const SpellRow& spell) {
	return spell.effect == SpellEffect::WayHome || spell.effect == SpellEffect::Raise;
}

int quickCaster(int selected, const std::array<bool, PARTY_SIZE>& ready) {
	if (selected >= 0 && selected < PARTY_SIZE && ready[static_cast<size_t>(selected)])
		return selected;
	const auto first = std::ranges::find(ready, true);
	return first == ready.end() ? -1 : static_cast<int>(first - ready.begin());
}

std::vector<Skill> knownSchools(const PartyTables& partyTables, const Character& c) {
	std::vector<Skill> out;
	for (int s = static_cast<int>(Skill::Fire); s < static_cast<int>(Skill::Fire) + MAGIC_SCHOOLS; s++) {
		const auto school = static_cast<Skill>(s);
		if (c.skill(school).level > 0 && partyTables.skill(school).group == SkillGroup::Magic)
			out.push_back(school);
	}
	return out;
}

std::vector<const SpellRow*> schoolSpells(const Tables& tables, Skill school) {
	std::vector<const SpellRow*> out;
	for (const SpellRow& s : tables.spells)
		if (s.school == school && out.size() < SPELLBOOK_SLOTS)
			out.push_back(&s);
	return out;
}
