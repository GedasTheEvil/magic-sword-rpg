// Magic Sword RPG: a map seen at eye level: an outdoor region (plan map-outdoor), its trees and monsters standing on
// it, or an indoor map (plan map-indoor), its rooms lit by their lights. The party walks it (plan
// first-person-movement, src/world/movement.h): on the ground, up steps and gentle slopes, into shallow water, stopped
// by walls; it jumps and falls, its footsteps sound by the surface. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/game [--map NAME|DIR] [--at X Z] [--entrance ID] [--yaw DEG] [--pitch DEG] [--shot FILE.png]
//                 [--frames N] [--size WxH] [--no-sound] [--party-dump] [--ui-skin NAME] [--character N]
//                 [--skill N SKILL RANK]... [--points N AMOUNT]... [--hurt N HP]... [--condition N CONDITION]...
//                 [--create] [--quick] [--menu] [--time HH:MM] [--weather SKY]
//                 [--without ITEM]... [--fps] [--play SCRIPT] [--bench SCRIPT] [SCRIPT.txt]
// Plain bin/game (with --size, --ui-skin, --no-sound, --fps, --frames at most) starts on the main menu (plan
// main-menu), its New game on the party creation screen (plan party-create); any other flag starts in the game with the
// default party. Options' choices are kept in ~/.config/magic-sword-rpg/settings.ini (src/core/settings_ini.h); --size
// and --no-sound win over them, a scenario run and a shot neither read nor write it.
//   --menu           the main menu first even so (with --shot: a shot of it)
//   --create         the creation screen first even so (with --shot: a shot of it)
//   SCRIPT.txt       runs a scenario script headless on the virtual clock, exits with its result; --play SCRIPT runs
//                    its setup only, then you play (plan scenario-runner, src/game/scenario.h, docs/testing.md)
//   --bench SCRIPT   runs a benchmark's script (tests/bench/) as a scenario, VSync off, and writes each pass's times
//                    to tests/out/bench/ (plan perf-tools, src/game/bench.h; every spot: make bench)
//   --fps            the FPS overlay on, as Options' Show FPS (F3: FPS, the passes' times, off)
//   --quick          no creation screen: the default party
//   --map NAME|DIR   the map to show (default pagirys, the first region; plan village-map): its name (found in its
//                    group of content/maps/, plan media-groups) or its directory: a region (DIR/region.map) or an
//                    indoor map (DIR/indoor.map); its errors are printed and the game ends
// The tables (content/tables, plan data-tables) load first: on any error in them the game prints them all and ends.
//   --at X Z         where to stand, metres from the north-west corner (default: the region's `start` line, the indoor
//                    map's first entrance); indoors on the highest floor there
//   --entrance ID    indoors: stand at this entrance
//   --yaw DEG        the way to look, 0 north, 90 west (default: the start's)
//   --pitch DEG      up (above 0) or down (default 0)
//   --shot FILE.png  draws N frames (default 3), writes the last one to FILE.png and exits (headless check, see
//                    docs/testing.md)
//   --no-sound       silent (also with --shot): for agents and tests
//   --ui-skin NAME   the UI's pictures from media/textures/ui/NAME/ (default wood-iron; plan party-ui), birch's where
//   it
//                    has none: birch, wood-iron
//   --use            uses the door in reach (or takes a dialog's first option) after the first frame: with --shot; also
//                    a switch or a mover's face (plan map-movers: --frames 120 to see it move)
//   --without ITEM   takes the item from the party at the start (a locked door's play-test); repeatable
//   --party-dump     prints the default party (plan party-stats) and exits
//   --character N    starts on character N's screen (1 to 4; plan inventory-screen)
//   --skill N SKILL RANK  gives character N (1 to 4) the skill at the rank (normal, expert, master, grandmaster), its
//                    level the rank's, past the class rules: for play-tests (plan item-skill-ranks); repeatable
//   --points N AMOUNT  gives character N (1 to 4) AMOUNT skill points to spend on the Skills page (plan
//                    character-skills-page); repeatable
//   --hurt N HP      character N loses HP health after the first frame: its portrait's hurt face (plan portraits;
//                    with --shot --frames 3); repeatable
//   --condition N CONDITION  sets a condition (conditions.tsv's id) on character N: its portrait's face; repeatable
//   --time HH:MM     the clock's start (plan time-of-day; default 09:00, a scenario run or --shot 14:20: the fixed
//                    day's sun)
//   --weather SKY    the sky all day: clear, few, cloudy, overcast, rain, snow or mist (plans weather-sunlight, rain;
//                    default the hashed weather of the date and hour, a scenario run or --shot clear)
// Keys: W S or the up and down arrows walk, the left and right arrows turn, A D strafe,
// Shift runs, X jumps, Page Up and Page Down look up and down, End looks ahead, Tab switches the camera mode
// (free look: the mouse turns the view; fixed: the mouse is a pointer, the right button held shows what is under it), 1
// to 4 select a character (or a click on its portrait), a click on the selected one's portrait or I opens its screen
// (plan inventory-screen: drag items in the grid, onto the doll, onto a portrait; a right-click identifies one, plan
// unidentified-items; A shows its Awards page, plan awards-page), H hurts the selected character (a debug key, plan
// portraits), C opens the spellbook (or its button; plan party-ui), Escape closes them, else opens the main menu over
// the paused game (plan main-menu: Resume, New game, Load, Save, Options, Exit; arrows, Enter, Escape back); F5
// quick saves, F9 quick loads (plan save-load), F3 steps the FPS overlay (plan perf-tools). Space uses the
// door in reach (or a click on the view in the fixed camera mode; plan map-links): a corpse's gold (plan
// monster-combat), a building's screen, another map; else a switch or a door's face (plan map-movers); walking off a
// region's edge asks to travel on. Q attacks the closest monster in view, a click on a monster attacks it (free look:
// under the crosshair), a click on a corpse takes its gold (plan monster-combat); K kills the nearest monster and F6
// brings the map's back (debug keys; the table of keys: key_actions.h).

