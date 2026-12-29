#ifndef SCENARIO_SCRIPT_H
#define SCENARIO_SCRIPT_H

// A scenario script (plan scenario-runner): one command per line, `#` starts a comment. The setup commands (map, at,
// party, give, ...) come first and start the game where the script wants it; the run commands (walk, wait, key, shot,
// expect, ...) then drive it a frame at a time on the virtual clock. The commands, the fields of `expect` and the
// output: docs/testing.md. GL- and SDL-free: the game (src/game/scenario.h) runs what this parses; a key's name is
// SDL's and checked there.

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace script {

constexpr int TICK_MS = 16; // a frame of game time on the virtual clock

enum class Cmd : std::uint8_t {
	// Setup only, before the first run command.
	Map,
	At,
	Entrance,
	Party,
	Give,
	Without,
	Wear,
	Skill,
	Condition,
	Spell,
	Quick,
	Points,
	Health,
	Mana,
	Class,
	Xp,
	Award,
	Know,
	Forget,
	Quest,
	Reputation,
	Path,
	Gold,
	Food,
	Hire,
	Follow,
	Keeper, // plan fort-buildings
	Visited,
	Plot,
	Cleared,
	Bounty,
	Time,
	Date,
	Day,
	Weather,
	Character,
	Size,
	// Setup or run.
	Face,
	Look,
	// Run only.
	Wait,
	Walk,
	Go,
	Turn,
	Hold,
	Key,
	Type,
	Resize,
	Click,
	Tile,
	Take,
	Press,
	Release,
	Drag,
	Wheel,
	Mouse,
	Use,
	Attack,
	Kill,
	Respawn,
	Shot,
	Expect,
};

enum class Op : std::uint8_t { Lt, Le, Eq, Ne, Ge, Gt };

// What `expect` reads (its row: scenario_script.cpp; the game's getter: src/game/scenario.cpp). A member field takes
// the character's number first (`expect hp 1 > 0`); a text field compares with == and != only.
enum class Field : std::uint8_t {
	X,
	Y,
	Z,
	Yaw,
	Pitch,
	Grounded,
	Selected,
	Character,
	Spellbook,
	Info,
	Screen,
	Map,
	Hp,
	Mana,
	Items,
	Worn,
	Broken,
	Gold,
	Reputation,
	Points,
	Skills,
	Xp,
	Level,
	Alive,
	Corpses,
	Hostile,
	Hunting,
	MonsterX,
	MonsterZ,
	Arrows,
	PracticeArrows,
	Walkers,
	Plants,
	Chests,
	ChestGold,
	ChestItems,
	Traps,
	Found,
	Quests,
	QuestsDone,
	Bounty,
	Bounties,
	Npc,
	Topic,
	TalkPage,
	TalkPages,
	TalkScroll,
	Clock,
	Day,
	Weekday,
	Food,
	Hired,
	Following,
	Sunlight,
	Turn,
	ViewportW,
	ViewportH,
	MouseHeld,
	Music,
	Ambience,
	AnimalSound,
	Count, // not a field
};

struct Command;

// A command's one row (scenario_script.cpp); its effect is the game's (src/game/scenario.cpp).
struct CommandDef {
	Cmd cmd;
	const char* name;
	const char* usage; // the arguments, as docs/testing.md lists them
	bool setup; // may come before the run
	bool run; // may come in the run
	std::string (*parse)(Command&); // reads its words into it; the reason they are wrong, empty when right
};

struct FieldDef {
	Field field;
	const char* name;
	bool member; // takes a character's number (1 to 4)
	bool text; // compares text: == and != only
	const char* meaning; // docs/testing.md's row
};

[[nodiscard]] std::span<const CommandDef> commandDefs();
[[nodiscard]] std::span<const FieldDef> fieldDefs();

struct Command {
	Cmd cmd = Cmd::Wait;
	int line = 0; // 1-based, in the file
	std::string text; // the line as written, without its comment
	std::vector<std::string> words; // the arguments as written
	float a = 0.f, b = 0.f, c = 0.f,
		  d = 0.f; // the numbers: at X Z, face DEG, walk's metres, click's and drag's points, mouse's pixels
	int member = -1; // give, skill, character, expect's member field: 0 to 3; time: its minutes of the day;
					 // visited's days
	int date[3] = {}; // date's day, month and year (plan calendar)
	int ticks = 0; // wait, hold
	std::string word; // map's, entrance's, party's, walk's and turn's way, a key's name, type's text, tile's name,
					  // shot's; go's door, npc, chest or bounty (empty: the point a, b)
	Field field = Field::X;
	Op op = Op::Eq;
	std::string value; // a text field's value, go's id
	bool right = false; // click, press or release right
};

struct Script {
	std::vector<Command> commands;
	size_t setupEnd = 0; // commands[0, setupEnd) are the setup
};

// The script in `text`; none with the errors ("line N: ...") on any.
[[nodiscard]] std::optional<Script> parse(std::string_view text, std::vector<std::string>& errors);
// "500ms", "2s" or ticks ("30") as ticks (a part of a tick rounds up); none for anything else.
[[nodiscard]] std::optional<int> parseDuration(std::string_view text);
[[nodiscard]] bool compare(float actual, Op op, float expected);
[[nodiscard]] const char* opName(Op op);

// A tile a script can click by name (plan scenario-click-tile): a talk's, a person's card, a shop page's, the travel
// prompt's, a thing in an open chest. The names are matched whole, their case ignored, and so is the title.
struct Tile {
	std::string title; // as shown
	std::vector<std::string>
		names; // the short one first (`trade`, `herbs`), the last one says its kind (`topic:herbs`)
	bool shown = true; // on the page that shows; else its place is unknown
	float x = 0.f, y = 0.f, w = 0.f, h = 0.f; // its middle and size, percent of the window
};
constexpr const char* TILE_MORE = "more"; // the name of the tile that turns the page
// The tile a name means; none with the reason (no such tile, or several) and the tiles there in `why`.
[[nodiscard]] const Tile* findTile(std::span<const Tile> tiles, std::string_view name, std::string& why);
// The shown tile at a point in percent of the window; null: none.
[[nodiscard]] const Tile* tileAt(std::span<const Tile> tiles, float x, float y);

// Whether a run draws the 3D view this frame (plan scenario-skip-view): software drawing is most of a run's time, and
// only a shot looks at it. Drawn all the same: the first frames on a map and one a second, so a missing model, a GL
// error or a crash in the drawing still shows; the frames before a shot with the sun in view, whose glare eases in
// over what the drawn ones measure.
constexpr int VIEW_FIRST_FRAMES = 3; // on each map entered
constexpr int VIEW_EVERY_TICKS = 1000 / TICK_MS;
constexpr int VIEW_GLARE_TICKS = 2 * VIEW_EVERY_TICKS; // twenty times the glare's time constant (easeGlare)
constexpr int NO_SHOT = 1 << 30;
struct ViewFrame {
	bool shot = false; // written after this frame
	bool picture = false; // a save's picture is taken of it
	bool sun = false; // in view, in the open or not: its glare is asked
	int drawnHere = 0; // the views drawn on this map before it
	int sinceDrawn = 0; // ticks since the last one
	int toShot = NO_SHOT; // ticksToShot
};
[[nodiscard]] bool viewNeeded(const ViewFrame& frame);
// The fewest ticks until the next shot, from command `next` on, `waitLeft` of its ticks to go (below 0: not begun);
// NO_SHOT: none comes. Only waits and holds are counted, a walk may end at once.
[[nodiscard]] int ticksToShot(const Script& script, size_t next, int waitLeft);

} // namespace script

#endif
