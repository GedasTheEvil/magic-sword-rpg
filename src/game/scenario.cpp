// The scenario runner (plan scenario-runner), ported from dungeon-crawl's src/test/scenario.cpp: the same result
// lines and exit codes, this game's commands.
#include "scenario.h"
#include "key_actions.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/scenario_script.h"
#include "../core/timer.h"
#include "../render/ui_draw.h"
#include "../render/gl/gl_includes.h"
#include "../rules/party_path.h"
#include "../rules/reputation.h"
#include "../rules/awards.h"
#include "../rules/bounties.h"
#include "../rules/character_screen.h"
#include "../rules/hirelings.h"
#include "../rules/inventory.h"
#include "../rules/item.h"
#include "../world/bounty_place.h"
#include "../world/calendar.h"
#include "../world/daylight.h"
#include "../world/indoor.h"
#include "../world/links.h"
#include "../world/map_state.h"
#include "../world/region.h"
#include "../world/weather.h"
#include "../../external/stb/stb_image_write.h"
#include "../world/monster_row.h"
#include "../rules/party_tables.h"
#include "../rules/shop_row.h"
#include "../world/tables.h"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <format>
#include <fstream>
#include <print>
#include <ranges>
#include <sstream>
#include <variant>

namespace {

using script::Cmd;
using script::Command;
using script::Field;

constexpr int MAX_TICKS = 10 * 60 * 1000 / script::TICK_MS; // 10 minutes of game time
constexpr int WALK_STALL_TICKS = 30; // no movement this long: blocked
constexpr float WALK_EPSILON = 0.001f;
// The `which` of the events a script pushes: a run ignores the others (the user's).
constexpr SDL_KeyboardID SCRIPT_KEYBOARD = 0x5C21;
constexpr SDL_MouseID SCRIPT_MOUSE = 0x5C21;

struct Walk {
	bool started = false;
	float startX = 0.f, startZ = 0.f, lastX = 0.f, lastZ = 0.f;
	int stalled = 0, ticks = 0;
};

struct Runner {
	Scenario::Mode mode = Scenario::Mode::Off;
	std::string path, name, outDir;
	script::Script script;
	Scenario::Setup setup;
	size_t next = 0;
	int tick = 0;
	int waitLeft = -1; // wait, hold: ticks still to go; -1 when none runs
	Walk walk;
	Scenario::Go go; // plan scenario-goto
	std::array<bool, SDL_SCANCODE_COUNT> keys{};
	std::deque<std::string> typed; // a pushed text event points into these
	int viewTick = 0; // when the 3D view was last drawn
	bool drawAll = false; // SCENARIO_DRAW=all
	int tilePages = 0; // the pages `tile` has turned for its command
	std::vector<std::string> notes; // printed at the end, no failure
	std::string pendingShot;
	int executed = 0;
	std::vector<std::string> failures;
	std::ofstream result;
};

Runner gRun;

void report(const Command& c, bool ok, const std::string& detail) {
	std::string line = std::format("tick {:05} L{} {} -> {}", gRun.tick, c.line, c.text, ok ? "OK" : "FAIL");
	if (!detail.empty())
		line += " (" + detail + ")";
	gRun.result << line << '\n';
	gRun.result.flush();
	if (ok)
		gRun.executed++;
	else
		gRun.failures.push_back(std::format("line {}: {}: {}", c.line, c.text, detail));
}

float normalDeg(float deg) {
	const float d = std::fmod(deg, 360.f);
	return d < 0.f ? d + 360.f : d;
}

std::string stateLine(const Scenario::View& v) {
	if (v.game == nullptr)
		return "screen=" + v.screen;
	return std::format(
		"x={:.3f} y={:.3f} z={:.3f} yaw={:.1f} screen={} map={}",
		v.game->cam.body.x,
		v.game->cam.body.feet,
		v.game->cam.body.z,
		normalDeg(v.game->cam.yawDeg),
		v.screen,
		mapName(v.game->mapDir)
	);
}

// Where `expect` reads a field: from the game state, from the character it names, from what only the exploration or the
// window knows, or a text. Outside the game only a text can be read, and a number that is there on `anyScreen`.
using FromState = float (*)(const GameState& g);
using FromMember = float (*)(const Character& who);
using FromView = float (*)(const Scenario::View& v);
using Text = std::string (*)(const Scenario::View& v);

struct Getter {
	Field field;
	std::variant<FromState, FromMember, FromView, Text> get;
	bool anyScreen = false;
};

constexpr float num(auto n) { return static_cast<float>(n); }

float viewport(size_t side) { // 2 the width, 3 the height
	std::array<GLint, 4> v{};
	glGetIntegerv(GL_VIEWPORT, v.data());
	return num(v[side]);
}

float brokenItems(const Character& who) { // plan repair-skill
	return num(
		std::ranges::count_if(who.doll, [](const Item& i) { return i.broken; }) +
		std::ranges::count_if(who.inventory.items(), [](const PlacedItem& p) { return p.item.broken; })
	);
}

float skillLevels(const Character& who) {
	int levels = 0;
	for (const SkillLevel& s : who.skills)
		levels += s.level;
	return num(levels);
}

float openQuests(const GameState& g) {
	return num(std::ranges::count_if(g.party.quests, [](const auto& q) { return q.second.given && !q.second.done; }));
}

float doneQuests(const GameState& g) {
	return num(std::ranges::count_if(g.party.quests, [](const auto& q) { return q.second.done; }));
}

float sunlight(const GameState& g) { // plan weather-sunlight
	const GameTime& t = g.time;
	return cloudsOver(weatherAt(t, g.sky), dayAt(dayOfYear(t.day()), t.minuteOfDay(), 1000.f)).sunlight;
}

std::string bountyStep(const Scenario::View& v) { // plan monthly-bounties
	const Bounty* bounty = v.game != nullptr ? bountyOf(v.game->party, mapName(v.game->mapDir)) : nullptr;
	return bounty != nullptr ? BOUNTY_STEP_NAMES[static_cast<size_t>(bounty->step)] : "none";
}

constexpr std::array GETTERS = {
	Getter{Field::X, [](const GameState& g) { return g.cam.body.x; }},
	Getter{Field::Y, [](const GameState& g) { return g.cam.body.feet; }},
	Getter{Field::Z, [](const GameState& g) { return g.cam.body.z; }},
	Getter{Field::Yaw, [](const GameState& g) { return normalDeg(g.cam.yawDeg); }},
	Getter{Field::Pitch, [](const GameState& g) { return g.cam.pitchDeg; }},
	Getter{Field::Grounded, [](const GameState& g) { return g.cam.body.grounded ? 1.f : 0.f; }},
	Getter{Field::Selected, [](const GameState& g) { return num(g.selected + 1); }},
	Getter{Field::Gold, [](const GameState& g) { return num(g.party.gold); }},
	Getter{Field::Food, [](const GameState& g) { return num(g.party.food); }},
	Getter{Field::Reputation, [](const GameState& g) { return num(reputation(g.party, g.faction)); }},
	Getter{Field::Hired, [](const GameState& g) { return num(g.party.hirelings.size()); }},
	Getter{Field::Following, [](const GameState& g) { return num(g.party.followers.size()); }},
	Getter{Field::Quests, openQuests},
	Getter{Field::QuestsDone, doneQuests},
	Getter{Field::Bounty, bountyStep},
	Getter{Field::Bounties, [](const GameState& g) { return num(g.party.bounties.collected); }},
	Getter{Field::Plants, [](const GameState& g) { return num(g.forage.left()); }},
	Getter{Field::Chests, [](const GameState& g) { return num(g.chests.left()); }},
	Getter{Field::Traps, [](const GameState& g) { return num(g.traps.armed()); }},
	Getter{Field::Found, [](const GameState& g) { return num(g.traps.found()); }},
	Getter{Field::Clock, [](const GameState& g) { return num(g.time.minuteOfDay()); }},
	Getter{Field::Day, [](const GameState& g) { return num(g.time.day()); }},
	Getter{Field::Weekday, [](const GameState& g) { return num(weekdayOf(g.time.day()) + 1); }},
	Getter{Field::Sunlight, sunlight},
	Getter{
		Field::Turn,
		[](const GameState& g) { return g.turn.on() ? num(1 + static_cast<int>(g.turn.phase())) : 0.f; }
	},
	Getter{Field::Hp, [](const Character& who) { return num(who.health); }},
	Getter{Field::Mana, [](const Character& who) { return num(who.mana); }},
	Getter{Field::Items, [](const Character& who) { return num(who.inventory.items().size()); }},
	Getter{
		Field::Worn,
		[](const Character& who) {
			return num(std::ranges::count_if(who.doll, [](const Item& i) { return !i.empty(); }));
		}
	},
	Getter{Field::Broken, brokenItems},
	Getter{Field::Points, [](const Character& who) { return num(who.skillPoints); }},
	Getter{Field::Skills, skillLevels},
	Getter{Field::Xp, [](const Character& who) { return num(who.experience); }},
	Getter{Field::Level, [](const Character& who) { return num(who.level); }},
	Getter{Field::Character, [](const Scenario::View& v) { return num(v.character + 1); }},
	Getter{Field::Spellbook, [](const Scenario::View& v) { return v.spellbook ? 1.f : 0.f; }},
	Getter{Field::Info, [](const Scenario::View& /*v*/) { return ui::infoHeld() ? 1.f : 0.f; }},
	Getter{Field::Alive, [](const Scenario::View& v) { return num(v.alive); }},
	Getter{Field::Corpses, [](const Scenario::View& v) { return num(v.corpses); }},
	Getter{Field::Hostile, [](const Scenario::View& v) { return num(v.hostile); }},
	Getter{Field::Hunting, [](const Scenario::View& v) { return num(v.hunting); }},
	Getter{Field::MonsterX, [](const Scenario::View& v) { return v.monsterX; }},
	Getter{Field::MonsterZ, [](const Scenario::View& v) { return v.monsterZ; }},
	Getter{Field::Walkers, [](const Scenario::View& v) { return num(v.walkers); }},
	Getter{Field::Arrows, [](const Scenario::View& v) { return num(v.arrows); }},
	Getter{Field::PracticeArrows, [](const Scenario::View& v) { return num(v.practiceArrows); }},
	Getter{Field::TalkPage, [](const Scenario::View& v) { return num(v.talkPage); }},
	Getter{Field::TalkPages, [](const Scenario::View& v) { return num(v.talkPages); }},
	Getter{Field::TalkScroll, [](const Scenario::View& v) { return num(v.talkScroll); }},
	Getter{
		Field::MouseHeld,
		[](const Scenario::View& v) { return SDL_GetWindowRelativeMouseMode(v.window) ? 1.f : 0.f; }
	},
	Getter{Field::ViewportW, [](const Scenario::View& /*v*/) { return viewport(2); }, true},
	Getter{Field::ViewportH, [](const Scenario::View& /*v*/) { return viewport(3); }, true},
	Getter{Field::Screen, [](const Scenario::View& v) { return v.screen; }},
	Getter{
		Field::Map,
		[](const Scenario::View& v) { return v.game != nullptr ? mapName(v.game->mapDir) : std::string(); }
	},
	Getter{Field::Npc, [](const Scenario::View& v) { return v.npc; }},
	Getter{Field::Topic, [](const Scenario::View& v) { return v.topic; }},
	Getter{Field::Music, [](const Scenario::View& v) { return v.music; }},
	Getter{Field::Ambience, [](const Scenario::View& v) { return v.ambience; }},
	Getter{Field::AnimalSound, [](const Scenario::View& v) { return v.animalSound; }},
};

constexpr const Getter* getterOf(Field field) {
	const auto* it = std::ranges::find(GETTERS, field, &Getter::field);
	return it == GETTERS.end() ? nullptr : it;
}
static_assert(
	std::ranges::all_of(
		std::views::iota(0, static_cast<int>(Field::Count)),
		[](int f) { return getterOf(static_cast<Field>(f)) != nullptr; }
	),
	"a field without its getter"
);

void expect(const Command& c, const Scenario::View& v) {
	const Getter& getter = *getterOf(c.field);
	if (const Text* text = std::get_if<Text>(&getter.get)) {
		const std::string actual = (*text)(v);
		report(c, (actual == c.value) == (c.op == script::Op::Eq), "actual " + actual);
		return;
	}
	if (v.game == nullptr && !getter.anyScreen) {
		report(c, false, "not in the game (screen=" + v.screen + ")");
		return;
	}
	float actual = 0.f;
	if (const FromState* state = std::get_if<FromState>(&getter.get))
		actual = (*state)(*v.game);
	else if (const FromMember* member = std::get_if<FromMember>(&getter.get))
		actual = (*member)(v.game->party.members[static_cast<size_t>(std::max(c.member, 0))]);
	else if (const FromView* view = std::get_if<FromView>(&getter.get))
		actual = (*view)(v);
	report(c, script::compare(actual, c.op, c.a), std::format("actual {:.3f}", actual));
}

void pushKey(SDL_Scancode key, bool down, const Scenario::View& v) {
	SDL_Event e{};
	e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
	e.key.timestamp = SDL_GetTicksNS();
	e.key.windowID = SDL_GetWindowID(v.window);
	e.key.which = SCRIPT_KEYBOARD;
	e.key.scancode = key;
	e.key.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
	e.key.down = down;
	SDL_PushEvent(&e);
}

// A point given in percent of the window (0 0 its top left) in window points; the pointer moves there.
SDL_FPoint pointAt(float px, float py, const Scenario::View& v) {
	int w = 1, h = 1;
	SDL_GetWindowSize(v.window, &w, &h);
	const SDL_FPoint p{px / 100.f * static_cast<float>(w), py / 100.f * static_cast<float>(h)};
	SDL_WarpMouseInWindow(v.window, p.x, p.y);
	return p;
}

void pushButton(SDL_FPoint p, Uint8 button, bool down, const Scenario::View& v) {
	SDL_Event e{};
	e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
	e.button.timestamp = SDL_GetTicksNS();
	e.button.windowID = SDL_GetWindowID(v.window);
	e.button.which = SCRIPT_MOUSE;
	e.button.button = button;
	e.button.down = down;
	e.button.clicks = 1;
	e.button.x = p.x;
	e.button.y = p.y;
	SDL_PushEvent(&e);
}

void pushText(const std::string& text, const Scenario::View& v) {
	gRun.typed.push_back(text);
	SDL_Event e{};
	e.type = SDL_EVENT_TEXT_INPUT;
	e.text.timestamp = SDL_GetTicksNS();
	e.text.windowID = SDL_GetWindowID(v.window);
	e.text.text = gRun.typed.back().c_str();
	SDL_PushEvent(&e);
}

SDL_Scancode walkKey(const std::string& way) {
	return way == "forward" ? SDL_SCANCODE_W
		   : way == "back"	? SDL_SCANCODE_S
		   : way == "left"	? SDL_SCANCODE_A
							: SDL_SCANCODE_D;
}

// A walk's tick: the key held until the party is the metres away, or blocked. True when it is over.
bool stepWalk(const Command& c, const Scenario::View& v) {
	Walk& w = gRun.walk;
	if (v.game == nullptr) {
		report(c, false, "not in the game (screen=" + v.screen + ")");
		return true;
	}
	const float x = v.game->cam.body.x, z = v.game->cam.body.z;
	if (!w.started)
		w = {true, x, z, x, z, 0, 0};
	const float moved = std::hypot(x - w.startX, z - w.startZ);
	w.stalled = std::hypot(x - w.lastX, z - w.lastZ) < WALK_EPSILON ? w.stalled + 1 : 0;
	w.lastX = x;
	w.lastZ = z;
	const SDL_Scancode key = walkKey(c.word);
	if (moved >= c.a || w.stalled >= WALK_STALL_TICKS) {
		gRun.keys[key] = false;
		w.started = false;
		const bool ok = moved >= c.a;
		report(c, ok, std::format("{}{} ticks, {:.2f} m, {}", ok ? "" : "blocked: ", w.ticks, moved, stateLine(v)));
		return true;
	}
	gRun.keys[key] = true;
	w.ticks++;
	return false;
}

// go (plan scenario-goto): the forward key held while it turns the party along its way. True when it is over.
bool stepGo(const Command& c, const Scenario::View& v) {
	if (v.game == nullptr) {
		report(c, false, "not in the game (screen=" + v.screen + ")");
		return true;
	}
	const Scenario::Go::Step s = gRun.go.step(c, *v.game, v.go);
	gRun.keys[walkKey("forward")] = !s.over;
	if (s.over)
		report(c, s.ok, s.detail + ", " + stateLine(v));
	return s.over;
}

// Counts down a wait or a hold. True when it is over.
bool stepTimed(const Command& c, const Scenario::View& v) {
	const SDL_Scancode key = c.cmd == Cmd::Hold ? SDL_GetScancodeFromName(c.word.c_str()) : SDL_SCANCODE_UNKNOWN;
	if (gRun.waitLeft < 0)
		gRun.waitLeft = c.ticks;
	if (gRun.waitLeft == 0) {
		gRun.waitLeft = -1;
		if (key != SDL_SCANCODE_UNKNOWN)
			gRun.keys[key] = false;
		report(c, true, c.cmd == Cmd::Hold ? stateLine(v) : "");
		return true;
	}
	if (key != SDL_SCANCODE_UNKNOWN)
		gRun.keys[key] = true;
	gRun.waitLeft--;
	return false;
}

void pushWheel(SDL_FPoint at, float notches, const Scenario::View& v) {
	SDL_Event e{};
	e.type = SDL_EVENT_MOUSE_WHEEL;
	e.wheel.timestamp = SDL_GetTicksNS();
	e.wheel.windowID = SDL_GetWindowID(v.window);
	e.wheel.which = SCRIPT_MOUSE;
	e.wheel.y = notches;
	e.wheel.integer_y = static_cast<Sint32>(notches);
	e.wheel.mouse_x = at.x;
	e.wheel.mouse_y = at.y;
	SDL_PushEvent(&e);
}

// tile NAME (plan scenario-click-tile): a real click on its middle; one on another page after the wheel has turned to
// it, a page a frame. True when it is over.
bool stepTile(const Command& c, const Scenario::View& v) {
	std::string why;
	const script::Tile* tile = script::findTile(v.tiles, c.word, why);
	if (tile != nullptr && !tile->shown) {
		std::string noMore;
		const script::Tile* more = script::findTile(v.tiles, script::TILE_MORE, noMore);
		if (more != nullptr && gRun.tilePages < v.talkPages) {
			gRun.tilePages++;
			pushWheel(pointAt(more->x, more->y, v), -1.f, v);
			return false;
		}
		why = "its page does not come up";
		tile = nullptr;
	}
	gRun.tilePages = 0;
	if (tile == nullptr) {
		report(c, false, why);
		return true;
	}
	const SDL_FPoint at = pointAt(tile->x, tile->y, v);
	pushButton(at, SDL_BUTTON_LEFT, true, v);
	pushButton(at, SDL_BUTTON_LEFT, false, v);
	report(c, true, tile->title);
	return true;
}

// A click on a tile by its place breaks with the next tile more (plan scenario-click-tile): says what to write instead.
void noteTileClick(const Command& c, const Scenario::View& v) {
	const script::Tile* tile = script::tileAt(v.tiles, c.a, c.b);
	if (tile == nullptr)
		return;
	std::string two;
	const std::string& name = script::findTile(v.tiles, tile->names.front(), two) != nullptr ? tile->names.front()
																							 : tile->names.back();
	gRun.notes.push_back(
		std::format("line {}: {}: on the tile '{}': write `tile {}`", c.line, c.text, tile->title, name)
	);
}

// Runs one command this frame. True when it is over; `yield` set when the frame must handle it before the next one
// (a pushed event, a shot).
bool step(const Command& c, const Scenario::View& v, bool& yield) {
	switch (c.cmd) {
	case Cmd::Wait:
	case Cmd::Hold:
		return stepTimed(c, v);
	case Cmd::Walk:
		return stepWalk(c, v);
	case Cmd::Go:
		return stepGo(c, v);
	case Cmd::Face:
	case Cmd::Look:
	case Cmd::Turn: {
		float* deg = c.cmd == Cmd::Look ? &v.game->cam.pitchDeg : &v.game->cam.yawDeg;
		if (deg == nullptr) {
			report(c, false, "not in the game (screen=" + v.screen + ")");
			return true;
		}
		*deg = c.cmd != Cmd::Turn ? c.a : *deg + (c.word == "left" ? c.a : -c.a);
		report(c, true, stateLine(v));
		return true;
	}
	case Cmd::Key:
	case Cmd::Use:
	case Cmd::Attack:
	case Cmd::Kill:
	case Cmd::Respawn: {
		// use, attack, and the debug kill and respawn (plan monster-combat): their keys (key_actions.h).
		const SDL_Scancode key = c.cmd == Cmd::Use		 ? keyOf(Action::Use)
								 : c.cmd == Cmd::Attack	 ? keyOf(Action::Attack)
								 : c.cmd == Cmd::Kill	 ? keyOf(Action::DebugKill)
								 : c.cmd == Cmd::Respawn ? keyOf(Action::DebugRespawn)
														 : SDL_GetScancodeFromName(c.word.c_str());
		pushKey(key, true, v);
		pushKey(key, false, v);
		report(c, true, "");
		yield = true;
		return true;
	}
	case Cmd::Type:
		pushText(c.word, v);
		report(c, true, "");
		yield = true;
		return true;
	case Cmd::Resize: // the window's size now (plan create-screen-resize): a drag of its edge
		SDL_SetWindowSize(v.window, static_cast<int>(c.a), static_cast<int>(c.b));
		SDL_SyncWindow(v.window);
		report(c, true, "");
		yield = true;
		return true;
	case Cmd::Click:
	case Cmd::Drag: {
		const Uint8 button = c.right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
		if (c.cmd == Cmd::Click && !c.right)
			noteTileClick(c, v);
		const SDL_FPoint from = pointAt(c.a, c.b, v);
		pushButton(from, button, true, v);
		pushButton(c.cmd == Cmd::Drag ? pointAt(c.c, c.d, v) : from, button, false, v);
		report(c, true, "");
		yield = true;
		return true;
	}
	case Cmd::Wheel: // notches over a point (plan talk-tiles-fit: the talk's tile pages)
		pushWheel(pointAt(c.a, c.b, v), c.c, v);
		report(c, true, "");
		yield = true;
		return true;
	case Cmd::Tile:
		yield = true;
		return stepTile(c, v);
	case Cmd::Mouse: { // the mouse moved by pixels (plan free-look-screen-turn): free look's turn
		SDL_Event e{};
		e.type = SDL_EVENT_MOUSE_MOTION;
		e.motion.timestamp = SDL_GetTicksNS();
		e.motion.windowID = SDL_GetWindowID(v.window);
		e.motion.which = SCRIPT_MOUSE;
		SDL_GetMouseState(&e.motion.x, &e.motion.y);
		e.motion.xrel = c.a;
		e.motion.yrel = c.b;
		SDL_PushEvent(&e);
		report(c, true, "");
		yield = true;
		return true;
	}
	case Cmd::Press: // the button stays down until `release` (plan right-click-info: the info box)
		pushButton(pointAt(c.a, c.b, v), c.right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT, true, v);
		report(c, true, "");
		yield = true;
		return true;
	case Cmd::Release: {
		SDL_FPoint at{};
		SDL_GetMouseState(&at.x, &at.y);
		pushButton(at, c.right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT, false, v);
		report(c, true, "");
		yield = true;
		return true;
	}
	case Cmd::Shot:
		gRun.pendingShot = gRun.outDir + "/" + c.word + ".png";
		yield = true;
		return true; // reported once written
	case Cmd::Expect:
		expect(c, v);
		return true;
	default: // a setup command: only before the run (parse)
		return true;
	}
}

bool writeShot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	stbi_flip_vertically_on_write(1);
	return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

// The setup commands as the command line has them.
void foldSetup() {
	Scenario::Setup& s = gRun.setup;
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		switch (c.cmd) {
		case Cmd::Map:
			s.map = c.word.find('/') == std::string::npos ? Paths::findDir(CONTENT_DIR "maps", c.word)
														  : Paths::fromLaunchDir(c.word);
			break;
		case Cmd::At:
			s.atX = c.a;
			s.atZ = c.b;
			break;
		case Cmd::Entrance:
			s.entrance = c.word;
			break;
		case Cmd::Face:
			s.yawDeg = c.a;
			break;
		case Cmd::Look:
			s.pitchDeg = c.a;
			break;
		case Cmd::Party:
			s.create = c.word != "default";
			s.menu = c.word == "menu";
			break;
		case Cmd::Skill:
			s.skills.push_back({c.words[0], c.words[1], c.words[2], c.words.size() > 3 ? c.words[3] : ""});
			break;
		case Cmd::Condition:
			s.conditions.push_back({c.words[0], c.words[1]});
			break;
		case Cmd::Points:
			s.points.emplace_back(c.member, static_cast<int>(c.a));
			break;
		case Cmd::Xp:
			s.xp.emplace_back(c.member, static_cast<int>(c.a));
			break;
		case Cmd::Character:
			s.character = c.member;
			break;
		case Cmd::Size:
			s.size = {static_cast<int>(c.a), static_cast<int>(c.b)};
			break;
		case Cmd::Time:
			s.startMinute = c.member;
			break;
		case Cmd::Weather:
			s.weather = skyKindNamed(c.word);
			break;
		case Cmd::Date:
			s.startDate = std::array<int, 3>{c.date[0], c.date[1], c.date[2]};
			break;
		case Cmd::Day: { // plan weekdays: the date of that day; the later of `day` and `date` wins
			const Date date = dateOf(static_cast<int>(c.a));
			s.startDate = std::array<int, 3>{date.day, date.month, date.year};
			break;
		}
		default: // give, without, wear, spell, quick, reputation, path: giveItems; award, know, forget, quest, gold,
				 // food, health, hire, follow: grantAwards; visited: markVisited; plot: setPlots; cleared: setCleared;
				 // bounty: setBounty
			break;
		}
	}
}

