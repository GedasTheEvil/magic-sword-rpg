#include "options.h"
#include "scenario.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../render/ui_draw.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <print>
#include <string_view>

namespace {

bool parseNumber(const char* text, float& out) {
	char* end = nullptr;
	out = std::strtof(text, &end);
	return end != text && *end == '\0' && std::isfinite(out);
}

// A character's number on the command line, 1 to PARTY_SIZE, as its index.
std::optional<int> parseMember(const char* text) {
	const int n = std::atoi(text);
	if (n < 1 || n > PARTY_SIZE)
		return std::nullopt;
	return n - 1;
}

// --skill N SKILL RANK; a scenario's LEVEL too (empty: the rank's).
bool parseSkillGift(const char* member, const char* skill, const char* rank, Options& o, std::string_view level = {}) {
	const std::optional<int> m = parseMember(member);
	const auto* s = std::ranges::find(SKILL_NAMES, std::string_view(skill));
	const auto* r = std::ranges::find(RANK_NAMES, std::string_view(rank));
	int lvl = 0;
	const bool badLevel = !level.empty() &&
						  (std::from_chars(level.data(), level.data() + level.size(), lvl).ec != std::errc{} ||
						   lvl < 1);
	if (!m || s == SKILL_NAMES.begin() || s == SKILL_NAMES.end() || r == RANK_NAMES.end() || badLevel) {
		std::println(
			stderr,
			"Invalid --skill: give N (1 to {}) SKILL (skills.tsv's id) RANK (normal ... grandmaster)",
			PARTY_SIZE
		);
		return false;
	}
	o.skills.push_back(
		{*m, static_cast<Skill>(s - SKILL_NAMES.begin()), static_cast<Rank>(r - RANK_NAMES.begin()), lvl}
	);
	return true;
}

// --hurt N HP, --condition N CONDITION (plan portraits), --points N AMOUNT (plan character-skills-page).
bool parseMemberValue(const std::string& option, const char* member, const char* value, Options& o) {
	const std::optional<int> m = parseMember(member);
	if (option == "--points") {
		const int points = std::atoi(value);
		if (!m || points < 0 || (points == 0 && std::string_view(value) != "0")) {
			std::println(stderr, "Invalid --points: give N (1 to {}) AMOUNT (0 or more)", PARTY_SIZE);
			return false;
		}
		o.points.push_back({*m, points});
		return true;
	}
	if (option == "--hurt") {
		const int hp = std::atoi(value);
		if (!m || hp <= 0) {
			std::println(stderr, "Invalid --hurt: give N (1 to {}) HP (above 0)", PARTY_SIZE);
			return false;
		}
		o.hurts.push_back({*m, hp});
		return true;
	}
	const auto* c = std::ranges::find(CONDITION_NAMES, std::string_view(value));
	if (!m || c == CONDITION_NAMES.end()) {
		std::println(stderr, "Invalid --condition: give N (1 to {}) CONDITION (conditions.tsv's id)", PARTY_SIZE);
		return false;
	}
	o.conditions.push_back({*m, static_cast<int>(c - CONDITION_NAMES.begin())});
	return true;
}

} // namespace

