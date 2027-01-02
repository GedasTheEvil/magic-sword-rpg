#include "character.h"
#include "damage.h"
#include "magic.h"
#include "weapon_ranks.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "class_row.h"
#include "party_tables.h"
#include "../world/map_lines.h"
#include "award_row.h"
#include "quest_row.h"
#include "../world/tables.h"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <limits>
#include <utility>

// --- Health, mana, conditions ---

int attributeBonus(const PartyTables& tables, int value) {
	int bonus = 0;
	for (const BonusStep& step : tables.bonusSteps) {
		if (value < step.from)
			break;
		bonus = step.bonus;
	}
	return bonus;
}

int maxHealth(const PartyTables& tables, const ClassRow& row, int level, int endurance) {
	return row.health + level * std::max(1, row.healthGain + attributeBonus(tables, endurance));
}

int maxMana(const PartyTables& tables, const ClassRow& row, int level, int intellect, int personality) {
	int bonus = 0;
	switch (row.casting) {
	case Casting::None:
		return 0;
	case Casting::Intellect:
		bonus = attributeBonus(tables, intellect);
		break;
	case Casting::Personality:
		bonus = attributeBonus(tables, personality);
		break;
	case Casting::Both:
		bonus = (attributeBonus(tables, intellect) + attributeBonus(tables, personality)) / 2;
		break;
	}
	return row.mana + level * std::max(1, row.manaGain + bonus);
}

int bodybuildingBonus(const ClassRow& row, const Character& c) {
	return skillPower(c.skill(Skill::Bodybuilding)) * row.healthGain;
}

int meditationBonus(const ClassRow& row, const Character& c) {
	return row.casting == Casting::None ? 0 : skillPower(c.skill(Skill::Meditation)) * row.manaGain;
}

int learningPercent(const Character& c) {
	const int power = skillPower(c.skill(Skill::Learning));
	return power > 0 ? 9 + power : 0;
}

int learnedExperience(const Character& c, int xp) { return xp + xp * learningPercent(c) / 100; }

int giveExperience(Character& c, int xp) {
	const int got = learnedExperience(c, xp);
	c.experience += got;
	return got;
}

int armsmasterAttack(const Character& c, bool armed) {
	const SkillLevel k = c.skill(Skill::Armsmaster);
	if (!armed || k.level < 1)
		return 0;
	return k.rank == Rank::Grandmaster ? 2 * k.level : k.level;
}

int armsmasterDamage(const Character& c, bool armed) {
	const SkillLevel k = c.skill(Skill::Armsmaster);
	if (!armed || k.level < 1 || k.rank < Rank::Master)
		return 0;
	return k.rank == Rank::Grandmaster ? 2 * k.level : k.level;
}

int armsmasterSpeed(const Character& c, bool armed) {
	const SkillLevel k = c.skill(Skill::Armsmaster);
	return armed && k.level >= 1 && k.rank >= Rank::Expert ? k.level : 0;
}

void updateMaxima(const PartyTables& tables, Character& c) {
	const ClassRow* row = tables.classRow(c.classId);
	if (row == nullptr)
		return;
	c.skillBonus = row->skillBonus;
	c.flatResist = row->flatResist;
	c.healthMax = maxHealth(tables, *row, c.level, c.attribute(Attribute::Endurance)) + bodybuildingBonus(*row, c);
	c.manaMax = maxMana(tables, *row, c.level, c.attribute(Attribute::Intellect), c.attribute(Attribute::Personality)) +
				meditationBonus(*row, c);
}

void changeClass(const PartyTables& tables, Character& c, const ClassRow& to) {
	const int health = c.healthMax, mana = c.manaMax;
	updateMaxima(tables, c); // both without the gear: the difference is the class's
	const int healthBefore = c.healthMax, manaBefore = c.manaMax;
	if (const ClassRow* from = tables.classRow(c.classId))
		for (size_t r = 0; r < c.resist.size(); r++)
			c.resist[r] += to.resist[r] - from->resist[r];
	c.classId = to.id;
	updateMaxima(tables, c);
	const int moreHealth = c.healthMax - healthBefore, moreMana = c.manaMax - manaBefore;
	c.healthMax = health + moreHealth;
	c.manaMax = mana + moreMana;
	if (conscious(c))
		c.health += std::max(moreHealth, 0);
	c.mana += std::max(moreMana, 0);
	c.health = std::min(c.health, c.healthMax);
	c.mana = std::min(c.mana, c.manaMax);
}

