#ifndef OPTIONS_H
#define OPTIONS_H

// The game's command line (the flags: src/game/main.cpp's head) and a scenario script's setup on it (plan
// scenario-runner); out of main.cpp (plan architecture-game-state).

#include "../render/ui_draw.h"
#include "../core/paths.h"
#include "../rules/character.h"
#include "../world/calendar.h"
#include "../world/weather.h"
#include "../world/rule_names.h"
#include <optional>
#include <string>
#include <vector>

// The command line; false (with the error printed) on a bad one.
struct Options {
	std::string map = Paths::findDir(CONTENT_DIR "maps", "pagirys");
	std::optional<float> atX, atZ, yawDeg;
	float pitchDeg = 0.f;
	std::string entrance;
	std::string shotPath;
	std::string uiSkin = ui::DEFAULT_SKIN;
	bool sound = true;
	bool partyDump = false;
	// The creation screen first (plan party-create): unless a flag that starts somewhere in the game was given (--map,
	// --at, --entrance, --yaw, --pitch, --character, --skill, --use, --shot, --party-dump) or --quick; --create forces
	// it.
	bool create = false, quick = false, playFlag = false;
	bool menu = false; // --menu: the main menu first even so (plan main-menu; with --shot: a shot of it)
	int character = -1; // --character: the screen open at the start, 0 to 3
	struct SkillGift {
		int member = 0;
		Skill skill = Skill::None;
		Rank rank = Rank::Normal;
		int level = 0; // a scenario's `skill N SKILL RANK LEVEL` (plan alchemy-base); 0: the rank's
	};
	std::vector<SkillGift> skills; // --skill
	struct MemberValue {
		int member = 0, value = 0;
	};
	std::vector<MemberValue> hurts, conditions, points; // --hurt (health), --condition (a Condition), --points
	std::vector<MemberValue> xp; // a scenario's `xp N AMOUNT`: the member's experience (plan training-hall)
	bool use = false;
	std::vector<std::string> without; // --without: items taken from the party at the start
	int shotFrames = 3;
	int width = 1280, height = 720;
	bool sizeGiven = false; // --size or a script's `size`: it wins over the settings' window (plan main-menu)
	bool fps = false; // --fps: the FPS overlay on (plan perf-tools)
	bool bench = false; // --bench: the script is a benchmark's (plan perf-tools, bench.h)
	std::string script; // a scenario script (plan scenario-runner): run, or with --play its setup only
	bool play = false;
	std::optional<int> startMinute; // --time, a script's `time` (plan time-of-day)
	std::optional<Date> startDate; // a script's `date` (plan calendar)
	std::optional<SkyKind> weather; // --weather, a script's `weather` (plan weather-sunlight)
};

bool ParseOptions(int argc, char* argv[], Options& o);
// A scenario script's setup on the command line (plan scenario-runner): its map, start, party, skills; a run is
// silent and starts in the game unless it asks for the creation screen. False (the errors printed) on a bad script.
bool ApplyScript(Options& o);

#endif