// The keys the script names are SDL's: an unknown one is an error now, not a silent no-op in the run.
bool checkKeys(std::vector<std::string>& errors) {
	for (const Command& c : gRun.script.commands)
		if ((c.cmd == Cmd::Key || c.cmd == Cmd::Hold) &&
			SDL_GetScancodeFromName(c.word.c_str()) == SDL_SCANCODE_UNKNOWN)
			errors.push_back(
				std::format("line {}: no key '{}' (SDL's names: W, Escape, Return, Tab, 1, ...)", c.line, c.word)
			);
	return errors.empty();
}

} // namespace

namespace Scenario {

bool load(const std::string& path, Mode mode) {
	std::ifstream in(path);
	if (!in) {
		std::println(stderr, "Cannot read the script {}", path);
		return false;
	}
	std::stringstream text;
	text << in.rdbuf();
	std::vector<std::string> errors;
	std::optional<script::Script> parsed = script::parse(text.str(), errors);
	gRun.path = path;
	if (parsed) {
		gRun.script = std::move(*parsed);
		checkKeys(errors);
	}
	if (!errors.empty()) {
		for (const std::string& e : errors)
			std::println(stderr, "{} {}", path, e);
		return false;
	}
	gRun.mode = mode;
	foldSetup();
	if (mode != Mode::Run)
		return true;
	gRun.name = std::filesystem::path(path).stem().string();
	gRun.outDir = "tests/out/" + gRun.name;
	std::filesystem::remove_all(gRun.outDir + "/saves"); // plan save-load: a run starts with no saves
	std::filesystem::create_directories(gRun.outDir);
	gRun.result.open(gRun.outDir + "/result.txt", std::ios::trunc);
	gRun.next = 0;
	const char* draw = std::getenv("SCENARIO_DRAW");
	gRun.drawAll = draw != nullptr && std::string_view(draw) == "all";
	GameClock::resetVirtual(0);
	LOG_INFO("scenario", "running " + path);
	return true;
}

Mode mode() { return gRun.mode; }
bool running() { return gRun.mode == Mode::Run; }
const std::string& outDir() { return gRun.outDir; }
const Setup& setup() { return gRun.setup; }

void changeClasses(const PartyTables& tables, Party& party, std::vector<std::string>& errors) {
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd != Cmd::Class)
			continue;
		const ClassRow* row = tables.classRow(c.word);
		if (row == nullptr) {
			errors.push_back(
				std::format("{} line {}: {}: no class '{}' in classes.tsv", gRun.path, c.line, c.text, c.word)
			);
			continue;
		}
		Character& who = party.members[static_cast<size_t>(c.member)];
		if (c.a > 0.f) {
			who.level = static_cast<int>(c.a);
			who.experience = experienceFor(who.level);
			updateMaxima(tables, who);
		}
		changeClass(tables, who, *row);
		who.health = who.healthMax;
		who.mana = who.manaMax;
	}
}