Condition worstCondition(const PartyTables& tables, const std::bitset<CONDITIONS>& conditions) {
	Condition worst = Condition::Good;
	for (int i = 0; i < CONDITIONS; i++) {
		const auto c = static_cast<Condition>(i);
		if (conditions.test(static_cast<size_t>(i)) && tables.condition(c).severity > tables.condition(worst).severity)
			worst = c;
	}
	return worst;
}

void updateHealthConditions(Character& c) {
	const auto unconscious = static_cast<size_t>(Condition::Unconscious);
	const auto dead = static_cast<size_t>(Condition::Dead);
	if (!c.conditions.test(dead) && strongestBuff(c, SpellEffect::HoldSoul, Skill::None) != nullptr)
		c.health = std::max(c.health, 1 - c.attribute(Attribute::Endurance)); // plan magic-expert-effects
	if (c.health <= -c.attribute(Attribute::Endurance) && !c.conditions.test(dead)) {
		c.conditions.set(dead);
		c.conditionSince[dead] = 0.0; // now: stampDeaths (plan magic-master-self)
	}
	c.conditions.set(unconscious, c.health <= 0 && !c.conditions.test(dead));
}

void loseHealth(Character& c, int amount) {
	c.health -= std::max(amount, 0);
	updateHealthConditions(c);
}

// --- Buffs (plan magic-normal-spells) ---

const Buff* strongestBuff(const Character& c, SpellEffect effect, Skill school) {
	const Buff* best = nullptr;
	for (const Buff& b : c.buffs)
		if (b.effect == effect && (effect != SpellEffect::Resist || b.school == school) &&
			(best == nullptr || b.amount > best->amount))
			best = &b;
	return best;
}

int buffAmount(const Character& c, SpellEffect effect, Skill school) {
	const Buff* best = strongestBuff(c, effect, school);
	return best != nullptr ? best->amount : 0;
}

std::string buffName(const Tables& tables, const Buff& buff) {
	if (const SpellRow* spell = tables.spell(buff.spell))
		return spell->name;
	const ItemRow* potion = tables.item(buff.spell);
	return potion != nullptr ? potion->name : std::string{};
}

const Buff* partyBuff(const Party& party, SpellEffect effect) {
	const auto it = std::ranges::find(party.buffs, effect, &Buff::effect);
	return it == party.buffs.end() ? nullptr : &*it;
}

void addBuff(std::vector<Buff>& to, Buff buff) {
	if (const auto it = std::ranges::find(to, buff.spell, &Buff::spell); it != to.end())
		*it = std::move(buff);
	else
		to.push_back(std::move(buff));
}

void addBuffs(std::vector<Buff>& to, const std::vector<Buff>& buffs) {
	if (buffs.empty())
		return;
	std::erase_if(to, [&](const Buff& b) { return b.spell == buffs.front().spell; });
	to.insert(to.end(), buffs.begin(), buffs.end());
}

std::vector<std::string> expireBuffs(Party& party, double now) {
	std::vector<std::string> ended;
	const auto end = [&](std::vector<Buff>& buffs) {
		for (const Buff& b : buffs)
			if (b.until <= now && !std::ranges::contains(ended, b.spell))
				ended.push_back(b.spell);
		std::erase_if(buffs, [&](const Buff& b) { return b.until <= now; });
	};
	end(party.buffs);
	for (Character& c : party.members)
		end(c.buffs);
	return ended;
}

bool setCondition(Character& c, Condition condition, double now) {
	if (std::ranges::any_of(c.buffs, [&](const Buff& b) {
			return b.effect == SpellEffect::Cure && b.condition == condition;
		}))
		return false; // a cure's guard (Steady Mind's from master)
	c.conditions.set(static_cast<size_t>(condition));
	c.conditionSince[static_cast<size_t>(condition)] = now;
	return true;
}

// --- Selection ---

bool conscious(const Character& c) {
	return std::ranges::none_of(
		std::array{Condition::Unconscious, Condition::Dead, Condition::Stoned, Condition::Paralysed},
		[&](Condition k) { return c.conditions.test(static_cast<size_t>(k)); }
	);
}

