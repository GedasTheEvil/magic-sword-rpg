#ifndef SCENARIO_H
#define SCENARIO_H

// The scenario runner (plan scenario-runner): `bin/game SCRIPT.txt` plays a script (src/core/scenario_script.h) on
// the virtual clock, a frame a tick, and exits with its result (0 passed, 1 failed, 2 a bad script); `bin/game --play
// SCRIPT` runs only its setup, then the user plays. Commands, fields and output: docs/testing.md.
//
// main.cpp folds the setup into its command line (setup()), gives the items (giveItems), then calls per frame:
// beforeEvents (the due commands), ignored (the user's own input in a run), keyboard (the keys a run holds) and
// afterDraw (a shot; true once the script is over); finish at the end.

#include "scenario_go.h"
#include "../core/scenario_script.h"
#include "../rules/character.h"
#include "../rules/game_state.h"
#include "../world/movement.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Scenario {

enum class Mode : std::uint8_t { Off, Run, Play };

// What the setup asks for (the setup commands), as main's command line has it.
struct Setup {
	std::optional<std::string> map; // a folder
	std::optional<float> atX, atZ, yawDeg, pitchDeg;
	std::string entrance;
	std::optional<bool> create; // party create or menu (true) or default (false)
	bool menu = false; // party menu: the main menu first (plan main-menu), its New game the creation screen
	int character = -1; // its screen open at the start, 0 to 3
	std::vector<std::array<std::string, 4>> skills; // skill N SKILL RANK [LEVEL], as written (LEVEL empty: the rank's)
	std::vector<std::array<std::string, 2>> conditions; // condition N CONDITION, as written
	std::vector<std::pair<int, int>> points; // points N AMOUNT: the member (0 to 3) and its skill points
	std::vector<std::pair<int, int>> xp; // xp N AMOUNT: the member and its experience (plan training-hall)
	std::optional<std::pair<int, int>> size;
	std::optional<int> startMinute; // time HH:MM (plan time-of-day)
	std::optional<std::array<int, 3>> startDate; // date DAY MONTH YEAR (plan calendar)
	std::optional<SkyKind> weather; // weather SKY (plan weather-sunlight)
};

// Reads and parses the script; false (the errors printed) on a bad one. Run mode starts the virtual clock.
bool load(const std::string& path, Mode mode);
[[nodiscard]] Mode mode();
[[nodiscard]] bool running(); // a run, not the plain game or a play
// A run's output folder (tests/out/<name>: its shots, result.txt, its saves; plan save-load); empty when not running.
[[nodiscard]] const std::string& outDir();
[[nodiscard]] const Setup& setup();
// The setup's `give` lines: each item into its character's grid at its first free cell; its `wear` lines: each onto
// its character's doll by the equip rule. An unknown item, one without room or refused is an error ("SCRIPT line N:
// ...").
void giveItems(const Tables& tables, Party& party, std::vector<std::string>& errors);
// The setup's `award` lines (plan awards-page): each award to its character, grant's rule; its `know ID` lines (plan
// knowledge) each knowledge to every member, its `forget ID` lines (plan foraging-knowledge) each from every member,
// its `gold N` the purse. An unknown award or knowledge is an error. Its `food N`: the party's food (plan calendar).
// Its `quest ID` lines (plan village-quests): each quest given; an unknown one is an error.
// Its `hire NPC` and `follow NPC` (plan hirelings): the person with the party from the start, no fee.
void grantAwards(
	const Tables& data,
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	Party& party,
	std::vector<std::string>& errors
);
// Its `visited MAP [DAYS]` lines (plan magic-master): the region is one the party has been to, first that many days ago
// (0 without), nothing of it seen. One that does not load is an error.
void markVisited(const Tables& tables, GameState& game, std::vector<std::string>& errors);
// Its `plot ID BUILDING built|burnt|DAYS` lines (plan map-stages) on the start map's plots, as if ordered before. A
// plot that may not hold the building is an error.
void setPlots(const Tables& tables, GameState& game, std::vector<std::string>& errors);
// The `cleared` lines (plan fort-steward): the start map's monsters whose keys begin so dead and looted.
void setCleared(const Tables& tables, GameState& game, std::vector<std::string>& errors);
// The `bounty MONSTER X Z [killed]` line (plan monthly-bounties): the start map's bounty of this month, taken today,
// its monster there. An unknown monster or an indoor map is an error.
void setBounty(const Tables& tables, GameState& game, std::vector<std::string>& errors);
// The setup's `class N CLASS [LEVEL]` lines (plan tier3-perks): the character at that level (with its experience), then
// of that classes.tsv row, whole. An unknown row is an error.
void changeClasses(const PartyTables& tables, Party& party, std::vector<std::string>& errors);