bool ParseOptions(int argc, char* argv[], Options& o) {
	for (int i = 1; i < argc; i++) {
		const std::string option = argv[i];
		if (option == "--no-sound") {
			o.sound = false;
			continue;
		}
		if (option == "--fps") {
			o.fps = true;
			continue;
		}
		if (option == "--party-dump") {
			o.partyDump = o.playFlag = true;
			continue;
		}
		if (option == "--use") {
			o.use = o.playFlag = true;
			continue;
		}
		if (option == "--create" || option == "--quick" || option == "--menu") {
			(option == "--create" ? o.create : option == "--quick" ? o.quick : o.menu) = true;
			continue;
		}
		if (option.ends_with(".txt")) { // a scenario run (plan scenario-runner)
			o.script = Paths::fromLaunchDir(option);
			continue;
		}
		const int values = option == "--skill" ? 3
						   : option == "--at" || option == "--hurt" || option == "--condition" || option == "--points"
							   ? 2
							   : 1;
		if (i + values >= argc) {
			std::println(stderr, "Unknown or incomplete option: {} (see src/game/main.cpp)", option);
			return false;
		}
		const char* value = argv[++i];
		float a = 0.f, b = 0.f;
		if (option != "--ui-skin" && option != "--size" && option != "--frames")
			o.playFlag = true;
		if (option == "--map")
			o.map = std::string_view(value).contains('/') ? Paths::fromLaunchDir(value)
														  : Paths::findDir(CONTENT_DIR "maps", value);
		else if (option == "--at") {
			if (!parseNumber(value, a) || !parseNumber(argv[++i], b)) {
				std::println(stderr, "Invalid --at: give X Z in metres");
				return false;
			}
			o.atX = a;
			o.atZ = b;
		} else if (option == "--yaw") {
			if (!parseNumber(value, a)) {
				std::println(stderr, "Invalid --yaw: {}", value);
				return false;
			}
			o.yawDeg = a;
		} else if (option == "--pitch") {
			if (!parseNumber(value, a)) {
				std::println(stderr, "Invalid --pitch: {}", value);
				return false;
			}
			o.pitchDeg = std::clamp(a, -85.f, 85.f);
		} else if (option == "--skill") {
			if (!parseSkillGift(value, argv[i + 1], argv[i + 2], o))
				return false;
			i += 2;
		} else if (option == "--hurt" || option == "--condition" || option == "--points") {
			if (!parseMemberValue(option, value, argv[++i], o))
				return false;
		} else if (option == "--character") {
			const std::optional<int> m = parseMember(value);
			if (!m) {
				std::println(stderr, "Invalid --character: give 1 to {}", PARTY_SIZE);
				return false;
			}
			o.character = *m;
		} else if (option == "--entrance")
			o.entrance = value;
		else if (option == "--without")
			o.without.emplace_back(value);
		else if (option == "--play") {
			o.script = Paths::fromLaunchDir(value);
			o.play = true;
		} else if (option == "--bench") {
			o.script = Paths::fromLaunchDir(value);
			o.bench = true;
		} else if (option == "--ui-skin") {
			if (!std::filesystem::is_directory(MEDIA_DIR "textures/ui/" + std::string(value))) {
				std::println(stderr, "No UI skin {}: no directory media/textures/ui/{}", value, value);
				return false;
			}
			o.uiSkin = value;
		} else if (option == "--shot")
			o.shotPath = Paths::fromLaunchDir(value);
		else if (option == "--time") {
			o.startMinute = parseClock(value);
			if (!o.startMinute) {
				std::println(stderr, "Invalid --time: {} (HH:MM, 00:00 to 23:59)", value);
				return false;
			}
		} else if (option == "--weather") {
			o.weather = skyKindNamed(value);
			if (!o.weather) {
				std::println(stderr, "Invalid --weather: {} (clear, few, cloudy, overcast, rain, snow or mist)", value);
				return false;
			}
		} else if (option == "--frames")
			o.shotFrames = std::max(1, std::atoi(value));
		else if (option == "--size") {
			o.sizeGiven = true;
			if (std::sscanf(value, "%dx%d", &o.width, &o.height) != 2 || o.width <= 0 || o.height <= 0) {
				std::println(stderr, "Invalid --size: {} (e.g. 1280x720)", value);
				return false;
			}
		} else {
			std::println(stderr, "Unknown option: {}", option);
			return false;
		}
	}
	return true;
}

// A scenario script's setup on the command line (plan scenario-runner): its map, start, party, skills; a run is
// silent and starts in the game unless it asks for the creation screen. False (the errors printed) on a bad script.
bool ApplyScript(Options& o) {
	if (!Scenario::load(o.script, o.play ? Scenario::Mode::Play : Scenario::Mode::Run))
		return false;
	const Scenario::Setup& s = Scenario::setup();
	o.map = s.map.value_or(o.map);
	o.atX = s.atX ? s.atX : o.atX;
	o.atZ = s.atZ ? s.atZ : o.atZ;
	o.yawDeg = s.yawDeg ? s.yawDeg : o.yawDeg;
	o.pitchDeg = s.pitchDeg.value_or(o.pitchDeg);
	o.entrance = s.entrance.empty() ? o.entrance : s.entrance;
	o.character = s.character >= 0 ? s.character : o.character;
	o.startMinute = s.startMinute ? s.startMinute : o.startMinute;
	o.weather = s.weather ? s.weather : o.weather;
	if (s.startDate) {
		const Date date{(*s.startDate)[0], (*s.startDate)[1], (*s.startDate)[2]};
		if (!validDate(date)) {
			std::println(stderr, "{}: date: no day {} in month {}", o.script, date.day, date.month);
			return false;
		}
		o.startDate = date;
	}
	if (s.size && !(o.bench && o.sizeGiven)) { // a benchmark at another size: --size wins
		o.width = s.size->first;
		o.height = s.size->second;
		o.sizeGiven = true;
	}
	o.create = s.create.value_or(o.create);
	o.menu = o.menu || s.menu;
	o.quick = !o.create;
	o.sound = o.sound && o.play;
	for (const auto& [member, skill, rank, level] : s.skills)
		if (!parseSkillGift(member.c_str(), skill.c_str(), rank.c_str(), o, level))
			return false;
	for (const auto& [member, condition] : s.conditions)
		if (!parseMemberValue("--condition", member.c_str(), condition.c_str(), o))
			return false;
	for (const auto& [member, points] : s.points)
		o.points.push_back({member, points});
	for (const auto& [member, xp] : s.xp)
		o.xp.push_back({member, xp});
	return true;
}