bool canAct(const PartyTables& tables, const Character& c) {
	return tables.condition(worstCondition(tables, c.conditions)).severity <
		   tables.condition(Condition::Unconscious).severity;
}

int selectMember(const PartyTables& tables, const Party& party, int selected, int wanted) {
	if (wanted < 0 || wanted >= PARTY_SIZE)
		return selected;
	return canAct(tables, party.members[static_cast<size_t>(wanted)]) ? wanted : selected;
}

int keepSelection(const PartyTables& tables, const Party& party, int selected) {
	const int from = std::clamp(selected, 0, PARTY_SIZE - 1);
	for (int step = 0; step < PARTY_SIZE; step++) {
		const int i = (from + step) % PARTY_SIZE;
		if (canAct(tables, party.members[static_cast<size_t>(i)]))
			return i;
	}
	return -1;
}

// --- Skills ---

RankCheck canRaiseRank(const PartyTables& tables, const ClassRow& row, Skill skill, SkillLevel known) {
	if (known.level < 1)
		return RankCheck::NotKnown;
	if (known.rank == Rank::Grandmaster)
		return RankCheck::Top;
	const auto next = static_cast<Rank>(std::to_underlying(known.rank) + 1);
	const std::optional<Rank> max = row.maxRank[static_cast<size_t>(skill)];
	if (!max || *max < next)
		return RankCheck::ClassMax;
	if (known.level < tables.rankLevel[static_cast<size_t>(next)])
		return RankCheck::LevelTooLow;
	return RankCheck::Ok;
}

void giveSkill(const PartyTables& tables, Character& c, Skill skill, Rank rank) {
	SkillLevel& known = c.skills[static_cast<size_t>(skill)];
	known.level = std::max(known.level, tables.rankLevel[static_cast<size_t>(rank)]);
	known.rank = rank;
}

RaiseCheck canRaiseSkill(const Character& c, Skill skill) {
	const SkillLevel& known = c.baseSkill(skill);
	if (known.level < 1)
		return RaiseCheck::NotKnown;
	return c.skillPoints >= skillRaiseCost(known.level) ? RaiseCheck::Ok : RaiseCheck::Points;
}

RaiseCheck raiseSkill(Character& c, Skill skill) {
	const RaiseCheck check = canRaiseSkill(c, skill);
	if (check == RaiseCheck::Ok) {
		SkillLevel& known = c.skills[static_cast<size_t>(skill)];
		c.skillPoints -= skillRaiseCost(known.level);
		known.level++;
	}
	return check;
}

// --- Creation ---

int pointsLeft(const ClassRow& row, const std::array<int, ATTRIBUTES>& attributes) {
	int left = row.bonusPoints;
	for (int a = 0; a < ATTRIBUTES; a++)
		left -= attributes[static_cast<size_t>(a)] - row.attributes[static_cast<size_t>(a)].base;
	return left;
}

std::vector<std::string> creationErrors(const PartyTables& tables, const CreationChoice& choice) {
	std::vector<std::string> errors;
	if (choice.name.find_first_not_of(' ') == std::string::npos)
		errors.emplace_back("name: none");
	const ClassRow* row = tables.classRow(choice.classId);
	if (row == nullptr) {
		errors.push_back("class: no class '" + choice.classId + "'");
		return errors;
	}
	if (row->tier != 1) {
		errors.push_back("class: '" + choice.classId + "' is a promotion (tier " + std::to_string(row->tier) + ")");
		return errors;
	}
	for (int a = 0; a < ATTRIBUTES; a++) {
		const AttributeRange& range = row->attributes[static_cast<size_t>(a)];
		const int value = choice.attributes[static_cast<size_t>(a)];
		if (value < range.min || value > range.max)
			errors.push_back(
				std::format(
					"{}: {} is not in {} to {}",
					ATTRIBUTE_NAMES[static_cast<size_t>(a)],
					value,
					range.min,
					range.max
				)
			);
	}
	if (const int left = pointsLeft(*row, choice.attributes); left < 0)
		errors.push_back(std::format("{} bonus points over the class's {}", -left, row->bonusPoints));
	if (choice.picks.size() != STARTING_SKILLS)
		errors.push_back(std::format("skills: {} picked, not {}", choice.picks.size(), STARTING_SKILLS));
	for (size_t i = 0; i < choice.picks.size(); i++) {
		const Skill s = choice.picks[i];
		const std::string name = SKILL_NAMES[static_cast<size_t>(s)];
		if (std::ranges::contains(row->fixedSkills, s))
			errors.push_back("skills: '" + name + "' is a fixed one of the class");
		else if (!std::ranges::contains(row->pickSkills, s))
			errors.push_back("skills: '" + name + "' is not on the class's list");
		else if (std::ranges::contains(choice.picks.begin(), choice.picks.begin() + static_cast<std::ptrdiff_t>(i), s))
			errors.push_back("skills: '" + name + "' twice");
	}
	return errors;
}