void giveItems(const Tables& tables, Party& party, std::vector<std::string>& errors) {
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd == Cmd::Spell || c.cmd == Cmd::Quick) { // plan magic-normal-spells: known (and set to Z)
			Character& who = party.members[static_cast<size_t>(c.member)];
			if (tables.spell(c.words[1]) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no spell '{}' in spells.tsv", gRun.path, c.line, c.text, c.words[1])
				);
			else if (!std::ranges::contains(who.spells, c.words[1]))
				who.spells.push_back(c.words[1]);
			if (c.cmd == Cmd::Quick)
				who.quickSpell = c.words[1];
			continue;
		}
		if (c.cmd == Cmd::Reputation) { // plan reputation
			if (tables.faction(c.word) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no faction '{}' in factions.tsv", gRun.path, c.line, c.text, c.word)
				);
			else
				party.standing[c.word].points = static_cast<int>(c.a);
			continue;
		}
		if (c.cmd == Cmd::Path) { // plan path-choice: as the oath, the reputations too
			if (choosePath(tables, party, c.word == "pagan" ? Path::Dark : Path::Light).empty())
				errors.push_back(
					std::format("{} line {}: {}: the party has a path already", gRun.path, c.line, c.text)
				);
			continue;
		}
		if (c.cmd == Cmd::Without) { // as --without (plan kernave-duke: the steward without the duke's letter)
			if (tables.item(c.word) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no item '{}' in items/", gRun.path, c.line, c.text, c.word)
				);
			else
				takeAway(party, c.word);
			continue;
		}
		if (c.cmd != Cmd::Give && c.cmd != Cmd::Wear)
			continue;
		std::string why;
		const std::optional<Item> item = parseItem(tables, c.words[1], why);
		if (c.cmd == Cmd::Wear) { // onto the doll by the equip rule (plan inventory-screen)
			Character& who = party.members[static_cast<size_t>(c.member)];
			const int position = item ? dollPositionFor(tables, who, *tables.item(item->id)) : -1;
			const EquipCheck check = item && position >= 0 ? equip(tables, who, *item, position) : EquipCheck::NotWorn;
			if (check != EquipCheck::Ok)
				errors.push_back(
					std::format(
						"{} line {}: {}: {}",
						gRun.path,
						c.line,
						c.text,
						item ? "cannot be worn (no slot, the skill missing or the slot taken)" : why
					)
				);
			continue;
		}
		InventoryGrid& grid = party.members[static_cast<size_t>(c.member)].inventory;
		const ItemCells cells = item ? itemCellsOf(*tables.item(item->id), MEDIA_DIR) : ItemCells{};
		const std::optional<std::pair<int, int>> at = item ? grid.freeCell(cells) : std::nullopt;
		if (item && at && grid.place(*item, at->first, at->second, cells))
			continue;
		errors.push_back(
			std::format("{} line {}: {}: {}", gRun.path, c.line, c.text, item ? "no room in the grid" : why)
		);
	}
}