#include "bench.h"
#include "character_view.h"
#include "exploration.h"
#include "fps_overlay.h"
#include "options.h"
#include "party_move.h"
#include "world_scene.h"
#include "fight.h"
#include "villagers.h"
#include "gl_window.h"
#include "../rules/soundscape_mix.h"
#include "indoor_view.h"
#include "link_screens.h"
#include "loading_view.h"
#include "main_menu_view.h"
#include "party_create_view.h"
#include "party_hud.h"
#include "party_screens.h"
#include "screen.h"
#include "rest_screen.h"
#include "saves.h"
#include "scenario.h"
#include "shot.h"
#include "terrain_view.h"
#include "../core/loading_layout.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../core/ui_layout.h"
#include "../render/detail.h"
#include "../render/animated_model.h"
#include "../render/brightness.h"
#include "../core/settings_ini.h"
#include "../rules/character.h"
#include "../rules/character_screen.h"
#include "../rules/combat.h"
#include "../rules/fort.h"
#include "../rules/hirelings.h"
#include "../rules/knowledge.h"
#include "../rules/quests.h"
#include "../rules/shops.h"
#include "../rules/skill_teachers.h"
#include "../world/calendar.h"
#include "../rules/party_create.h"
#include "../rules/portrait.h"
#include "../render/fire.h"
#include "../render/flame_light.h"
#include "../render/frame_timer.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/shadow_maps.h"
#include "../render/sky.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../audio/sound.h"
#include "../world/collision.h"
#include "../world/daylight.h"
#include "../world/indoor.h"
#include "../world/movers.h"
#include "../world/links.h"
#include "../world/movement.h"
#include "../world/region.h"
#include "../world/tables.h"
#include "../world/monster_row.h"
#include "../world/game_time.h"
#include "../world/talk.h"
#include "../rules/new_game.h"
#include "../rules/party_tables.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <utility>
#include <limits>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <variant>
#include <print>
#include <string>
#include <vector>