Character createCharacter(const PartyTables& tables, const CreationChoice& choice) {
	Character c;
	c.name = choice.name;
	c.portrait = choice.portrait;
	c.sex = choice.sex;
	c.classId = choice.classId;
	c.attributes = choice.attributes;
	c.homeland = homelandOf(tables, choice);
	const ClassRow* row = tables.classRow(choice.classId);
	// Known from birth: by homeland (plan knowledge-per-person) or by class (plan foraging-knowledge: a herbalist).
	for (const KnowledgeRow& k : tables.knowledge)
		if (k.start[static_cast<size_t>(c.homeland)] ||
			(row != nullptr && std::ranges::contains(k.startClasses, tables.baseClass(*row).id)))
			c.awards.push_back(k.id);
	if (row == nullptr)
		return c;
	for (Skill s : row->fixedSkills)
		c.skills[static_cast<size_t>(s)].level = 1;
	for (Skill s : choice.picks)
		c.skills[static_cast<size_t>(s)].level = 1;
	c.resist = row->resist;
	c.age = choice.age > 0 ? choice.age : tables.baseClass(*row).age;
	updateMaxima(tables, c);
	c.health = c.healthMax;
	c.mana = c.manaMax;
	return c;
}

Party defaultParty(const PartyTables& tables) {
	Party party;
	for (size_t i = 0; i < party.members.size() && i < tables.defaultParty.size(); i++)
		party.members[i] = createCharacter(tables, tables.defaultParty[i]);
	party.gold = START_GOLD;
	return party;
}

std::vector<std::string>
giveSkillItems(const Tables& tables, const PartyTables& partyTables, const std::string& mediaDir, Character& c) {
	std::vector<std::string> problems;
	for (const SkillRow& row : partyTables.skills) {
		if (row.startItem.empty() || c.skill(row.skill).level <= 0)
			continue;
		const ItemRow* item = tables.item(row.startItem);
		if (item == nullptr) {
			problems.push_back(
				"skills.tsv:" + std::to_string(row.line) + ": start_item: no item '" + row.startItem + "'"
			);
			continue;
		}
		const ItemCells cells = itemCellsOf(*item, mediaDir);
		const std::optional<std::pair<int, int>> at = c.inventory.freeCell(cells);
		if (!at || !c.inventory.place(knownItem(*item), at->first, at->second, cells))
			problems.push_back(
				"skills.tsv: no room for the " + item->name + " (a skill's item) in " + c.name + "'s grid"
			);
	}
	return problems;
}

