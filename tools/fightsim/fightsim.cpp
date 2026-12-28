// bin/fightsim (plan fight-sim): a party's tries at an indoor map's fights, a seed each, as tab-separated lines for
// tools/fight_sim.py, which runs it on several cores and lays them out. The fights are the game's own (FightState on
// the shipped map), the party is played by a simple bot (raid.h; its policy: tools/fight_sim.py's help). It reports,
// it judges nothing.
//
// Usage: bin/fightsim [--play SCRIPT | --level N [--gear GOLD]] [--entrance ID] [--fights A,B+C] [--rested]
//                     [--no-magic] [--seeds N] [--first N] MAP
//   MAP: an indoor map's name or its directory. The party: a play script's (docs/testing.md; only the lines of the
//   party and the hour are read), or bin/balance's yardstick at a level (1). --fights: these alone, in this order
//   (namedFights, fight_order.h). --rested: each try the named fights with no rest, every other monster dead.
//   --seeds 0: only the party and the fights.
// Prints, a line each:
//   member NAME CLASS LEVEL HEALTH MANA ARMOUR POINTS_SPENT POINTS_OF_ITS_LEVEL
//   fight NAME METRES MONSTERS WHAT             in order; METRES on foot from the entrance
//   left NAME MONSTERS                          a fight with no way there on foot, left out
//   try SEED won|lost|unfinished DEAD           then its fights, the last the one it ended in:
//   round SEED FIGHT RESTS HEALTH DOWN SECONDS  HEALTH: of the party's whole at its end; DOWN: at once, the most
// Exit: 0, 1 a table, the map, the script or a model is wrong, 2 usage.

#include "raid.h"
#include "../balance/party.h"
#include "../../src/core/paths.h"
#include "../../src/core/scenario_script.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/chests.h"
#include "../../src/rules/hirelings.h"
#include "../../src/rules/party_script.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/training.h"
#include "../../src/world/decor_obstacles.h"
#include "../../src/world/game_time.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::array<const char*, 3> END_NAMES = {"won", "lost", "unfinished"};

struct Asked {
	std::string map, play, entrance;
	std::vector<std::string> fights;
	int level = 1, gear = DEFAULT_GEAR;
	int seeds = 1, first = 1;
	bool rested = false, magic = true;
};

std::optional<int> number(std::string_view text, int least) {
	int value = 0;
	const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (error != std::errc{} || end != text.data() + text.size() || value < least)
		return std::nullopt;
	return value;
}

std::vector<std::string> split(std::string_view text) {
	std::vector<std::string> out;
	for (const auto part : std::views::split(text, ','))
		out.emplace_back(std::string_view(part));
	return out;
}

// The command line; none: wrong.
std::optional<Asked> readArguments(std::vector<std::string> args) {
	Asked a;
	bool good = true, level = false;
	const auto take = [&](int& to, const std::string& text, int least) {
		const std::optional<int> n = number(text, least);
		good = good && n;
		to = n.value_or(to);
	};
	for (size_t i = 0; i < args.size(); i++) {
		const std::string& arg = args[i];
		if (arg == "--rested")
			a.rested = true;
		else if (arg == "--no-magic")
			a.magic = false;
		else if (!arg.starts_with("--")) {
			good = good && a.map.empty() && !arg.empty();
			a.map = arg;
		} else if (i + 1 == args.size())
			good = false;
		else {
			const std::string& value = args[++i];
			if (arg == "--play")
				a.play = value;
			else if (arg == "--entrance")
				a.entrance = value;
			else if (arg == "--fights")
				a.fights = split(value);
			else if (arg == "--level") {
				take(a.level, value, 1);
				level = true;
			} else if (arg == "--gear")
				take(a.gear, value, 1);
			else if (arg == "--seeds")
				take(a.seeds, value, 0);
			else if (arg == "--first")
				take(a.first, value, 1);
			else
				good = false;
		}
	}
	if (!good || a.map.empty() || (level && !a.play.empty()))
		return std::nullopt;
	return a;
}