void markVisited(const Tables& tables, GameState& game, std::vector<std::string>& errors) {
	for (size_t i = 0; i < gRun.script.setupEnd; i++)
		if (const Command& c = gRun.script.commands[i]; c.cmd == Cmd::Visited)
			if (const std::optional<Region> region = loadRegion(siblingMap(game.mapDir, c.word), tables, errors)) {
				MapState& state = game.maps[c.word];
				enterExplored(state, *region);
				const int day = game.time.day() - c.member; // plan region-monster-reset
				if (day < 1)
					errors.push_back(std::format("{} line {}: {}: before the first day", gRun.path, c.line, c.text));
				else
					arrive(state, nullptr, day);
			}
}

// The `monster` lines of the start map, a region's or an indoor map's (plan vilkakalnis-mine).
static std::optional<std::vector<PlacedMonster>>
startMonsters(const Tables& tables, const std::string& dir, std::vector<std::string>& errors) {
	if (std::filesystem::exists(dir + "/indoor.map")) {
		const std::optional<IndoorMap> map = loadIndoor(dir, tables, errors);
		return map ? std::optional(map->monsters) : std::nullopt;
	}
	const std::optional<Region> region = loadRegion(dir, tables, errors);
	return region ? std::optional(region->text.monsters) : std::nullopt;
}