namespace {

// The creation screen's loop (plan party-create): the party accepted; none when the window closed, Escape was pressed
// (`back`: the main menu comes again, plan main-menu) or a shot was taken (--create --shot): the game ends with
// `status`.
std::optional<Party>
CreateParty(GlWindow& window, const PartyTables& tables, const Options& o, Music& music, int& status, bool& back) {
	PartyCreation creation = startCreation(tables);
	Rng rng(Scenario::running() || !o.shotPath.empty() ? 1U : SDL_GetTicksNS()); // the names a portrait step draws
	PartyCreateView view; // its textures go before the GL context: at the return
	bool typing = false; // SDL's text input on
	int frame = 0;
	std::optional<Party> party;
	auto canvasPoint = [&](float mx, float my, float& x, float& y) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		ui::toCanvas(ui::pageArea(ww, wh), ww, wh, static_cast<int>(mx), static_cast<int>(my), x, y);
	};
	auto layout = [&] {
		const ClassRow* row = tables.classRow(creation.choices[static_cast<size_t>(creation.member)].classId);
		return partyCreation(row != nullptr ? static_cast<int>(row->pickSkills.size()) : 0);
	};
	while (!party) {
		Audio::Update();
		music.Play(MENU_TRACK); // plan map-music: the title's goes on
		Scenario::beforeEvents({.window = window.window, .screen = "create", .music = trackName(music.Wanted())});
		SDL_Event event;
		while (SDL_PollEvent(&event) && !party) {
			const bool keyDown = event.type == SDL_EVENT_KEY_DOWN;
			const SDL_Scancode key = event.key.scancode;
			if (Scenario::ignored(event))
				continue;
			if (event.type == SDL_EVENT_QUIT)
				return std::nullopt;
			if (event.type == SDL_EVENT_TEXT_INPUT && creation.editingName)
				typeName(creation, event.text.text);
			else if (keyDown && creation.editingName) {
				if (key == SDL_SCANCODE_BACKSPACE)
					eraseName(creation);
				else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER || key == SDL_SCANCODE_ESCAPE ||
						 key == SDL_SCANCODE_TAB)
					creation.editingName = false;
			} else if (keyDown && !event.key.repeat && key == SDL_SCANCODE_ESCAPE) {
				back = true;
				return std::nullopt;
			} else if (keyDown && !event.key.repeat && (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER))
				party = creationClick(tables, creation, {CreationPart::Accept, -1}, rng);
			else if (keyDown && !event.key.repeat && key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
				creationClick(tables, creation, {CreationPart::Card, static_cast<int>(key - SDL_SCANCODE_1)}, rng);
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
				float x = 0.f, y = 0.f;
				canvasPoint(event.button.x, event.button.y, x, y);
				ui::releaseInfo();
				party = creationClick(tables, creation, creationAt(layout(), x, y), rng);
			} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT)
				ui::holdInfo(); // the pointed card, field or button's info box (plan right-click-info)
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
				ui::releaseInfo();
			if (event.type == SDL_EVENT_KEY_DOWN)
				ui::releaseInfo();
		}
		if (party)
			break;
		if (creation.editingName != typing) {
			typing = creation.editingName;
			if (typing)
				SDL_StartTextInput(window.window);
			else
				SDL_StopTextInput(window.window);
		}
		int w = 0, h = 0;
		window.pixelSize(w, h);
		PartyCreateFrame shown{&tables, &creation};
		float mx = 0.f, my = 0.f;
		SDL_GetMouseState(&mx, &my);
		shown.pointer = SDL_GetMouseFocus() == window.window;
		canvasPoint(mx, my, shown.x, shown.y);
		view.draw(shown, w, h, GameClock::now());
		FpsOverlay::draw(w, h);
		Brightness::apply(w, h);
		if (ShotTaken(o.shotPath, o.shotFrames, frame, w, h, status) || Scenario::afterDraw(w, h))
			return std::nullopt;
		window.swap();
	}
	if (typing)
		SDL_StopTextInput(window.window);
	return party;
}

int printErrors(const std::vector<std::string>& errors) {
	for (const std::string& e : errors)
		std::println(stderr, "{}", e);
	return 1;
}

// What stays from one game to the next (plan main-menu): the tables, the window, the command line, the settings.
struct Session {
	GlWindow& window;
	const Tables& tables;
	const PartyTables& partyTables;
	const std::map<std::string, Talk>& talk;
	Options& o;
	Settings& settings;
	std::vector<std::string>& errors;
	std::unique_ptr<Music>& music; // plan map-music: the game's one, once the window is open
};