// The party of the script as a new game makes it (main.cpp's FitOut), each member printed with the skill points its
// skills cost.
std::optional<Party> scriptParty(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::string& path,
	int& minute,
	std::vector<std::string>& errors
) {
	std::ifstream in(path);
	if (!in) {
		errors.push_back(path + ": cannot be read");
		return std::nullopt;
	}
	std::vector<std::string> wrong;
	const std::optional<script::Script> read = script::parse(
		std::string(std::istreambuf_iterator<char>(in), {}),
		wrong
	);
	for (const std::string& e : wrong)
		errors.push_back(path + " " + e);
	if (!read)
		return std::nullopt;
	Party party = defaultParty(partyTables);
	giveStartingItems(tables, partyTables, TABLES_DIR, MEDIA_DIR, party, errors);
	const PartyScript lines(*read, path, errors);
	lines.changeClasses(partyTables, party);
	const Party untaught = party;
	lines.giveSkills(partyTables, party);
	lines.giveItems(tables, party);
	lines.grantAwards(tables, partyTables, loadTalk(TALK_DIR, tables, TABLES_DIR, errors), party);
	for (const script::Command& c : read->commands)
		if (c.cmd == script::Cmd::Time)
			minute = c.member;
	for (size_t i = 0; i < PARTY_SIZE; i++) // printed below by the caller, spent here
		party.members[i].skillPoints = skillPointsBetween(untaught.members[i], party.members[i]);
	return party;
}

// Whole, its maxima with its gear.
void makeWhole(const Tables& tables, const PartyTables& partyTables, Party& party) {
	applyHelp(partyTables, party);
	for (Character& c : party.members) {
		updateMaxima(tables, partyTables, c);
		c.health = c.healthMax;
		c.mana = c.manaMax;
	}
}

// What stands on the map: its decor, its chests, its spell marks as struck.
std::vector<Obstacle> standing(const IndoorMap& map, const Tables& tables) {
	std::vector<Obstacle> out;
	const auto add = [&](const std::string& id, float x, float y, float z, float yaw) {
		if (const DecorRow* row = tables.decorRow(id); row != nullptr)
			out.append_range(decorObstacles(*row, x, y, z, yaw));
	};
	for (const PlacedDecor& d : map.decor)
		add(d.id, d.x, d.y, d.z, d.yawDeg);
	for (const PlacedChest& c : map.chests)
		add(CHEST_SHUT, c.x, c.y, c.z, c.yawDeg);
	for (const IndoorMark& m : map.marks)
		add(m.becomes, m.x, m.y, m.z, m.yawDeg);
	return out;
}

// "2 nykstukas, 1 nykstukas_smith".
std::string whatIn(const FightGroup& fight) {
	std::vector<std::pair<std::string, int>> counts;
	for (const PlacedMonster& m : fight.placed) {
		const auto it = std::ranges::find(counts, m.id, &std::pair<std::string, int>::first);
		if (it != counts.end())
			it->second += m.count;
		else
			counts.emplace_back(m.id, m.count);
	}
	std::string out;
	for (const auto& [id, count] : counts)
		out += std::format("{}{} {}", out.empty() ? "" : ", ", count, id);
	return out;
}

void loadModels(RaidMap& where, std::vector<std::string>& errors) {
	for (const PlacedMonster& m : where.map.monsters) {
		const MonsterRow& row = *where.tables.monster(m.id); // the loader checked it
		const auto [it, added] = where.models.try_emplace(m.id);
		const std::string name = std::string(modelFolder(row.clips)) + "/" + row.model;
		if (added && !LoadClips(name.c_str(), clipFiles(row.clips), it->second))
			errors.push_back("no model media/models/" + name);
	}
}

// The fights to play; the ones without a way printed and left out.
std::vector<FightGroup> chooseFights(const RaidMap& where, const Asked& asked, std::vector<std::string>& errors) {
	const WalkGrid grid(where.map, where.decor);
	std::vector<FightGroup> all = fightOrder(where.map, where.tables, grid, {where.entrance.x, where.entrance.z});
	if (!asked.fights.empty()) {
		std::string why;
		std::optional<std::vector<FightGroup>> named = namedFights(all, asked.fights, why);
		if (!named)
			errors.push_back(why);
		all = std::move(named).value_or(std::vector<FightGroup>{});
	}
	for (const FightGroup& f : all)
		if (!f.reached)
			std::println("left\t{}\t{}", f.name, whatIn(f));
	std::erase_if(all, [](const FightGroup& f) { return !f.reached; });
	return all;
}

