// bin/balance (plan balance-report): what each map pays and how hard it is for a party of a level, by the game's own
// rules, as tab-separated lines for tools/balance.py, which lays them out. It reports, it judges nothing.
//
// The party: the default one, its level's skill points spent in turn on its weapon, its armour, its shield and
// bodybuilding, wearing the best an unranked skill allows of the pieces worth at most --gear gold a level. No spells,
// no enchantments, no promotion: a plain party, the same yardstick everywhere. The numbers are expected values, nothing
// is rolled.
//
// Usage: bin/balance [--gear GOLD] MAP[=LEVEL]...
//   MAP: a map's name or its directory; the maps in the order they are met. LEVEL: the party's there; without it, what
//   the maps before it gave (experienceFor).
// Prints, a line each:
//   map NAME LEVEL MONSTER_XP QUEST_XP CORPSE_GOLD CHEST_GOLD QUEST_GOLD LEVEL_AFTER WEAR
//   monster ID COUNT HP XP BLOWS BITES KILL_SECONDS TEMPER           (of the map line above)
// WEAR: the part of the party's health lost if the map's hostile and territorial ones came one after the other. BLOWS:
// a member's blows or shots to kill it, the misses counted; BITES: its blows to bring a member down (0: it never
// hurts); both the four members' mean. Exit: 0, 1 a table or a map does not load, 2 usage.

#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/chests.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/training.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/rules/quest_row.h"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <map>
#include <optional>
#include <print>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr int DEFAULT_GEAR = 30; // gold a piece may be worth, a level
constexpr double PERCENT = 100.0;

struct Asked {
	std::string name, dir;
	std::optional<int> level;
};

// What a map holds, whichever kind it is.
struct Holds {
	std::vector<PlacedMonster> monsters;
	std::vector<PlacedChest> chests;
	std::set<std::string> people; // npcs.tsv ids found there
};

double mean(const Dice& d) { return (d.min() + d.max()) / 2.0; }

// --- The party ---

// The better of two pieces for the same place: more armour, or more damage a second.
double worth(const ItemRow& item) { return item.damage.count > 0 ? mean(item.damage) / item.recovery : item.armour; }

// Puts on, place by place, the best piece worth at most `gold` (a one-handed weapon for who can carry a shield).
void wearBest(const Tables& tables, Character& c, int gold) {
	const bool shield = c.baseSkill(Skill::Shield).level > 0;
	for (int position = 0; position < static_cast<int>(Slot::Ring); position++) {
		const ItemRow* best = nullptr;
		for (const ItemRow& item : tables.items) {
			if (item.value > gold || item.treasure == 0 || (item.damage.count == 0 && item.armour == 0) ||
				item.rank != Rank::Normal || (shield && item.twoHanded) ||
				(slotOf(position) == Slot::OffHand && item.armour == 0) ||
				canEquip(tables, c, item, position) != EquipCheck::Ok)
				continue;
			if (best == nullptr || worth(item) > worth(*best))
				best = &item;
		}
		if (best != nullptr) {
			Item item;
			item.id = best->id;
			equip(tables, c, item, position);
		}
	}
}

// Skill points from level 2 on, spent on the skills in turn while one can be raised.
void spendPoints(Character& c, const std::vector<Skill>& on) {
	for (int level = 2; level <= c.level; level++)
		c.skillPoints += skillPointsAt(level);
	for (bool raised = true; raised;) {
		raised = false;
		// The lowest first, so that the points spread.
		const auto next = std::ranges::min_element(on, {}, [&](Skill s) { return c.baseSkill(s).level; });
		if (next != on.end())
			raised = raiseSkill(c, *next) == RaiseCheck::Ok;
	}
}

Party partyAt(const Tables& tables, const PartyTables& partyTables, int level, int gear) {
	Party party = defaultParty(partyTables);
	for (Character& c : party.members) {
		c.level = level;
		wearBest(tables, c, gear * level);
		std::vector<Skill> used; // the skills of what it wears
		for (const Item& item : c.doll)
			if (const ItemRow* row = tables.item(item.id);
				row != nullptr && c.baseSkill(row->skill).level > 0 && !std::ranges::contains(used, row->skill))
				used.push_back(row->skill);
		if (c.baseSkill(Skill::Bodybuilding).level > 0)
			used.push_back(Skill::Bodybuilding);
		spendPoints(c, used);
		updateMaxima(tables, partyTables, c);
		c.health = c.healthMax;
	}
	return party;
}

// --- The fight ---