// A party's starting items (each row's stay with its place), the --skill gifts, the --without items taken and the
// --condition ones (plan portraits).
void FitOut(const Session& s, Party& party) {
	const Options& o = s.o;
	giveStartingItems(s.tables, s.partyTables, TABLES_DIR, MEDIA_DIR, party, s.errors);
	Scenario::changeClasses(s.partyTables, party, s.errors); // before the skills given
	for (const Options::SkillGift& g : o.skills) {
		Character& c = party.members[static_cast<size_t>(g.member)];
		giveSkill(s.partyTables, c, g.skill, g.rank);
		if (g.level > 0)
			c.skills[static_cast<size_t>(g.skill)].level = g.level;
	}
	Scenario::giveItems(s.tables, party, s.errors);
	Scenario::grantAwards(s.tables, s.partyTables, s.talk, party, s.errors);
	for (const std::string& item : o.without)
		takeAway(party, item);
	for (const Options::MemberValue& c : o.conditions)
		party.members[static_cast<size_t>(c.member)].conditions.set(static_cast<size_t>(c.value));
	for (const Options::MemberValue& p : o.points)
		party.members[static_cast<size_t>(p.member)].skillPoints = p.value;
	for (const Options::MemberValue& x : o.xp)
		party.members[static_cast<size_t>(x.member)].experience = x.value;
}

// The start map (--map, default the first region) and where the party stands on it (--at, --entrance, --yaw); false
// (the errors in `errors` or printed) when it does not load or the place is off it.
bool LoadStart(
	const Options& o,
	const Tables& tables,
	std::vector<std::string>& errors,
	std::unique_ptr<World>& world,
	std::optional<Camera>& start
) {
	{
		const LoadPhase phase("LoadWorld");
		world = LoadWorld(tables, o.map, errors);
	}
	if (!world)
		return false;
	const auto* indoors = std::get_if<Indoors>(world.get());
	const auto* outdoors = std::get_if<Outdoors>(world.get());
	if (outdoors != nullptr && !outdoors->region.contains(o.atX.value_or(0.f), o.atZ.value_or(0.f))) {
		const Region& r = outdoors->region;
		std::println(stderr, "--at is outside the region (x 0 to {}, z 0 to {})", r.sizeX(), r.sizeZ());
		return false;
	}
	start = indoors != nullptr ? StartIndoors(*indoors, o) : StartOutdoors(*outdoors, o);
	return start.has_value();
}

// A new game from the main menu (plan main-menu) starts where a plain bin/game does: the flags that placed the first
// game or gave its party things are dropped.
void ResetStart(Options& o) {
	Options fresh;
	fresh.sound = o.sound;
	fresh.uiSkin = o.uiSkin;
	fresh.width = o.width;
	fresh.height = o.height;
	fresh.sizeGiven = o.sizeGiven;
	fresh.script = o.script;
	fresh.play = o.play;
	o = std::move(fresh);
}

// A new game's state from the command line (plan game-state-complete): `party` at `start` on --map.
GameState NewGameState(const Session& s, Party party, const Camera& start) {
	const Options& o = s.o;
	const bool run = Scenario::running();
	NewGameStart n{o.map, start, o.character, o.startMinute, o.startDate, o.weather};
	n.camera.pitchDeg = o.pitchDeg;
	n.fixed = run || !o.shotPath.empty(); // the fixed day's hour, a clear sky
	n.seed = run ? 1U : SDL_GetTicksNS(); // the fight (plan monster-combat): a run's random stream the same every time
	GameState game = newGameState(s.partyTables, std::move(party), n);
	Scenario::markVisited(s.tables, game, s.errors);
	arrive(game.maps[mapName(game.mapDir)], nullptr, game.time.day()); // plan region-monster-reset: nothing dead yet
	Scenario::setPlots(s.tables, game, s.errors);
	Scenario::setCleared(s.tables, game, s.errors);
	Scenario::setBounty(s.tables, game, s.errors);
	return game;
}

// How a game ended: the window closed, Exit, a shot taken or the script over (Quit); the main menu's New game; a saved
// game loaded (Load, plan save-load: it is played next).
enum class GameEnd : std::uint8_t { Quit, NewGame, Load };