void printParty(const Tables& tables, const PartyTables& partyTables, const Party& party) {
	for (const Character& c : party.members)
		std::println(
			"member\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}",
			c.name,
			c.classId,
			c.level,
			c.healthMax,
			c.manaMax,
			armourClass(tables, partyTables, c).total(),
			c.skillPoints,
			skillPointsBy(c.level)
		);
}

void printTry(const RaidMap& where, int seed, const RaidResult& result) {
	std::println("try\t{}\t{}\t{}", seed, END_NAMES[std::to_underlying(result.end)], result.dead);
	for (size_t i = 0; i < result.fights.size(); i++) {
		const FightResult& f = result.fights[i];
		std::println(
			"round\t{}\t{}\t{}\t{:.3f}\t{}\t{:.0f}",
			seed,
			where.fights[i].name,
			f.rests,
			f.health,
			f.down,
			f.seconds
		);
	}
}

int fail(const std::vector<std::string>& errors) {
	for (const std::string& e : errors)
		std::println(stderr, "{}", e);
	return 1;
}

} // namespace

int main(int argc, char** argv) {
	Paths::enterRootDir();
	const std::optional<Asked> asked = readArguments({argv + 1, argv + argc});
	if (!asked) {
		std::println(
			stderr,
			"usage: bin/fightsim [--play SCRIPT | --level N [--gear GOLD]] [--entrance ID] [--fights A,B+C] [--rested] "
			"[--no-magic] [--seeds N] [--first N] MAP"
		);
		return 2;
	}
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	const std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
	if (!tables || !partyTables)
		return fail(errors);
	const std::string dir = asked->map.contains('/') ? Paths::fromLaunchDir(asked->map)
													 : Paths::findDir(CONTENT_DIR "maps", asked->map);
	if (!std::filesystem::exists(dir + "/indoor.map"))
		return fail({asked->map + ": no indoor map (the outdoor regions are not simulated)"});
	std::optional<IndoorMap> map = loadIndoor(dir, *tables, errors);
	if (!map || map->entrances.empty())
		return fail(errors.empty() ? std::vector{asked->map + ": no entrance"} : errors);
	openDoors(*map);
	const Entrance* entrance = asked->entrance.empty() ? &map->entrances.front() : map->entrance(asked->entrance);
	if (entrance == nullptr)
		return fail({asked->map + ": no entrance " + asked->entrance});

	int minute = START_MINUTE;
	std::optional<Party> party =
		asked->play.empty() ? std::optional(partyAt(*tables, *partyTables, asked->level, asked->gear))
							: scriptParty(*tables, *partyTables, Paths::fromLaunchDir(asked->play), minute, errors);
	if (!party || !errors.empty())
		return fail(errors);
	makeWhole(*tables, *partyTables, *party);
	printParty(*tables, *partyTables, *party);

	RaidMap where{
		.tables = *tables,
		.partyTables = *partyTables,
		.map = *map,
		.decor = standing(*map, *tables),
		.entrance = *entrance,
		.models = {},
		.fights = {},
		.party = std::move(*party),
		.minute = minute,
		.magic = asked->magic,
		.rests = !asked->rested,
		.alone = asked->rested
	};
	loadModels(where, errors);
	where.fights = chooseFights(where, *asked, errors);
	if (!errors.empty())
		return fail(errors);
	for (const FightGroup& f : where.fights)
		std::println("fight\t{}\t{:.0f}\t{}\t{}", f.name, f.walk, f.count, whatIn(f));
	if (where.fights.empty())
		return 0;
	for (int seed = asked->first; seed < asked->first + asked->seeds; seed++) {
		const RaidResult result = raid(where, static_cast<std::uint64_t>(seed), errors);
		if (!errors.empty())
			return fail(errors);
		printTry(where, seed, result);
	}
	return 0;
}