void giveStartingItems(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::string& tablesDir,
	const std::string& mediaDir,
	Party& party,
	std::vector<std::string>& errors
) {
	MapErrors fileErrors(tablesDir + "/party_default.tsv");
	// The item of each skill the character has (plan skill-starting-items), before the place's extras.
	for (Character& c : party.members)
		for (std::string& problem : giveSkillItems(tables, partyTables, mediaDir, c))
			if (problem = tablesDir + "/" + problem; !std::ranges::contains(errors, problem))
				errors.push_back(std::move(problem));
	for (size_t i = 0; i < party.members.size() && i < partyTables.defaultParty.size(); i++) {
		const CreationChoice& choice = partyTables.defaultParty[i];
		for (const std::string& text : choice.items) {
			std::string why;
			const std::optional<Item> item = parseItem(tables, text, why);
			if (!item) {
				fileErrors.add(choice.line, "items: " + why);
				continue;
			}
			const ItemCells cells = itemCellsOf(*tables.item(item->id), mediaDir);
			InventoryGrid& grid = party.members[i].inventory;
			const std::optional<std::pair<int, int>> at = grid.freeCell(cells);
			if (!at || !grid.place(*item, at->first, at->second, cells))
				fileErrors.add(choice.line, "items: no room for '" + text + "' in " + choice.name + "'s grid");
		}
	}
	// A caster's first spell (plan magic-normal-spells): per magic school it knows, the rune stone (else the book)
	// of the school's cheapest normal spell, to read from the grid. Only one the caster can read (plan letters-runes:
	// a Missionary's Latin book, a Sorcerer's rune stone); reading neither (a Slavic Hunter), the caster knows the
	// spell from the start: its master taught it by word.
	for (size_t i = 0; i < party.members.size(); i++) {
		Character& c = party.members[i];
		for (const Skill school : knownSchools(partyTables, c)) {
			const SpellRow* spell = firstSpell(tables, school);
			if (spell == nullptr || teacherOf(tables, spell->id) == nullptr)
				continue; // no spell of the school yet (light, dark)
			const ItemRow* row = teacherOf(tables, spell->id, &c);
			if (row == nullptr) {
				if (!knowsSpell(c, spell->id))
					c.spells.push_back(spell->id);
				continue;
			}
			const ItemCells cells = itemCellsOf(*row, mediaDir);
			const std::optional<std::pair<int, int>> at = c.inventory.freeCell(cells);
			if (!at || !c.inventory.place(Item{row->id}, at->first, at->second, cells))
				fileErrors.add(
					i < partyTables.defaultParty.size() ? partyTables.defaultParty[i].line : 0,
					"no room for the " + row->name + " (the first spell) in " + c.name + "'s grid"
				);
		}
	}
	// The main line's opening (plan invitation-letter): a quest with no giver is the party's from the start.
	for (const QuestRow& q : partyTables.quests) {
		if (!q.giver.empty())
			continue;
		party.quests[q.id].given = true;
		for (const auto& [id, n] : q.goal.items)
			if (const ItemRow* row = tables.item(id))
				for (int k = 0; k < n; k++)
					if (putInGrids(tables, party, 0, *row, itemCellsOf(*row, mediaDir)) < 0)
						fileErrors.add(0, "no room for the " + row->name + " (quest " + q.id + ") in the grids");
	}
	errors.insert(errors.end(), fileErrors.all().begin(), fileErrors.all().end());
}

bool carries(const Party& party, std::string_view item) {
	auto isIt = [&](const Item& i) { return i.id == item; };
	return std::ranges::any_of(party.members, [&](const Character& c) {
		return std::ranges::any_of(c.doll, isIt) ||
			   std::ranges::any_of(c.inventory.items(), [&](const PlacedItem& p) { return isIt(p.item); });
	});
}

void takeAway(Party& party, std::string_view item) {
	auto isIt = [&](const PlacedItem& p) { return p.item.id == item; };
	for (Character& c : party.members) {
		for (Item& worn : c.doll)
			if (worn.id == item)
				worn = {};
		for (auto it = std::ranges::find_if(c.inventory.items(), isIt); it != c.inventory.items().end();
			 it = std::ranges::find_if(c.inventory.items(), isIt))
			c.inventory.take(it->x, it->y);
	}
}

int putInGrids(const Tables& tables, Party& party, int selected, const ItemRow& item, ItemCells cells) {
	return putInGrids(party, selected, foundItem(tables, item.id), cells);
}

int putInGrids(Party& party, int selected, const Item& item, ItemCells cells) {
	for (int n = 0; n < PARTY_SIZE; n++) {
		const int member = (std::max(selected, 0) + n) % PARTY_SIZE;
		InventoryGrid& grid = party.members[static_cast<size_t>(member)].inventory;
		if (const auto at = grid.freeCell(cells)) {
			grid.place(item, at->first, at->second, cells);
			return member;
		}
	}
	return -1;
}

// --- Equipping ---

namespace {

const ItemRow* itemAt(const Tables& tables, const Character& c, int position) {
	const Item& item = c.doll[static_cast<size_t>(position)];
	return item.empty() ? nullptr : tables.item(item.id);
}

// The doll position of a covered slot (not a ring's: an item covers no ring).
int positionOf(Slot slot) { return static_cast<int>(slot); }

// The slots the item takes worn at `to`: its own and the others it covers for this character; a weapon in the off
// hand (plan weapon-armour-ranks) that one alone.
std::vector<Slot> takenSlots(const Character& c, const ItemRow& item, Slot to) {
	if (item.slot != to)
		return {to};
	std::vector<Slot> slots;
	std::ranges::copy_if(item.covers, std::back_inserter(slots), [&](Slot s) { return takesSlot(c, item, s); });
	return slots;
}

} // namespace

