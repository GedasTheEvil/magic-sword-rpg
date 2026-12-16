#include "magic.h"
#include "character_stats.h"
#include "combat.h"
#include "../world/game_time.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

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

DamageType schoolDamage(Skill school) {
	switch (school) {
	case Skill::Fire:
		return DamageType::Fire;
	case Skill::Air:
		return DamageType::Air;
	case Skill::Water:
		return DamageType::Water;
	case Skill::Earth:
		return DamageType::Earth;
	case Skill::Spirit:
		return DamageType::Spirit;
	case Skill::Mind:
		return DamageType::Mind;
	case Skill::Body:
		return DamageType::Body;
	case Skill::Light:
		return DamageType::Light;
	case Skill::Dark:
		return DamageType::Dark;
	default:
		return DamageType::Physical;
	}
}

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

const ItemRow* teacherOf(const Tables& tables, std::string_view spell) {
	const ItemRow* book = nullptr;
	for (const ItemRow& item : tables.items) {
		if (item.teaches != spell)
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
	case CastCheck::Mana:
		return std::format("{} has too little mana for {} ({} of {})", c.name, spell.name, c.mana, spell.mana);
	case CastCheck::Recovering:
		return std::format("{} is not ready yet", c.name);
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

double lengthMinutes(const SpellRow& spell, SkillLevel known) {
	const SpellLength& l = spell.length[rankIndex(known.rank)];
	return l.set ? static_cast<double>(l.minutes + l.perLevel * known.level) : 0.0;
}

float spellRecovery(const Tables& tables, const PartyTables& partyTables, const Character& c, const SpellRow& spell) {
	const float base = spell.recovery[rankIndex(schoolSkill(c, spell.school).rank)];
	const int speed = attributeBonus(partyTables, currentAttribute(tables, c, Attribute::Speed));
	return base * std::max(CombatTuning::MIN_RECOVERY, 1.f - CombatTuning::SPEED_POINT * static_cast<float>(speed));
}

PartyCast castOnParty(
	const Tables& /*tables*/,
	const PartyTables& /*partyTables*/,
	Party& party,
	int caster,
	int target,
	const SpellRow& spell,
	double now,
	Rng& rng
) {
	Character& c = party.members[static_cast<size_t>(caster)];
	const SkillLevel known = schoolSkill(c, spell.school);
	const auto rank = known.rank;
	const double until = now + lengthMinutes(spell, known);
	const std::vector<int> whom = reached(spell, rank, target);
	const std::string on = wholeParty(spell, rank) ? "the party"
						   : whom.empty()		   ? "no one"
												   : party.members[static_cast<size_t>(whom[0])].name;
	const auto buff = [&](int amount) { return Buff{spell.id, spell.effect, spell.school, rank, amount, until}; };
	switch (spell.effect) {
	case SpellEffect::Light:
		addBuff(party.buffs, buff(static_cast<int>(spell.size[rankIndex(rank)].value_or(6.f))));
		return {true, std::format("{} casts {}: a light round the party", c.name, spell.name)};
	case SpellEffect::FarSight:
	case SpellEffect::FeatherFall:
	case SpellEffect::SeeLife:
		addBuff(party.buffs, buff(0));
		return {true, std::format("{} casts {} on the party, for {}", c.name, spell.name, lengthText(until - now))};
	case SpellEffect::Resist:
	case SpellEffect::MaxHealth:
	case SpellEffect::StoneSkin:
	case SpellEffect::Bless:
	case SpellEffect::MaxMana: {
		const int amount = rollAmount(spell, known, 0, rng);
		for (const int i : whom)
			addBuff(party.members[static_cast<size_t>(i)].buffs, buff(amount));
		return {
			!whom.empty(),
			std::format("{} casts {} on {}: +{} for {}", c.name, spell.name, on, amount, lengthText(until - now))
		};
	}
	case SpellEffect::CureFear: {
		int cured = 0;
		for (const int i : whom) {
			Character& t = party.members[static_cast<size_t>(i)];
			cured += t.conditions.test(static_cast<size_t>(Condition::Afraid)) ? 1 : 0;
			t.conditions.reset(static_cast<size_t>(Condition::Afraid));
			if (until > now) // master up: a guard against fear
				addBuff(t.buffs, buff(0));
		}
		if (until > now)
			return {
				true,
				std::format("{} casts {} on {}: no fear for {}", c.name, spell.name, on, lengthText(until - now))
			};
		return {
			cured > 0,
			cured > 0 ? std::format("{} casts {}: {} calm again", c.name, spell.name, on)
					  : std::format("{} casts {}: {} had no fear", c.name, spell.name, on)
		};
	}
	case SpellEffect::Heal: {
		std::string healed;
		for (const int i : whom) {
			Character& t = party.members[static_cast<size_t>(i)];
			if (t.conditions.test(static_cast<size_t>(Condition::Dead)) ||
				t.conditions.test(static_cast<size_t>(Condition::Stoned)))
				return {false, std::format("{}: {} is beyond a heal", spell.name, t.name)};
			const int amount = rollAmount(spell, known, t.healthMax, rng);
			const int before = t.health;
			t.health = std::min(t.healthMax, t.health + amount); // never past the maximum
			updateHealthConditions(t);
			healed = std::format("{} heals {} for {}", c.name, t.name, t.health - before);
		}
		return {!whom.empty(), healed};
	}
	case SpellEffect::CureWeak: {
		if (whom.empty())
			return {false, std::format("{}: no one to cure", spell.name)};
		Character& t = party.members[static_cast<size_t>(whom[0])];
		if (!t.conditions.test(static_cast<size_t>(Condition::Weak)))
			return {false, std::format("{} casts {}: {} is not weak", c.name, spell.name, t.name)};
		const std::optional<float> limit = spell.size[rankIndex(rank)]; // minutes per level; none: any
		const double age = now - t.conditionSince[static_cast<size_t>(Condition::Weak)];
		if (limit && age > static_cast<double>(*limit) * known.level)
			return {
				false,
				std::format(
					"{}: {}'s weakness is too old (at most {})",
					spell.name,
					t.name,
					lengthText(*limit * known.level)
				)
			};
		t.conditions.reset(static_cast<size_t>(Condition::Weak));
		return {true, std::format("{} cures {}'s weakness", c.name, t.name)};
	}
	case SpellEffect::Bolt:
	case SpellEffect::Sparks:
	case SpellEffect::Tremor:
	case SpellEffect::TurnUndead:
		break; // the fight's
	}
	return {false, {}};
}

std::string spellInfo(const PartyTables& partyTables, const Character& c, const SpellRow& spell) {
	const SkillLevel known = schoolSkill(c, spell.school);
	std::string text = std::format(
		"{} ({} {}): {}\nMana {}",
		spell.name,
		partyTables.skill(spell.school).name,
		partyTables.rankName[rankIndex(spell.rank)],
		spell.text,
		spell.mana
	);
	const SpellAmount& amount = spell.amount[rankIndex(known.rank)];
	if (amount.set) {
		const auto [lo, hi] = amountRange(amount, known.level);
		text += lo == hi ? std::format(", {}", lo) : std::format(", {} - {}", lo, hi);
		if (amount.percent > 0)
			text += std::format(" + {} % of the maximum", amount.percent);
		text += spell.effect == SpellEffect::Bolt || spell.effect == SpellEffect::Sparks ||
						spell.effect == SpellEffect::Tremor || spell.effect == SpellEffect::TurnUndead
					? " damage"
				: spell.effect == SpellEffect::Heal ? " health"
													: "";
	}
	if (const double minutes = lengthMinutes(spell, known); minutes > 0.0)
		text += ", for " + lengthText(minutes);
	text += std::format(
		"\nAt {} {} ({}){}",
		partyTables.skill(spell.school).name,
		known.level,
		partyTables.rankName[rankIndex(known.rank)],
		wholeParty(spell, known.rank) && spell.target == SpellTarget::Character ? ": the whole party" : ""
	);
	return text;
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

std::vector<const SpellRow*> knownSpells(const Tables& tables, const Character& c, Skill school) {
	std::vector<const SpellRow*> out;
	for (const SpellRow& s : tables.spells)
		if (s.school == school && knowsSpell(c, s.id))
			out.push_back(&s);
	return out;
}