void setCleared(const Tables& tables, GameState& game, std::vector<std::string>& errors) {
	std::optional<std::vector<PlacedMonster>> monsters;
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd != Cmd::Cleared)
			continue;
		if (!monsters)
			monsters = startMonsters(tables, game.mapDir, errors);
		if (!monsters)
			return;
		bool any = false;
		std::map<std::string, int> ordinals;
		for (const PlacedMonster& m : *monsters) {
			const std::string key = lineKey(ordinals, m.id, m.key);
			if (!key.starts_with(c.word))
				continue;
			any = true;
			for (int n = 0; n < m.count; n++)
				game.maps[mapName(game.mapDir)]
					.kills[groupKey(key, n)] = {.x = m.x, .y = m.y, .z = m.z, .looted = true};
		}
		if (!any)
			errors.push_back(std::format("{} line {}: {}: no monster of that key", gRun.path, c.line, c.text));
	}
}

void setBounty(const Tables& tables, GameState& game, std::vector<std::string>& errors) {
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd != Cmd::Bounty)
			continue;
		const std::optional<Region> region = tables.monster(c.word) != nullptr ? loadRegion(game.mapDir, tables, errors)
																			   : std::nullopt;
		if (!region) {
			errors.push_back(std::format("{} line {}: {}: no such monster, or no region", gRun.path, c.line, c.text));
			continue;
		}
		const int today = game.time.day();
		const PlanPoint from{game.cam.body.x, game.cam.body.z};
		Bounty bounty;
		bounty.month = bountyMonth(today);
		bounty.monster = c.word;
		bounty.step = c.member == 1 ? BountyStep::Killed : BountyStep::Taken;
		bounty.x = c.a;
		bounty.z = c.b;
		bounty.lastDay = bountyLastDay(today);
		bounty.land = mapTitle(region->text.header, game.mapDir);
		bounty.place = bountyPlaceText(*region, {c.a, c.b}, from);
		game.party.bounties.regions[mapName(game.mapDir)] = std::move(bounty);
	}
}