int coveredBy(const Tables& tables, const Character& c, int position) {
	if (position < 0 || position >= DOLL_POSITIONS)
		return -1;
	if (!c.doll[static_cast<size_t>(position)].empty())
		return position;
	if (slotOf(position) == Slot::Ring)
		return -1;
	for (int p = 0; p < static_cast<int>(Slot::Ring); p++) {
		const ItemRow* item = itemAt(tables, c, p);
		if (item != nullptr && takesSlot(c, *item, slotOf(position)))
			return p;
	}
	return -1;
}

EquipCheck canEquip(const Tables& tables, const Character& c, const ItemRow& item, int position) {
	if (!item.slot)
		return EquipCheck::NotWorn;
	if (position < 0 || position >= DOLL_POSITIONS)
		return EquipCheck::WrongSlot;
	const Slot to = slotOf(position);
	if (to != *item.slot && (to != Slot::OffHand || !offHandWeapon(c, item))) // plan weapon-armour-ranks
		return EquipCheck::WrongSlot;
	if (item.skill != Skill::None && c.skill(item.skill).level < 1)
		return EquipCheck::SkillMissing;
	if (item.skill != Skill::None && c.skill(item.skill).rank < item.rank)
		return EquipCheck::RankTooLow;
	if (coveredBy(tables, c, position) >= 0)
		return EquipCheck::SlotTaken;
	for (Slot s : takenSlots(c, item, to))
		if (s != Slot::Ring && coveredBy(tables, c, positionOf(s)) >= 0)
			return EquipCheck::SlotTaken;
	return EquipCheck::Ok;
}

EquipCheck equip(const Tables& tables, Character& c, const Item& item, int position) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr)
		return EquipCheck::NotWorn;
	const EquipCheck check = canEquip(tables, c, *row, position);
	if (check == EquipCheck::Ok)
		c.doll[static_cast<size_t>(position)] = item;
	return check;
}

Item unequip(const Tables& tables, Character& c, int position) {
	const int at = coveredBy(tables, c, position);
	if (at < 0)
		return {};
	return std::exchange(c.doll[static_cast<size_t>(at)], {});
}

std::vector<int> inTheWay(const Tables& tables, const Character& c, const ItemRow& item, int position) {
	std::vector<int> out;
	if (position < 0 || position >= DOLL_POSITIONS)
		return out;
	const Slot to = slotOf(position);
	const auto add = [&](int p) {
		if (const int at = coveredBy(tables, c, p); at >= 0 && !std::ranges::contains(out, at))
			out.push_back(at);
	};
	add(position);
	for (Slot s : takenSlots(c, item, to))
		if (s != Slot::Ring)
			add(positionOf(s));
	return out;
}

// --- Drinking ---

int potionAmount(const ItemRow& row, int power) {
	return row.potionAmount + (row.perPower > 0 ? std::max(power, 0) / row.perPower : 0);
}

std::vector<Buff> potionBuffs(const ItemRow& row, int power, double now) {
	Buff buff;
	buff.spell = row.id;
	buff.amount = potionAmount(row, power);
	const bool slow = row.potion == PotionEffect::Regen || row.potion == PotionEffect::RegenMana;
	buff.until = now + (slow ? REGEN_POTION_MINUTES_PER_POWER : POTION_MINUTES_PER_POWER) * std::max(power, 1);
	std::vector<Buff> buffs;
	const auto give = [&](SpellEffect effect, Skill school = Skill::None) {
		buff.effect = effect;
		buff.school = school;
		buffs.push_back(buff);
	};
	switch (row.potion) {
	case PotionEffect::Might:
		give(SpellEffect::Might);
		break;
	case PotionEffect::Attack:
		give(SpellEffect::Bless);
		break;
	case PotionEffect::Damage:
		give(SpellEffect::Damage);
		break;
	case PotionEffect::Armour:
		give(SpellEffect::StoneSkin);
		break;
	case PotionEffect::Regen:
		give(SpellEffect::Regen);
		break;
	case PotionEffect::RegenMana:
		give(SpellEffect::RegenMana);
		break;
	case PotionEffect::Resist:
		give(SpellEffect::Resist, DAMAGE_KINDS[static_cast<size_t>(row.resist)].school);
		if (row.resistToo)
			give(SpellEffect::Resist, DAMAGE_KINDS[static_cast<size_t>(*row.resistToo)].school);
		break;
	default:
		break;
	}
	return buffs;
}