// One game from its loading screen to its end, played from `game` (a new one, NewGameState, or a loaded one): `world`
// its map loaded, null to load it from game.mapDir. `status`: the game's exit code; `loaded`: the state to play next
// (GameEnd::Load).
GameEnd
Play(const Session& s, GameState& game, std::unique_ptr<World> world, int& status, std::unique_ptr<GameState>& loaded) {
	GlWindow& window = s.window;
	const Tables& tables = s.tables;
	const PartyTables& partyTables = s.partyTables;
	Options& o = s.o;
	std::vector<std::string>& errors = s.errors;
	if (!world) {
		const LoadPhase phase("LoadWorld");
		world = LoadWorld(tables, game.mapDir, errors, &game.maps, stageTimeOf(game.party, game.time));
		if (!world) {
			status = printErrors(errors);
			return GameEnd::Quit;
		}
	}
	if (const auto* outdoors = std::get_if<Outdoors>(world.get())) // an older save (plan region-borders)
		if (const std::optional<Body> inside = broughtInside(*outdoors->ground, outdoors->region, game.cam.body))
			game.cam.body = *inside;
	Logger::info("party", partyDump(partyTables, game.party));

	// The loading screen (plan loading-screen): up from the creation screen's end to the last step below. Steps: the
	// map's (ShowWorldSteps), then the sounds, the fight, the HUD and the character screens, the item pictures.
	constexpr int LATER_LOAD_STEPS = 4;
	auto loading = std::make_unique<LoadingScreen>(
		window,
		mapTitle(common(*world).header, game.mapDir),
		ShowWorldSteps(*world) + LATER_LOAD_STEPS
	);
	loading->draw();
	auto loadTotal = std::make_unique<LoadPhase>("total, party to world");
	std::map<std::string, std::unique_ptr<Shared>> models;
	Scene scene = ShowWorld(*world, tables, models, errors, loading.get());
	if (loading->quit() || !errors.empty()) {
		status = errors.empty() ? 0 : printErrors(errors);
		return GameEnd::Quit;
	}
	auto sounds = std::make_unique<MoveSounds>(); // the mixer goes before SDL does
	{
		const LoadPhase phase("move sounds");
		if (o.sound)
			LoadMoveSounds(*sounds);
	}
	loading->step();
	auto fight = std::make_unique<Fight>(game.fight, o.sound);
	auto villagers = std::make_unique<Villagers>(); // plan village-walkers
	{
		const LoadPhase phase("Fight::enter");
		EnterMap(game, *fight, *villagers, *world, tables, errors);
	}
	loading->step();
	if (loading->quit() || !errors.empty()) {
		status = errors.empty() ? 0 : printErrors(errors);
		return GameEnd::Quit;
	}
	auto screensPhase = std::make_unique<LoadPhase>("HUD and screens");
	const bool sameEveryTime = Scenario::running() || !o.shotPath.empty();
	auto hud = std::make_unique<PartyHud>(
		sameEveryTime ? 1U : SDL_GetTicksNS()
	); // its textures go before the GL context
	auto restScreen = std::make_unique<RestScreen>(); // plan calendar: its fonts too
	auto links = std::make_unique<LinkScreens>(); // its fonts too
	links->setPeople(&tables, &s.talk);
	links->setClock(&game.time); // plan coach-schedules
	links->setLand(&game.faction, &game.tax); // plans reputation, lesson-prices
	links->setMap(&game.mapDir); // plan hirelings
	links->setParty(&game.party, &partyTables, &game.selected, &game.talkRng); // a teacher's lessons, the quests
	loading->step();
	auto exploration = std::make_unique<Exploration>(Exploration::Parts{
		window,
		tables,
		partyTables,
		game,
		o,
		world,
		scene,
		models,
		errors,
		*fight,
		*villagers,
		*links,
		*restScreen,
		*hud,
		*sounds,
		s.settings,
		*s.music
	});
	loading->step();
	bool running = !loading->quit(); // the window closed during the load: the game ends at once
	loading.reset();
	screensPhase.reset();
	loadTotal.reset();
	ui::message(mapTitle(common(*world).header, game.mapDir));
	int frame = 0;
	while (running) {
		Scenario::beforeEvents(exploration->scenarioView());
		exploration->beginEvents();
		SDL_Event event;
		while (SDL_PollEvent(&event))
			if (!Scenario::ignored(event) && !exploration->handle(event))
				running = false;
		if (!exploration->update(frame))
			running = false;
		int w = 0, h = 0;
		window.pixelSize(w, h);
		exploration->draw(w, h);
		FpsOverlay::draw(w, h, exploration->menuOpen(), exploration->buildingOpen());
		Brightness::apply(w, h); // plan main-menu: Options' brightness
		if (ShotTaken(o.shotPath, o.shotFrames, frame, w, h, status) || Scenario::afterDraw(w, h))
			break;
		if (Bench::over(mapName(game.mapDir), w, h)) { // plan perf-tools: its time limit
			Scenario::stop("the time limit");
			break;
		}
		window.swap();
	}
	loaded = exploration->takeLoaded();
	const GameEnd end = loaded ? GameEnd::Load : running || !exploration->newGame() ? GameEnd::Quit : GameEnd::NewGame;
	exploration.reset(); // the character screen's textures
	scene = Scene{};
	models.clear();
	sounds.reset();
	hud.reset();
	restScreen.reset();
	links.reset();
	fight.reset();
	villagers.reset();
	world.reset(); // its GL buffers before the context goes
	return end;
}

} // namespace