void setPlots(const Tables& tables, GameState& game, std::vector<std::string>& errors) {
	std::optional<Region> region;
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd != Cmd::Plot)
			continue;
		if (!region)
			region = loadRegion(game.mapDir, tables, errors);
		if (!region)
			return;
		PlotWorks& works = game.maps[mapName(game.mapDir)].plots;
		const int day = game.time.day();
		if (orderBuilding(region->text, tables, works, c.word, c.value, {}, day) != PlotCheck::Ok) {
			errors.push_back(std::format("{} line {}: {}: the plot can't hold it", gRun.path, c.line, c.text));
			continue;
		}
		works[c.word].readyDay = day + std::max(c.member, 0);
		if (c.member < 0 && !burnPlot(tables, works, c.word, day))
			errors.push_back(std::format("{} line {}: {}: it cannot burn", gRun.path, c.line, c.text));
	}
}

void grantAwards(
	const Tables& data,
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	Party& party,
	std::vector<std::string>& errors
) {
	for (size_t i = 0; i < gRun.script.setupEnd; i++) {
		const Command& c = gRun.script.commands[i];
		if (c.cmd == Cmd::Gold)
			party.gold = static_cast<int>(c.a);
		if (c.cmd == Cmd::Health) // plan hirelings: hurt from the start
			party.members[static_cast<size_t>(c.member)].health = static_cast<int>(c.a);
		if (c.cmd == Cmd::Mana) // plan alchemy-grey
			party.members[static_cast<size_t>(c.member)].mana = static_cast<int>(c.a);
		if (c.cmd == Cmd::Food)
			party.food = static_cast<int>(c.a);
		if (c.cmd == Cmd::Hire || c.cmd == Cmd::Follow) { // plan hirelings: with the party, no fee
			const auto words = talk.find(c.word);
			const HirelingRow* row = words != talk.end() ? tables.hireling(words->second.hire) : nullptr;
			if (data.npc(c.word) == nullptr || (c.cmd == Cmd::Hire && row == nullptr))
				errors.push_back(std::format("{} line {}: {}: nobody to take along", gRun.path, c.line, c.text));
			else if (c.cmd == Cmd::Follow)
				follow(party, c.word);
			else if (party.hirelings.size() < HIRELING_SLOTS)
				party.hirelings.push_back({c.word, row->id});
		}
		if (c.cmd == Cmd::Know) {
			if (tables.knowledgeRow(c.word) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no knowledge '{}' in knowledge.tsv", gRun.path, c.line, c.text, c.word)
				);
			else
				for (int m = 0; m < PARTY_SIZE; m++) // every member (plan knowledge-per-person)
					grant(tables, party, m, c.word);
		}
		if (c.cmd == Cmd::Forget) { // plan foraging-knowledge: a party without a herbalist's knowledge
			if (tables.knowledgeRow(c.word) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no knowledge '{}' in knowledge.tsv", gRun.path, c.line, c.text, c.word)
				);
			else
				for (Character& m : party.members)
					std::erase(m.awards, c.word);
		}
		if (c.cmd == Cmd::Quest) { // plan village-quests: given
			if (tables.quest(c.word) == nullptr)
				errors.push_back(
					std::format("{} line {}: {}: no quest '{}' in quests.tsv", gRun.path, c.line, c.text, c.word)
				);
			else {
				party.quests[c.word].given = true;
				if (c.member == 2) // plan promotion-quests: a kill goal met, its reward to fetch
					party.quests[c.word].met = true;
				if (c.member == 1) // plan travel-locks
					party.quests[c.word].met = party.quests[c.word].done = true;
			}
		}
		if (c.cmd != Cmd::Award)
			continue;
		if (tables.award(c.words[1]) == nullptr)
			errors.push_back(
				std::format("{} line {}: {}: no award '{}' in awards.tsv", gRun.path, c.line, c.text, c.words[1])
			);
		else
			grant(tables, party, c.member, c.words[1]);
	}
}