// What a member's attack takes off the monster on average, the misses counted; an arrow each a shot.
double
damageOf(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow, const MonsterRow& m) {
	const Attack a = blow == Blow::Melee ? meleeAttack(tables, partyTables, c) : rangedAttack(tables, partyTables, c);
	if (!a.possible && blow == Blow::Shot)
		return 0.0;
	const double hit = hitChance(
		blowAttack(tables, partyTables, c, blow),
		blowArmour(tables, partyTables, c, blow, m.armour)
	);
	const int resist = m.resist[static_cast<size_t>(DamageType::Physical)];
	return hit * a.arrows * (a.damageMin + a.damageMax) / 2.0 * (PERCENT - resist) / PERCENT;
}

struct Danger {
	double blows = 0.0, bites = 0.0, killSeconds = 0.0;
	double lost = 0.0; // health the party loses while it kills one
};

// The mean damage of its worse attack to `c`, the misses counted.
double damageTo(const Tables& tables, const PartyTables& partyTables, const MonsterRow& m, const Character& c) {
	const double hit = hitChance(m.attack, armourClass(tables, partyTables, c).total());
	const auto felt = [&](const Dice& dice, DamageType type) {
		return mean(dice) * (PERCENT - characterResistance(tables, c, type)) / PERCENT;
	};
	const double bite = hit * felt(m.damage, DamageType::Physical);
	const double shot = m.shotRange > 0.f ? (m.casts() ? 1.0 : hit) * felt(m.shot, m.shotType) : 0.0;
	return std::max(bite, shot);
}

Danger dangerOf(const Tables& tables, const PartyTables& partyTables, const Party& party, const MonsterRow& m) {
	Danger d;
	double perSecond = 0.0, taken = 0.0;
	int strikers = 0, hurt = 0;
	for (const Character& c : party.members) {
		double best = 0.0, dealt = 0.0;
		for (const Blow blow : {Blow::Melee, Blow::Shot})
			if (const double damage = damageOf(tables, partyTables, c, blow, m); damage > 0.0)
				if (const double rate = damage / recoverySeconds(tables, partyTables, c, blow); rate > best) {
					best = rate;
					dealt = damage;
				}
		if (dealt > 0.0) {
			strikers++;
			d.blows += m.hp / dealt;
			perSecond += best;
		}
		if (const double bite = damageTo(tables, partyTables, m, c); bite > 0.0) {
			hurt++;
			d.bites += c.healthMax / bite;
			taken += bite / PARTY_SIZE; // whom it bites is random
		}
	}
	d.blows /= std::max(1, strikers);
	d.bites /= std::max(1, hurt);
	if (perSecond > 0.0)
		d.killSeconds = m.hp / perSecond;
	d.lost = d.killSeconds / monsterRecovery(m) * taken;
	return d;
}

// --- The maps ---

std::optional<Holds> load(const Tables& tables, const std::string& dir, std::vector<std::string>& errors) {
	Holds h;
	if (std::filesystem::exists(dir + "/indoor.map")) {
		const std::optional<IndoorMap> map = loadIndoor(dir, tables, errors);
		if (!map)
			return std::nullopt;
		h.monsters = map->monsters;
		h.chests = map->chests;
		return h;
	}
	const std::optional<Region> region = loadRegion(dir, tables, errors);
	if (!region)
		return std::nullopt;
	h.monsters = region->text.monsters;
	h.chests = region->text.chests;
	for (const PlacedWalker& w : region->text.walkers)
		h.people.insert(w.id);
	for (const RegionDoor& door : region->text.doors)
		for (const NpcRow& npc : tables.npcs)
			if (!door.screen.empty() && npc.building == door.screen)
				h.people.insert(npc.id);
	return h;
}

// Whether the quest counts on this map: a kill quest where its monsters are, any other where it is rewarded.
bool countsOn(const QuestRow& q, const std::string& map, const Holds& holds) {
	if (q.goal.kind == QuestGoal::Kind::Kill)
		return q.goal.map == map;
	return holds.people.contains(q.to.empty() ? q.giver : q.to);
}

// Its experience, without the share of the pieces that cannot be brought yet.
int experienceOf(const QuestRow& q) {
	if (q.goal.pieces.empty())
		return q.experience;
	const auto open = std::ranges::count_if(q.goal.pieces, [](const QuestPiece& p) {
		return p.kind != QuestPiece::Kind::Later;
	});
	return static_cast<int>(q.experience * open / static_cast<std::ptrdiff_t>(q.goal.pieces.size()));
}

double chestGoldMean(const PlacedChest& chest) {
	if (const std::optional<Dice> dice = parseDice(chest.gold))
		return mean(*dice);
	return mean({chest.level, CHEST_GOLD_SIDES, 0}) * CHEST_GOLD_TIMES;
}

