// Magic Sword RPG: a map seen at eye level: an outdoor region (plan map-outdoor), its trees and monsters standing on
// it, or an indoor map (plan map-indoor), its rooms lit by their lights. The party walks it (plan
// first-person-movement, src/world/movement.h): on the ground, up steps and gentle slopes, into shallow water, stopped
// by walls; it jumps and falls, its footsteps sound by the surface. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/game [--map NAME|DIR] [--at X Z] [--entrance ID] [--yaw DEG] [--pitch DEG] [--shot FILE.png]
//                 [--frames N] [--size WxH] [--no-sound] [--party-dump] [--ui-skin NAME] [--character N]
//                 [--skill N SKILL RANK]... [--points N AMOUNT]... [--hurt N HP]... [--condition N CONDITION]...
//                 [--create] [--quick]
//                 [--without ITEM]... [--play SCRIPT] [SCRIPT.txt]
// Plain bin/game (with --size, --ui-skin, --no-sound, --frames at most) starts on the party creation screen (plan
// party-create); any other flag starts in the game with the default party.
//   --create         the creation screen first even so (with --shot: a shot of it)
//   SCRIPT.txt       runs a scenario script headless on the virtual clock, exits with its result; --play SCRIPT runs
//                    its setup only, then you play (plan scenario-runner, src/game/scenario.h, docs/testing.md)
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
//   --weather SKY    the sky all day: clear, few, cloudy, overcast, rain or snow (plans weather-sunlight, rain;
//                    default the hashed weather of the date and hour, a scenario run or --shot clear)
// Keys: W S or the up and down arrows walk, the left and right arrows turn, A D strafe,
// Shift runs, X jumps, Page Up and Page Down look up and down, End looks ahead, Tab switches the camera mode
// (free look: the mouse turns the view; fixed: the mouse is a pointer, the right button held shows what is under it), 1
// to 4 select a character (or a click on its portrait), a click on the selected one's portrait or I opens its screen
// (plan inventory-screen: drag items in the grid, onto the doll, onto a portrait; a right-click identifies one, plan
// unidentified-items; A shows its Awards page, plan awards-page), H hurts the selected character (a debug key, plan
// portraits), C opens the spellbook (or its button; plan party-ui), Escape closes them, else quits. Space uses the
// door in reach (or a click on the view in the fixed camera mode; plan map-links): a corpse's gold (plan
// monster-combat), a building's screen, another map; else a switch or a door's face (plan map-movers); walking off a
// region's edge asks to travel on. Q attacks the closest monster in view, a click on a monster attacks it (free look:
// under the crosshair), a click on a corpse takes its gold (plan monster-combat); K kills the nearest monster and F5
// brings the map's back (debug keys).

#include "character_view.h"
#include "exploration.h"
#include "options.h"
#include "party_move.h"
#include "world_scene.h"
#include "fight.h"
#include "villagers.h"
#include "gl_window.h"
#include "indoor_view.h"
#include "link_screens.h"
#include "loading_view.h"
#include "party_create_view.h"
#include "party_hud.h"
#include "party_screens.h"
#include "screen.h"
#include "rest_screen.h"
#include "scenario.h"
#include "terrain_view.h"
#include "../core/loading_layout.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../core/ui_layout.h"
#include "../render/animated_model.h"
#include "../rules/character.h"
#include "../rules/character_screen.h"
#include "../rules/combat.h"
#include "../rules/knowledge.h"
#include "../rules/quests.h"
#include "../rules/shops.h"
#include "../world/calendar.h"
#include "../rules/party_create.h"
#include "../rules/portrait.h"
#include "../render/fire.h"
#include "../render/flame_light.h"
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
#include "../world/game_time.h"
#include "../world/talk.h"
#include "../../external/stb/stb_image_write.h"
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

bool WriteShot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	stbi_flip_vertically_on_write(1);
	return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