void beforeEvents(const View& view) {
	if (gRun.mode != Mode::Run || gRun.next >= gRun.script.commands.size())
		return;
	GameClock::advance(script::TICK_MS);
	gRun.tick++;
	if (gRun.tick > MAX_TICKS) {
		report(gRun.script.commands[gRun.next], false, "the run took over 10 minutes of game time");
		gRun.next = gRun.script.commands.size();
		return;
	}
	bool yield = false;
	for (; gRun.next < gRun.script.setupEnd; gRun.next++) // applied before the game started
		report(gRun.script.commands[gRun.next], true, "setup");
	while (!yield && gRun.next < gRun.script.commands.size()) {
		if (!step(gRun.script.commands[gRun.next], view, yield))
			return;
		if (gRun.pendingShot.empty() || gRun.script.commands[gRun.next].cmd != Cmd::Shot)
			gRun.next++;
	}
}

bool ignored(const SDL_Event& event) {
	if (gRun.mode != Mode::Run)
		return false;
	switch (event.type) {
	case SDL_EVENT_KEY_DOWN:
	case SDL_EVENT_KEY_UP:
		return event.key.which != SCRIPT_KEYBOARD;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP:
		return event.button.which != SCRIPT_MOUSE;
	case SDL_EVENT_MOUSE_WHEEL:
		return event.wheel.which != SCRIPT_MOUSE;
	case SDL_EVENT_MOUSE_MOTION:
		return event.motion.which != SCRIPT_MOUSE;
	default:
		return false;
	}
}