// The game as the runner reads and drives it this frame: the state, and beside it only what the exploration alone
// knows (`expect` reads the rest from the state itself: GETTERS, scenario.cpp). On the creation
// screen only window, screen and music are set.
struct View {
	SDL_Window* window = nullptr;
	GameState* game =
		nullptr; // the party, its place and look, the clock (plan architecture-game-state); none on the creation screen
	int character = -1; // whose screen is open, -1 none
	bool spellbook = false;
	std::string screen; // title, create, game, menu, character, spellbook, building, talk, travel, rest, chest
	int alive = 0, corpses = 0, hostile = 0; // the map's monsters (plan monster-combat)
	int chestGold = -1, chestItems = -1; // left in the open chest, -1 none is (plan chest-screen)
	int hunting = 0; // those after their prey (plan wolves-hunt-deer)
	float monsterX = 0.f, monsterZ = 0.f; // the living one nearest the party (plan creatures-fences); 0: none
	int walkers = 0; // the villagers walking its streets (plan village-walkers)
	int arrows = 0; // the arrows in the air or stuck (plan free-shot)
	int practiceArrows = 0; // the same of an archer's practice (plan archer-practice)
	std::string npc = "none", topic = "none"; // who is talked to and the topic shown (plan village-npcs)
	int talkPage = 0, talkPages = 0; // the talk's tile page, 1 to talkPages; 0 none (plan talk-tiles-fit)
	int talkScroll = 0; // the talk text's lines scrolled by (plan house-text-overflow)
	std::string music = "none"; // the track wanted (trackName; plan map-music)
	std::string animalSound = "none"; // the last one's file name, played or not (AnimalSounds; plan animal-sounds)
	std::string ambience = "none"; // the loudest ambience layer (loudestLayer; plan nature-ambience)
	std::vector<script::Tile> tiles; // the top screen's, to click by name (plan scenario-click-tile)
	GoPlaces go; // what `go` finds its way by (plan scenario-goto)
};

// Before the frame's events: the clock a tick on, then the due commands (a key or a click is pushed as an event).
void beforeEvents(const View& view);
// In a run: the user's own keys and mouse (not the script's) are ignored.
[[nodiscard]] bool ignored(const SDL_Event& event);
// The keys held: the script's in a run, else `real`.
[[nodiscard]] const bool* keyboard(const bool* real);
// Whether this frame's 3D view is drawn (script::viewNeeded; plan scenario-skip-view): always outside a run and with
// SCENARIO_DRAW=all in the environment. `drawnHere`: the views drawn on this map so far; `picture`: a save's picture
// is taken of it; `sun`: it is in view.
[[nodiscard]] bool wantsView(int drawnHere, bool picture, bool sun);
// After the frame is drawn, before the swap: a pending shot written. True once the run is over: end the game.
bool afterDraw(int width, int height);
// Ends a run early without failing it, the commands left not run (a benchmark's time limit, plan perf-tools).
void stop(const std::string& why);
// At the end of the game: in a run its result printed (and in tests/out/<name>/result.txt) and its exit code;
// `status` else.
int finish(int status);

} // namespace Scenario

#endif