Drink drink(const Tables& tables, Character& c, const Item& item, double now) {
	const ItemRow* row = tables.item(item.id);
	const std::string name = itemName(tables, item);
	if (row == nullptr || row->kind != ItemKind::Potion)
		return {false, std::format("{} cannot be drunk", name)};
	if (c.conditions.test(static_cast<size_t>(Condition::Dead)))
		return {false, std::format("{} is dead", c.name)};
	const int amount = potionAmount(*row, item.power);
	switch (row->potion) {
	case PotionEffect::Heal:
		c.health = std::min(c.health + amount, std::max(c.health, c.healthMax));
		updateHealthConditions(c);
		break;
	case PotionEffect::Mana:
		c.mana = std::min(c.mana + amount, std::max(c.mana, c.manaMax));
		break;
	case PotionEffect::CurePoison:
		c.conditions.reset(static_cast<size_t>(Condition::Poisoned));
		break;
	case PotionEffect::Poison:
		setCondition(c, Condition::Poisoned, now);
		break;
	case PotionEffect::Might:
	case PotionEffect::Resist:
	case PotionEffect::Attack:
	case PotionEffect::Damage:
	case PotionEffect::Armour:
	case PotionEffect::Regen:
	case PotionEffect::RegenMana:
		addBuffs(c.buffs, potionBuffs(*row, item.power, now));
		break;
	case PotionEffect::Harden: // on an item, not in the drinker (plan alchemy-master)
	case PotionEffect::None:
		break;
	}
	std::string text = std::format("{} drinks the {}", c.name, name);
	if (!row->says.empty())
		text += ": " + row->says;
	return {true, std::move(text)};
}

namespace {

// "1 day of food", "2 skill points".
std::string counted(int n, std::string_view one, std::string_view more) {
	return std::format("{} {}", n, n == 1 ? one : more);
}

} // namespace

Use useItem(Party& party, int member, const ItemRow& item) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (item.use == ItemUse::None)
		return {false, std::format("{} cannot be used", item.name)};
	if (c.conditions.test(static_cast<size_t>(Condition::Dead)))
		return {false, std::format("{} is dead", c.name)};
	if (item.use == ItemUse::Food) {
		party.food += item.useAmount;
		return {
			true,
			std::format("{} eats the {}: {}", c.name, item.name, counted(party.food, "day of food", "days of food"))
		};
	}
	c.skillPoints += item.useAmount;
	return {true, std::format("{} feels lucky: {}", c.name, counted(item.useAmount, "skill point", "skill points"))};
}

std::string useText(const ItemRow& item) {
	switch (item.use) {
	case ItemUse::Food:
		return "Use: " + counted(item.useAmount, "day of food", "days of food") + " for the party";
	case ItemUse::SkillPoints:
		return "Use: " + counted(item.useAmount, "skill point", "skill points") + " for the one who uses it";
	case ItemUse::None:
		break;
	}
	return {};
}

// --- Identifying ---

int identifyPower(SkillLevel known) {
	if (known.level < 1)
		return 0;
	if (known.rank == Rank::Grandmaster)
		return std::numeric_limits<int>::max();
	return known.level * (static_cast<int>(known.rank) + 1);
}

IdentifyCheck canIdentify(const Tables& tables, const Character& c, const Item& item) {
	if (item.identified)
		return IdentifyCheck::Known;
	const SkillLevel known = c.skill(Skill::IdentifyItem);
	if (known.level < 1)
		return IdentifyCheck::NoSkill;
	return identifyPower(known) >= identifyDifficulty(tables, item) ? IdentifyCheck::Ok : IdentifyCheck::TooHard;
}

IdentifyCheck identify(const Tables& tables, Character& c, Item& item) {
	const IdentifyCheck check = canIdentify(tables, c, item);
	if (check == IdentifyCheck::Ok)
		item.identified = true;
	return check;
}