const bool* keyboard(const bool* real) { return gRun.mode == Mode::Run ? gRun.keys.data() : real; }

bool wantsView(int drawnHere, bool picture, bool sun) {
	if (gRun.mode != Mode::Run || gRun.drawAll)
		return true;
	const bool wanted = script::viewNeeded(
		{!gRun.pendingShot.empty(),
		 picture,
		 sun,
		 drawnHere,
		 gRun.tick - gRun.viewTick,
		 script::ticksToShot(gRun.script, gRun.next, gRun.waitLeft)}
	);
	if (wanted)
		gRun.viewTick = gRun.tick;
	return wanted;
}

bool afterDraw(int width, int height) {
	if (gRun.mode != Mode::Run)
		return false;
	if (!gRun.pendingShot.empty()) {
		const Command& c = gRun.script.commands[gRun.next];
		const bool ok = writeShot(gRun.pendingShot, width, height);
		report(c, ok, ok ? gRun.pendingShot : "cannot write " + gRun.pendingShot);
		gRun.pendingShot.clear();
		gRun.next++;
	}
	return gRun.next >= gRun.script.commands.size();
}

void stop(const std::string& why) {
	if (gRun.mode != Mode::Run || gRun.next >= gRun.script.commands.size())
		return;
	gRun.result << "stopped at L" << gRun.script.commands[gRun.next].line << ": " << why << '\n';
	gRun.next = gRun.script.commands.size();
}

int finish(int status) {
	if (gRun.mode != Mode::Run)
		return status;
	const size_t total = gRun.script.commands.size();
	if (gRun.next < total)
		gRun.failures.push_back(
			std::format("line {}: the game ended before it ran", gRun.script.commands[gRun.next].line)
		);
	const bool passed = gRun.failures.empty() && status == 0;
	std::println("{} {}/{}", passed ? "PASS" : "FAIL", gRun.executed, total);
	for (const std::string& f : gRun.failures)
		std::println("FAIL {}", f);
	for (const std::string& n : gRun.notes)
		std::println("WARN {}", n);
	gRun.result << (passed ? "PASS" : "FAIL") << ' ' << gRun.executed << '/' << total << '\n';
	gRun.result.close();
	gRun.mode = Mode::Off;
	return passed ? 0 : status != 0 ? status : 1;
}

} // namespace Scenario