int main(int argc, char* argv[]) {
	Paths::enterRootDir();
	Logger::initialize();
	Options o;
	if (!ParseOptions(argc, argv, o))
		return 1;
	if (!o.script.empty() && !ApplyScript(o))
		return 2;
	// The tables first (plan data-tables): the game refuses to start on any error in them, printing them all.
	std::vector<std::string> errors;
	const std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
	if (!loaded)
		return printErrors(errors);
	const Tables& tables = *loaded;
	checkTableFiles(tables, TABLES_DIR, MEDIA_DIR, errors);
	const std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
	const std::map<std::string, Talk> talk = loadTalk(TALK_DIR, tables, TABLES_DIR, errors); // plan village-npcs
	if (partyTables) {
		checkTeachers(*partyTables, talk, TALK_DIR, errors); // plan knowledge
		checkTalkNeeds(*partyTables, tables, talk, TALK_DIR, errors); // plan talk-options
		checkHires(*partyTables, tables, talk, TALK_DIR, errors); // plan hirelings
		checkFort(*partyTables, tables, talk, TABLES_DIR, TALK_DIR, errors); // plan fort-buildings
		checkBounties(*partyTables, tables, talk, TABLES_DIR, TALK_DIR, CONTENT_DIR "maps", errors); // monthly-bounties
		checkQuests(*partyTables, tables, TABLES_DIR, CONTENT_DIR "maps", errors); // plan village-quests
		checkCoachQuests(*partyTables, tables, TABLES_DIR, errors); // plan travel-locks
		checkShops(*partyTables, tables, TABLES_DIR, errors); // plan village-shops
		checkTongues(*partyTables, tables, TABLES_DIR, errors); // plan languages
	}
	if (!errors.empty() || !partyTables)
		return printErrors(errors);
	// The first game's party (plan party-stats): the default one, or the creation screen's (plan party-create).
	auto game = std::make_unique<GameState>();
	game->party = defaultParty(*partyTables);
	// The settings (plan main-menu): a played game's, from the user's config dir; a scenario run and a shot keep the
	// defaults.
	SettingsFile::setEnabled(o.shotPath.empty() && !Scenario::running());
	Settings settings = SettingsFile::load();
	settings.graphics.showFps = settings.graphics.showFps || o.fps;
	settings.graphics.vsync = settings.graphics.vsync && !o.bench;
	GlWindow window;
	std::unique_ptr<Music> music;
	const Session session{window, tables, *partyTables, talk, o, settings, errors, music};
	FitOut(session, game->party);
	if (!errors.empty())
		return printErrors(errors);
	if (o.partyDump) {
		std::print("{}", partyDump(*partyTables, game->party));
		return 0;
	}
	// The first game's map, checked before the window opens.
	std::unique_ptr<World> world;
	std::optional<Camera> start;
	if (!LoadStart(o, tables, errors, world, start))
		return errors.empty() ? 1 : printErrors(errors);

	if (!o.shotPath.empty() || Scenario::running()) {
		setenv("SDL_VIDEO_DRIVER", "x11", 0); // a headless run: on xvfb-run's display, not on a Wayland desktop
		o.sound = false;
	}
	if (!o.sound)
		SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"); // read when the mixer opens: it plays nothing
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::println(stderr, "SDL_Init: {}", SDL_GetError());
		return 1;
	}
	// The window: --size, else the settings' size and full screen.
	const bool full = settings.display.fullscreen && !o.sizeGiven;
	if (!window.open(
			"Magic Sword RPG",
			o.sizeGiven ? o.width : settings.display.width,
			o.sizeGiven ? o.height : settings.display.height,
			SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN : 0)
		)) {
		std::println(stderr, "No OpenGL 3.3 window: {}", SDL_GetError());
		return 1;
	}
	music = std::make_unique<Music>(FALLBACK_TRACK); // after the audio driver's hint
	ApplySettings(window, settings, &settings); // the brightness, the volumes, the quality
	if (o.bench)
		Bench::start(o.script);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glClearColor(0.f, 0.f, 0.f, 1.f); // outdoors the sky covers it
	ui::setSkin(o.uiSkin);
	// What comes first (plan main-menu): a plain start the main menu, then the party's creation (Escape there: the menu
	// again); --create the creation; a flag that starts in the game (and --quick) the game itself.
	bool menus = o.menu || (!o.create && !o.quick && !o.playFlag);
	enum class Step : std::uint8_t { Title, Create, Play };
	Step step = menus ? Step::Title : o.create ? Step::Create : Step::Play;
	bool fresh = true; // the game to play is a new one (NewGameState), not a loaded one
	int status = 0;
	for (bool running = true; running;)
		switch (step) {
		case Step::Title: {
			std::unique_ptr<GameState> loaded;
			const SaveLoader load = [&](const std::string& path, std::string& error) {
				return ReadSaveGame({tables, *partyTables, MEDIA_DIR}, path, error);
			};
			const MenuAction action = RunTitleMenu(window, settings, o, status, load, loaded, *music);
			running = action == MenuAction::NewGame || action == MenuAction::Load;
			step = Step::Create;
			if (action == MenuAction::Load) { // plan save-load: the saved game played, its map loaded from its state
				game = std::move(loaded);
				world.reset(); // the command line's start map: not the save's
				fresh = false;
				step = Step::Play;
			}
			break;
		}
		case Step::Create: {
			bool back = false;
			std::optional<Party> made = CreateParty(window, *partyTables, o, *music, status, back);
			if (!made) {
				running = back && menus;
				step = Step::Title;
				break;
			}
			game = std::make_unique<GameState>();
			game->party = std::move(*made);
			FitOut(session, game->party);
			fresh = true;
			step = Step::Play;
			break;
		}
		case Step::Play: {
			if (fresh) { // a new game: --map and the party's start on it
				if (!world && !LoadStart(o, tables, errors, world, start)) {
					status = printErrors(errors);
					running = false;
					break;
				}
				*game = NewGameState(session, std::move(game->party), *start);
				if (StagesStale(*world, game->maps, stageTimeOf(game->party, game->time))) // a script's plots, quests
					world.reset();
			}
			std::unique_ptr<GameState> loaded;
			switch (Play(session, *game, std::exchange(world, nullptr), status, loaded)) {
			case GameEnd::NewGame:
				ResetStart(o); // the main menu's New game: the creation, then the first region's start
				menus = true;
				step = Step::Create;
				break;
			case GameEnd::Load: // plan save-load: the saved game played on, its map loaded from its state
				game = std::move(loaded);
				fresh = false;
				menus = true; // its New game: the creation, as from the main menu
				break;
			case GameEnd::Quit:
				running = false;
				break;
			}
			break;
		}
		}
	status = Bench::finish(status);
	FpsOverlay::release();
	Detail::release();
	FrameTimer::release();
	ui::releaseTextures();
	music.reset(); // the mixer goes before SDL does
	window.close();
	SDL_Quit();
	return Scenario::finish(status);
}