// The creation screen's loop (plan party-create): the party accepted; none when the window closed, Escape was pressed
// or a shot was taken (--create --shot): the game ends with `status`.
std::optional<Party> CreateParty(GlWindow& window, const PartyTables& tables, const Options& o, int& status) {
	PartyCreation creation = startCreation(tables);
	Rng rng(Scenario::running() || !o.shotPath.empty() ? 1U : SDL_GetTicksNS()); // the names a portrait step draws
	PartyCreateView view; // its textures go before the GL context: at the return
	bool typing = false; // SDL's text input on
	int frame = 0;
	std::optional<Party> party;
	auto canvasPoint = [&](float mx, float my, float& x, float& y) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		ui::toCanvas(
			ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, ww, wh),
			ww,
			wh,
			static_cast<int>(mx),
			static_cast<int>(my),
			x,
			y
		);
	};
	auto layout = [&] {
		const ClassRow* row = tables.classRow(creation.choices[static_cast<size_t>(creation.member)].classId);
		return partyCreation(row != nullptr ? static_cast<int>(row->pickSkills.size()) : 0);
	};
	while (!party) {
		Scenario::beforeEvents({.window = window.window, .screen = "create"});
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
			} else if (keyDown && !event.key.repeat && key == SDL_SCANCODE_ESCAPE)
				return std::nullopt;
			else if (keyDown && !event.key.repeat && (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER))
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
		if (!o.shotPath.empty() && ++frame >= o.shotFrames) {
			const bool ok = WriteShot(o.shotPath, w, h);
			std::println("{} {}", ok ? "Wrote" : "Failed to write", o.shotPath);
			status = ok ? 0 : 1;
			return std::nullopt;
		}
		if (Scenario::afterDraw(w, h))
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
		checkQuests(*partyTables, tables, TABLES_DIR, CONTENT_DIR "maps", errors); // plan village-quests
		checkShops(*partyTables, tables, TABLES_DIR, errors); // plan village-shops
	}
	if (!errors.empty() || !partyTables)
		return printErrors(errors);
	// The party (plan party-stats): the default one, or the creation screen's (plan party-create) once it is made.
	GameState game;
	game.party = defaultParty(*partyTables);
	// Its starting items (each row's stay with its place), the --skill gifts, the --without items taken and the
	// --condition ones (plan portraits).
	auto fitOut = [&] {
		giveStartingItems(tables, *partyTables, TABLES_DIR, MEDIA_DIR, game.party, errors);
		for (const Options::SkillGift& g : o.skills)
			giveSkill(*partyTables, game.party.members[static_cast<size_t>(g.member)], g.skill, g.rank);
		Scenario::giveItems(tables, game.party, errors);
		Scenario::grantAwards(*partyTables, game.party, errors);
		for (const std::string& item : o.without)
			takeAway(game.party, item);
		for (const Options::MemberValue& c : o.conditions)
			game.party.members[static_cast<size_t>(c.member)].conditions.set(static_cast<size_t>(c.value));
		for (const Options::MemberValue& p : o.points)
			game.party.members[static_cast<size_t>(p.member)].skillPoints = p.value;
	};
	fitOut();
	if (!errors.empty())
		return printErrors(errors);
	if (o.partyDump) {
		std::print("{}", partyDump(*partyTables, game.party));
		return 0;
	}
	std::unique_ptr<World> world;
	{
		const LoadPhase phase("LoadWorld");
		world = LoadWorld(tables, o.map, errors);
	}
	if (!world)
		return printErrors(errors);
	game.mapDir = o.map;
	auto* indoors = std::get_if<Indoors>(world.get());
	auto* outdoors = std::get_if<Outdoors>(world.get());
	if (outdoors != nullptr && !outdoors->region.contains(o.atX.value_or(0.f), o.atZ.value_or(0.f))) {
		const Region& r = outdoors->region;
		std::println(stderr, "--at is outside the region (x 0 to {}, z 0 to {})", r.sizeX(), r.sizeZ());
		return 1;
	}
	const std::optional<Camera> start = indoors != nullptr ? StartIndoors(*indoors, o) : StartOutdoors(*outdoors, o);
	if (!start)
		return 1;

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
	GlWindow window;
	if (!window.open("Magic Sword RPG", o.width, o.height, SDL_WINDOW_RESIZABLE)) {
		std::println(stderr, "No OpenGL 3.3 window: {}", SDL_GetError());
		return 1;
	}
	SDL_GL_SetSwapInterval(1);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glClearColor(0.f, 0.f, 0.f, 1.f); // outdoors the sky covers it
	ui::setSkin(o.uiSkin);
	if (o.create || (!o.quick && !o.playFlag)) {
		int status = 0;
		std::optional<Party> made = CreateParty(window, *partyTables, o, status);
		if (!made) {
			ui::releaseTextures();
			window.close();
			SDL_Quit();
			return Scenario::finish(status);
		}
		game.party = std::move(*made);
		fitOut();
	}
	game.selected = keepSelection(*partyTables, game.party, 0);
	if (o.character >= 0)
		game.selected = selectMember(*partyTables, game.party, game.selected, o.character);
	Logger::info("party", partyDump(*partyTables, game.party));

	// The loading screen (plan loading-screen): up from the creation screen's end to the last step below. Steps: the
	// map's (ShowWorldSteps), then the sounds, the fight, the HUD and the character screens, the item pictures.
	constexpr int LATER_LOAD_STEPS = 4;
	auto loading = std::make_unique<LoadingScreen>(
		window,
		indoors != nullptr ? indoors->map.name : outdoors->region.text.name,
		ShowWorldSteps(*world) + LATER_LOAD_STEPS
	);
	loading->draw();
	auto loadTotal = std::make_unique<LoadPhase>("total, party to world");
	std::map<std::string, std::unique_ptr<Shared>> models;
	Scene scene = ShowWorld(*world, tables, models, errors, loading.get());
	if (loading->quit() || !errors.empty()) {
		loading.reset();
		window.close();
		SDL_Quit();
		return errors.empty() ? Scenario::finish(0) : printErrors(errors);
	}
	auto sounds = std::make_unique<MoveSounds>(); // the mixer goes before SDL does
	{
		const LoadPhase phase("move sounds");
		if (o.sound)
			LoadMoveSounds(*sounds);
	}
	loading->step();
	// The fight (plan monster-combat): a run's random stream is the same every time.
	game.fight = FightState(Scenario::running() ? 1U : SDL_GetTicksNS());
	auto fight = std::make_unique<Fight>(game.fight, o.sound);
	auto villagers = std::make_unique<Villagers>(); // plan village-walkers
	{
		const LoadPhase phase("Fight::enter");
		EnterFight(game, *fight, *villagers, *world, tables, errors);
	}
	loading->step();
	if (loading->quit() || !errors.empty()) {
		loading.reset();
		window.close();
		SDL_Quit();
		return errors.empty() ? Scenario::finish(0) : printErrors(errors);
	}
	game.cam = *start;
	game.cam.pitchDeg = o.pitchDeg;
	auto screensPhase = std::make_unique<LoadPhase>("HUD and screens");
	auto hud = std::make_unique<PartyHud>(); // its textures go before the GL context
	auto restScreen = std::make_unique<RestScreen>(); // plan calendar: its fonts too
	auto links = std::make_unique<LinkScreens>(); // its fonts too
	links->setPeople(&tables, &talk);
	links->setParty(&game.party, &*partyTables, &game.selected); // a teacher's lessons, the quests
	loading->step();
	// The game's clock (plan time-of-day): a scenario run and a shot start at the fixed day's hour unless told.
	game.time.setClock(o.startMinute.value_or(!o.shotPath.empty() || Scenario::running() ? FAIR_MINUTE : START_MINUTE));
	if (o.startDate) // plan calendar: the script's date, the clock's hour kept
		game.time.passDays(gameDayOf(*o.startDate) - 1);
	// The sky (plan weather-sunlight): a run and a shot keep a clear one unless told.
	game.sky = o.weather									? o.weather
			   : !o.shotPath.empty() || Scenario::running() ? std::optional(SkyKind::Clear)
															: std::nullopt;
	for (Character& c : game.party.members) // the start's conditions set in now (plan magic-normal-spells)
		c.conditionSince.fill(game.time.minutes);
	auto exploration = std::make_unique<Exploration>(Exploration::Parts{
		window,
		tables,
		*partyTables,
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
		*sounds
	});
	loading->step();
	bool running = !loading->quit(); // the window closed during the load: the game ends at once
	loading.reset();
	screensPhase.reset();
	loadTotal.reset();
	ui::message(indoors != nullptr ? indoors->map.name : outdoors->region.text.name);
	int frame = 0;
	int status = 0;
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
		if (!o.shotPath.empty() && ++frame >= o.shotFrames) {
			const bool ok = WriteShot(o.shotPath, w, h);
			std::println("{} {}", ok ? "Wrote" : "Failed to write", o.shotPath);
			status = ok ? 0 : 1;
			break;
		}
		if (Scenario::afterDraw(w, h))
			break;
		window.swap();
	}
	exploration.reset(); // the character screen's textures
	scene = Scene{};
	models.clear();
	sounds.reset();
	hud.reset();
	restScreen.reset();
	links.reset();
	fight.reset();
	villagers.reset();
	ui::releaseTextures();
	world.reset(); // its GL buffers before the context goes
	window.close();
	SDL_Quit();
	return Scenario::finish(status);
}