std::string identifyText(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& item,
	IdentifyCheck check
) {
	const std::string& skill = partyTables.skill(Skill::IdentifyItem).name;
	switch (check) {
	case IdentifyCheck::Ok:
		return std::format("{} identifies the {}", c.name, itemName(tables, item));
	case IdentifyCheck::Known:
		return {};
	case IdentifyCheck::NoSkill:
		return std::format("{} has no {} skill", c.name, skill);
	case IdentifyCheck::TooHard:
		// What it takes is the player's to find out (plan identify-no-hint).
		return std::format("{} cannot identify the {}", c.name, itemName(tables, item));
	}
	return {};
}

// --- Repairing ---

int repairPower(SkillLevel known) { return identifyPower(known); }

RepairCheck canRepair(const Tables& tables, const Character& c, const Item& item) {
	if (!item.broken)
		return RepairCheck::NotBroken;
	const SkillLevel known = c.skill(Skill::Repair);
	if (known.level < 1)
		return RepairCheck::NoSkill;
	return repairPower(known) >= repairDifficulty(tables, item) ? RepairCheck::Ok : RepairCheck::TooHard;
}

int bestRepairer(const Party& party) {
	int best = -1;
	for (int i = 0; i < PARTY_SIZE; i++) {
		const Character& c = party.members[static_cast<size_t>(i)];
		if (conscious(c) &&
			(best < 0 || repairPower(c.skill(Skill::Repair)) >
							 repairPower(party.members[static_cast<size_t>(best)].skill(Skill::Repair))))
			best = i;
	}
	return best;
}

std::string repairByParty(const Tables& tables, const PartyTables& partyTables, Party& party, Item& item) {
	if (!item.broken)
		return {};
	const std::string& skill = partyTables.skill(Skill::Repair).name;
	const std::string name = itemName(tables, item);
	const int who = bestRepairer(party);
	if (who < 0)
		return std::format("Nobody in the party can mend the {}", name);
	const Character& c = party.members[static_cast<size_t>(who)];
	switch (canRepair(tables, c, item)) {
	case RepairCheck::Ok:
		item.broken = false;
		return std::format("{} mends the {}", c.name, name);
	case RepairCheck::NotBroken:
		return {};
	case RepairCheck::NoSkill:
		return std::format("Nobody in the party has the {} skill", skill);
	case RepairCheck::TooHard:
		break;
	}
	return std::format(
		"The {} needs {} {}: best is {} with {}",
		name,
		skill,
		repairDifficulty(tables, item),
		c.name,
		repairPower(c.skill(Skill::Repair))
	);
}

// --- The dump ---

std::string partyDump(const PartyTables& tables, const Party& party) {
	std::string out = std::format("Party: {} gold\n", party.gold);
	for (const Character& c : party.members) {
		const ClassRow* row = tables.classRow(c.classId);
		out += std::format(
			"{} ({}, {} level {}): health {}/{}, mana {}/{}, {}\n",
			c.name,
			SEX_NAMES[static_cast<size_t>(c.sex)],
			row != nullptr ? className(*row, c.sex) : c.classId,
			c.level,
			c.health,
			c.healthMax,
			c.mana,
			c.manaMax,
			tables.condition(worstCondition(tables, c.conditions)).name
		);
		out += " ";
		for (int a = 0; a < ATTRIBUTES; a++)
			out += std::format(
				" {} {} ({:+})",
				ATTRIBUTE_NAMES[static_cast<size_t>(a)],
				c.attributes[static_cast<size_t>(a)],
				attributeBonus(tables, c.attributes[static_cast<size_t>(a)])
			);
		out += "\n  skills:";
		for (int s = 1; s < SKILLS; s++) {
			const SkillLevel& known = c.skills[static_cast<size_t>(s)];
			if (known.level > 0)
				out += std::format(
					" {} {} {},",
					tables.skill(static_cast<Skill>(s)).name,
					known.level,
					tables.rankName[static_cast<size_t>(known.rank)]
				);
		}
		if (out.back() == ',')
			out.pop_back();
		out += "\n  resist:";
		for (int r = 0; r < RESISTANCES; r++)
			out += std::format(" {} {}", RESISTANCE_NAMES[static_cast<size_t>(r)], c.resist[static_cast<size_t>(r)]);
		out += std::format("\n  age {}", c.age);
		out += "\n";
	}
	return out;
}