int levelAt(std::int64_t experience) {
	int level = 1;
	while (experienceFor(level + 1) <= experience)
		level++;
	return level;
}

std::optional<int> number(std::string_view text) {
	int value = 0;
	const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (error != std::errc{} || end != text.data() + text.size() || value < 1)
		return std::nullopt;
	return value;
}

// One map's lines; the experience it gives goes on to `experience`.
void report(
	const Tables& tables,
	const PartyTables& partyTables,
	const Asked& map,
	const Holds& holds,
	int gear,
	std::set<std::string>& paid,
	std::int64_t& experience
) {
	const int level = map.level.value_or(levelAt(experience));
	experience = std::max(experience, experienceFor(level));
	const Party party = partyAt(tables, partyTables, level, gear);
	std::map<std::string, int> counts;
	std::vector<std::string> order; // as the map names them
	for (const PlacedMonster& m : holds.monsters) {
		if (!counts.contains(m.id))
			order.push_back(m.id);
		counts[m.id] += m.count;
	}
	int monsterXp = 0, questXp = 0, questGold = 0;
	double corpseGold = 0.0, chestGold = 0.0, lost = 0.0, health = 0.0;
	std::string lines;
	for (const std::string& id : order) {
		const MonsterRow& row = *tables.monster(id); // the loader checked it
		const int count = counts[id];
		const Danger d = dangerOf(tables, partyTables, party, row);
		monsterXp += count * row.xp;
		corpseGold += count * mean(row.gold);
		if (row.temper == Temper::Hostile || row.temper == Temper::Territorial)
			lost += count * d.lost;
		lines += std::format(
			"monster\t{}\t{}\t{}\t{}\t{:.1f}\t{:.1f}\t{:.1f}\t{}\n",
			id,
			count,
			row.hp,
			row.xp,
			d.blows,
			d.bites,
			d.killSeconds,
			TEMPER_NAMES[static_cast<size_t>(row.temper)]
		);
	}
	for (const PlacedChest& chest : holds.chests)
		chestGold += chestGoldMean(chest);
	for (const QuestRow& q : partyTables.quests)
		if (countsOn(q, map.name, holds) && paid.insert(q.id).second) {
			questXp += experienceOf(q);
			questGold += q.gold + q.advance;
		}
	for (const Character& c : party.members)
		health += c.healthMax;
	experience += monsterXp + questXp;
	std::print(
		"map\t{}\t{}\t{}\t{}\t{:.0f}\t{:.0f}\t{}\t{}\t{:.2f}\n{}",
		map.name,
		level,
		monsterXp,
		questXp,
		corpseGold,
		chestGold,
		questGold,
		levelAt(experience),
		lost / health,
		lines
	);
}

} // namespace

int main(int argc, char** argv) {
	Paths::enterRootDir();
	std::vector<Asked> maps;
	int gear = DEFAULT_GEAR;
	bool usage = false;
	for (int i = 1; i < argc; i++) {
		std::string arg = argv[i];
		if (arg == "--gear" && i + 1 < argc) {
			const std::optional<int> gold = number(argv[++i]);
			usage = usage || !gold;
			gear = gold.value_or(gear);
			continue;
		}
		Asked map;
		if (const size_t at = arg.rfind('='); at != std::string::npos) {
			map.level = number(std::string_view(arg).substr(at + 1));
			usage = usage || !map.level;
			arg.resize(at);
		}
		usage = usage || arg.starts_with("-") || arg.empty();
		map.dir = arg.contains('/') ? Paths::fromLaunchDir(arg) : Paths::findDir(CONTENT_DIR "maps", arg);
		map.name = std::filesystem::path(map.dir).lexically_normal().filename().string();
		maps.push_back(std::move(map));
	}
	if (usage || maps.empty()) {
		std::println(stderr, "usage: bin/balance [--gear GOLD] MAP[=LEVEL]...");
		return 2;
	}
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	const std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
	std::vector<Holds> holds;
	for (const Asked& map : maps)
		if (tables && partyTables)
			if (std::optional<Holds> h = load(*tables, map.dir, errors))
				holds.push_back(std::move(*h));
	if (!errors.empty() || holds.size() != maps.size()) {
		for (const std::string& e : errors)
			std::println(stderr, "{}", e);
		return 1;
	}
	std::set<std::string> paid; // a quest counts once
	std::int64_t experience = 0;
	for (size_t i = 0; i < maps.size(); i++)
		report(*tables, *partyTables, maps[i], holds[i], gear, paid, experience);
	return 0;
}
