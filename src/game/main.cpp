// Magic Sword RPG: a map seen at eye level: an outdoor region (plan map-outdoor), its trees and monsters standing on
// it, or an indoor map (plan map-indoor), its rooms lit by their lights. The party walks it (plan
// first-person-movement, src/world/movement.h): on the ground, up steps and gentle slopes, into shallow water, stopped
// by walls; it jumps and falls, its footsteps sound by the surface. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/game [--map content/maps/NAME] [--at X Z] [--entrance ID] [--yaw DEG] [--pitch DEG] [--shot FILE.png]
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
//   --map DIR        the map to show (default content/maps/pagirys, the first region; plan village-map): a region
//   (DIR/region.map) or an indoor map
//                    (DIR/indoor.map); its errors are printed and the game ends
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
// Keys: W S or the up and down arrows walk, the left and right arrows turn, A D strafe,
// Shift runs, X jumps, Page Up and Page Down look up and down, End looks ahead, Tab switches the camera mode
// (free look: the mouse turns the view; fixed: the mouse is a pointer, the right button held looks), 1 to 4 select a
// character (or a click on its portrait), a click on the selected one's portrait or I opens its screen (plan
// inventory-screen: drag items in the grid, onto the doll, onto a portrait; a right-click identifies one, plan
// unidentified-items; A shows its Awards page, plan awards-page), H hurts the selected character (a debug key, plan
// portraits), C opens the spellbook (or its button; plan party-ui), Escape closes them, else quits. Space uses the
// door in reach (or a click on the view in the fixed camera mode; plan map-links): a corpse's gold (plan
// monster-combat), a building's screen, another map; else a switch or a door's face (plan map-movers); walking off a
// region's edge asks to travel on. Q attacks the closest monster in view, a click on a monster attacks it (free look:
// under the crosshair), a click on a corpse takes its gold (plan monster-combat); K kills the nearest monster and F5
// brings the map's back (debug keys).

#include "character_view.h"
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

constexpr float MOUSE_DEG_PER_PIXEL = 0.15f;
constexpr float MAX_MOVER_SECONDS = 0.1f; // a long frame moves the doors and lifts no farther (as the party)
constexpr float DOWN_FADE_SECONDS = 2.f; // the whole party down: the view fades out this long (plan monster-combat)
constexpr const char* FIRST_VILLAGE = "pagirys"; // where the party wakes: the map's start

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
				party = creationClick(tables, creation, {CreationPart::Accept, -1});
			else if (keyDown && !event.key.repeat && key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
				creationClick(tables, creation, {CreationPart::Card, static_cast<int>(key - SDL_SCANCODE_1)});
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
				float x = 0.f, y = 0.f;
				canvasPoint(event.button.x, event.button.y, x, y);
				ui::releaseInfo();
				party = creationClick(tables, creation, creationAt(layout(), x, y));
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
	if (partyTables)
		checkTeachers(*partyTables, talk, TALK_DIR, errors); // plan knowledge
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
	auto enterFight = [&] {
		static const std::vector<Obstacle> NO_DECOR;
		fight->enter(
			outdoors != nullptr ? &outdoors->region : nullptr,
			tables,
			outdoors != nullptr ? outdoors->obstacles : NO_DECOR,
			mapName(game.mapDir),
			errors
		);
		villagers->enter(
			outdoors != nullptr ? &outdoors->region : nullptr,
			tables,
			outdoors != nullptr ? outdoors->obstacles : NO_DECOR,
			errors
		);
		if (fight->state().provoked()) // plan village-walkers: attacked once, the villagers stay monsters
			fight->join(tables, villagers->leave(), -1);
	};
	{
		const LoadPhase phase("Fight::enter");
		enterFight();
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
	auto characterView = std::make_unique<CharacterView>();
	auto links = std::make_unique<LinkScreens>(); // its fonts too
	links->setPeople(&tables, &talk);
	links->setParty(&game.party, &*partyTables); // a teacher's lessons (plan knowledge)
	loading->step();
	std::optional<Trip> trip; // a door's or the travel prompt's, taken before the next move (plan map-links)
	EdgeWatch edgeWatch;
	int doorNear = -1; // the door in reach last frame: its hint shows once it comes in reach
	bool spellbook = false;
	// The character's screen (plan inventory-screen): whose (-1: closed), and the item the pointer drags on it.
	int screen = o.character;
	std::optional<HeldItem> held;
	// Its page left of the doll (plan character-stats-page): I opens the one last shown.
	CharacterPage page = CharacterPage::Inventory;
	int awardsScroll = 0; // the Awards page's lines scrolled (plan awards-page)
	CharacterScreenLayout screenLayout = characterScreen(page);
	ItemPictures itemPictures{MEDIA_DIR};
	loading->step();
	const bool quitWhileLoading = loading->quit();
	loading.reset();
	screensPhase.reset();
	loadTotal.reset();
	auto closeScreen = [&] {
		if (held)
			putBack(game.party, *held);
		held.reset();
		screen = -1;
	};
	ui::message(indoors != nullptr ? indoors->map.name : outdoors->region.text.name);
	// The pointer on the party bar's canvas (the square canvas 100 high), from window coordinates.
	auto barPoint = [&](float mx, float my, float& x, float& y) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		const float unit = 100.f / static_cast<float>(std::max(wh, 1)); // a window point in canvas units
		x = mx * unit;
		y = 100.f - my * unit;
	};
	// The pointer on the 160 x 100 canvas of the screens, from window coordinates.
	auto screenPoint = [&](float mx, float my, float& x, float& y) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		const ui::Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, ww, wh);
		ui::toCanvas(area, ww, wh, static_cast<int>(mx), static_cast<int>(my), x, y);
	};
	// The party bar's layout in the window now.
	auto barLayout = [&] {
		int w = 0, h = 0;
		window.pixelSize(w, h);
		return ui::partyBar(100.f * static_cast<float>(w) / static_cast<float>(std::max(h, 1)));
	};
	auto select = [&](int wanted) {
		const int was = game.selected;
		game.selected = selectMember(*partyTables, game.party, game.selected, wanted);
		if (game.selected == was && wanted != was && wanted >= 0 && wanted < PARTY_SIZE) {
			const Character& c = game.party.members[static_cast<size_t>(wanted)];
			const Condition worst = worstCondition(*partyTables, c.conditions);
			ui::message(std::format("{} is {}", c.name, partyTables->condition(worst).name));
		}
	};
	auto fightParty = [&] { return FightParty{&tables, &*partyTables, &game.party, &game.cam.body, game.cam.yawDeg}; };
	// The use key (plan map-links, map-movers, monster-combat): a corpse in reach, the door in reach, else a switch or
	// a mover.
	auto partySpot = [&] { return PartySpot{game.cam.body.x, game.cam.body.feet, game.cam.body.z, game.cam.eye()}; };
	auto talkTo = [&](int walker) { links->openTalk(villagers->talkTo(walker, partySpot())); }; // plan village-walkers
	auto use = [&] {
		if (const int corpse = fight->state().corpseInReach(fightParty()); corpse >= 0)
			fight->loot(fightParty(), corpse); // plan monster-combat: a corpse's gold
		else if (const int walker = villagers->inReach(partySpot(), game.cam.yawDeg); walker >= 0)
			talkTo(walker);
		else if (doorInReach(scene.doors, game.cam.body, game.cam.yawDeg) >= 0)
			trip = UseDoor(*world, scene, game.cam, game.mapDir, *links);
		else if (indoors != nullptr)
			UseMover(*indoors, tables, game.party, game.cam);
	};
	// A click on the view (plan monster-combat): a monster under it attacked, a corpse looted, else the use key's.
	auto clickView = [&](float mx, float my) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		const float aspect = static_cast<float>(ww) / static_cast<float>(std::max(wh, 1));
		const ViewRay ray = RayThrough(
			game.cam,
			2.f * mx / static_cast<float>(std::max(ww, 1)) - 1.f,
			1.f - 2.f * my / static_cast<float>(std::max(wh, 1)),
			aspect
		);
		const int i = fight->state().pick(ray);
		if (const int walker = villagers->pick(ray); walker >= 0 && i < 0) {
			const Walker& w = villagers->walker(walker);
			if (std::hypot(w.x - game.cam.body.x, w.z - game.cam.body.z) <=
				WalkerTuning::TALK_REACH + WalkerTuning::RADIUS + BodyTuning::RADIUS)
				talkTo(walker);
			else
				ui::message(w.row->name + " is too far to talk to");
		} else if (i >= 0 && fight->state().isCorpse(i))
			fight->loot(fightParty(), i);
		else if (i >= 0 && game.downFor < 0.f)
			fight->attack(fightParty(), game.selected, i, GameClock::now());
		else
			use();
	};
	int switchNear = -1; // the switch in reach last frame: its hint shows once it comes in reach
	bool running = !quitWhileLoading; // the window closed during the load: the game ends at once
	bool looking = false; // the right mouse button held, in the fixed camera mode
	bool pointerHeld = game.cam.freeLook; // the window holds the pointer (relative mouse mode) for free look
	int frame = 0;
	int last = GameClock::now();
	int status = 0;
	// The game's clock (plan time-of-day): a scenario run and a shot start at the fixed day's hour unless told.
	game.time.setClock(o.startMinute.value_or(!o.shotPath.empty() || Scenario::running() ? FAIR_MINUTE : START_MINUTE));
	if (o.startDate) // plan calendar: the script's date, the clock's hour kept
		game.time.passDays(gameDayOf(*o.startDate) - 1);
	bool enemiesNear = false; // a rest refused (plan calendar): set each frame
	auto restContext = [&] { return RestContext{&game.party, &game.time, &tables.months, enemiesNear}; };
	// What the scenario runner reads and drives (plan scenario-runner).
	auto scenarioView = [&] {
		const char* shown = links->open()		   ? links->shown()
							: restScreen->isOpen() ? "rest"
							: screen >= 0		   ? "character"
							: spellbook			   ? "spellbook"
												   : "game";
		Scenario::View view{
			window.window,
			&game,
			screen,
			spellbook,
			shown,
			mapName(game.mapDir),
			fight->state().alive(),
			fight->state().corpses(),
			fight->state().hostile()
		};
		view.walkers = villagers->count();
		if (const NpcRow* person = links->person()) {
			view.npc = person->id;
			if (const std::string topic = links->topic(); !topic.empty())
				view.topic = topic;
		}
		return view;
	};
	while (running) {
		Scenario::beforeEvents(scenarioView());
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			const bool keyDown = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
			if (Scenario::ignored(event))
				continue;
			if (keyDown) // a key may change the screen: the info box goes (plan right-click-info)
				ui::releaseInfo();
			if (event.type == SDL_EVENT_QUIT)
				running = false;
			else if (links->open()) { // a building's screen or the travel prompt takes the keys and clicks
				int ww = 1, wh = 1;
				SDL_GetWindowSize(window.window, &ww, &wh);
				if (std::optional<Trip> chosen = links->handle(event, ww, wh))
					trip = chosen;
			} else if (restScreen->isOpen()) { // plan calendar: the rest screen takes the keys and clicks
				int ww = 1, wh = 1;
				SDL_GetWindowSize(window.window, &ww, &wh);
				RestContext context = restContext();
				restScreen->handle(event, ww, wh, context);
			} else if (keyDown && !spellbook && screen < 0 && game.downFor < 0.f &&
					   event.key.scancode == SDL_SCANCODE_R) {
				restScreen->open(); // plan calendar
			} else if (keyDown && !spellbook && screen < 0 &&
					   (event.key.scancode == SDL_SCANCODE_SPACE || event.key.scancode == SDL_SCANCODE_F))
				use(); // F talks too (plans village-npcs, village-walkers)
			else if (keyDown && !spellbook && screen < 0 && game.downFor < 0.f &&
					 event.key.scancode == SDL_SCANCODE_Q) {
				// plan monster-combat; a villager nearer than any monster in view (plan village-walkers): the
				// villagers all turn monster (whatever walks outside can be killed) and it is attacked
				int target = -1;
				float distance = 0.f;
				if (const int walker = villagers->inView(partySpot(), game.cam.yawDeg, distance);
					walker >= 0 && distance < fight->state().targetDistance(fightParty()))
					target = fight->join(tables, villagers->leave(), walker);
				fight->attack(fightParty(), game.selected, target, GameClock::now());
			} else if (keyDown && !spellbook && screen < 0 && event.key.scancode == SDL_SCANCODE_K)
				fight->killNearest(fightParty()); // debug keys (plan monster-combat): kill the nearest...
			else if (keyDown && !spellbook && screen < 0 && event.key.scancode == SDL_SCANCODE_F5) {
				fight->respawn(
					tables,
					outdoors != nullptr ? outdoors->obstacles : std::vector<Obstacle>{}
				); // ...respawn
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_ESCAPE) {
				if (screen >= 0)
					closeScreen();
				else if (spellbook)
					spellbook = false;
				else
					running = false;
			} else if (keyDown && event.key.scancode >= SDL_SCANCODE_1 && event.key.scancode <= SDL_SCANCODE_4) {
				select(static_cast<int>(event.key.scancode - SDL_SCANCODE_1));
				if (screen >= 0 && !held)
					screen = static_cast<int>(event.key.scancode - SDL_SCANCODE_1);
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_H && game.selected >= 0) {
				// A debug key until combat (plan portraits): a hit on the selected one.
				loseHealth(game.party.members[static_cast<size_t>(game.selected)], 3);
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_C) {
				closeScreen();
				spellbook = !spellbook;
			} else if (keyDown && screen >= 0 && event.key.scancode == SDL_SCANCODE_A) {
				page = CharacterPage::Awards; // plan awards-page: A while the screen is open
				awardsScroll = 0;
				screenLayout = characterScreen(page);
			} else if (screen >= 0 && page == CharacterPage::Awards && event.type == SDL_EVENT_MOUSE_WHEEL) {
				awardsScroll = awardsPage(
								   screenLayout,
								   *partyTables,
								   game.party,
								   screen,
								   awardsScroll - static_cast<int>(event.wheel.y)
				)
								   .scroll;
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_I) {
				if (screen >= 0)
					closeScreen();
				else {
					spellbook = false;
					screen = std::max(game.selected, 0);
				}
			} else if (!game.cam.freeLook && screen >= 0 && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_LEFT) {
				// On the character's screen: a portrait shows that character, an item is taken up.
				float bx = 0.f, by = 0.f, x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, bx, by);
				screenPoint(event.button.x, event.button.y, x, y);
				ui::releaseInfo();
				if (const int slot = ui::portraitAt(barLayout(), bx, by); slot >= 0) {
					select(slot);
					screen = slot;
				} else if (const std::optional<ScreenButton> button = buttonAt(screenLayout, x, y); button && !held) {
					// MM7's buttons: Exit closes, the others show their page (plans character-stats-page,
					// character-skills-page, awards-page).
					if (*button == ScreenButton::Exit)
						closeScreen();
					else {
						page = buttonPage(*button).value_or(CharacterPage::Inventory);
						awardsScroll = 0;
						screenLayout = characterScreen(page);
					}
				} else if (page == CharacterPage::Skills && !held) {
					// A skill's row: raised by a level if the points allow it, else the message line says why.
					Character& c = game.party.members[static_cast<size_t>(screen)];
					if (const std::optional<Skill> skill =
							skillRowAt(skillsPage(screenLayout, *partyTables, c), x, y)) {
						if (const std::string why = clickSkill(c, *skill); !why.empty())
							ui::message(why);
					} else
						held = pickUp(tables, game.party, screen, screenLayout, itemPictures, x, y); // the doll's
				} else if (!held)
					held = pickUp(tables, game.party, screen, screenLayout, itemPictures, x, y);
			} else if (screen >= 0 && held && event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
					   event.button.button == SDL_BUTTON_LEFT) {
				float bx = 0.f, by = 0.f, x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, bx, by);
				screenPoint(event.button.x, event.button.y, x, y);
				const int portrait = ui::portraitAt(barLayout(), bx, by);
				const DropTarget target = dropTarget(
					screenLayout,
					tables,
					game.party.members[static_cast<size_t>(screen)],
					*held,
					x,
					y,
					portrait
				);
				if (const std::string why = drop(tables, *partyTables, game.party, screen, *held, target, itemPictures);
					!why.empty())
					ui::message(why);
				held.reset();
			} else if (!game.cam.freeLook && !spellbook && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_LEFT) {
				float x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, x, y);
				const ui::PartyBarLayout layout = barLayout();
				ui::releaseInfo();
				if (const int slot = ui::portraitAt(layout, x, y); slot >= 0 && slot == game.selected)
					screen = slot; // the selected one's portrait: its screen
				else if (slot >= 0)
					select(slot);
				else if (layout.spellbook.contains(x, y))
					spellbook = true;
				else if (layout.dial.contains(x, y) && game.downFor < 0.f)
					restScreen->open(); // the sundial (plan calendar)
				else if (y > layout.bar.y + layout.bar.h) // the view: a monster, a corpse, else use what is there
					clickView(event.button.x, event.button.y);
			} else if (game.cam.freeLook && !spellbook && screen < 0 && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_LEFT) {
				int ww = 1, wh = 1; // free look: under the crosshair, the view's middle
				SDL_GetWindowSize(window.window, &ww, &wh);
				clickView(static_cast<float>(ww) / 2.f, static_cast<float>(wh) / 2.f);
			} else if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_TAB &&
					   !event.key.repeat) {
				game.cam.freeLook = !game.cam.freeLook;
				looking = false;
				closeScreen(); // the free look has no pointer
				SDL_SetWindowRelativeMouseMode(window.window, game.cam.freeLook);
			} else if (!game.cam.freeLook && screen >= 0 && !held && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				// On the character's screen: a right-click on an item identifies it (plan unidentified-items), then
				// shows its info box while held (plan right-click-info).
				float x = 0.f, y = 0.f;
				screenPoint(event.button.x, event.button.y, x, y);
				if (const std::string text =
						identifyAt(tables, *partyTables, game.party, screen, screenLayout, itemPictures, x, y);
					!text.empty())
					ui::message(text);
				ui::holdInfo();
			} else if (!game.cam.freeLook && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				// The right button on a portrait or the spellbook button: its info box (plan right-click-info);
				// elsewhere it looks around.
				float x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, x, y);
				const ui::PartyBarLayout layout = barLayout();
				if (screen >= 0 || spellbook || ui::portraitAt(layout, x, y) >= 0 || layout.spellbook.contains(x, y) ||
					layout.dial.contains(x, y) || layout.food.contains(x, y) || layout.gold.contains(x, y))
					ui::holdInfo();
				else
					looking = SDL_SetWindowRelativeMouseMode(window.window, true);
			} else if (!game.cam.freeLook && event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				ui::releaseInfo();
				if (looking)
					SDL_SetWindowRelativeMouseMode(window.window, false);
				looking = false;
			} else if (event.type == SDL_EVENT_MOUSE_MOTION && (looking || game.cam.freeLook)) {
				game.cam.yawDeg -= event.motion.xrel * MOUSE_DEG_PER_PIXEL;
				game.cam.pitchDeg = std::clamp(
					game.cam.pitchDeg - event.motion.yrel * MOUSE_DEG_PER_PIXEL,
					-BodyTuning::MAX_PITCH_DEG,
					BodyTuning::MAX_PITCH_DEG
				);
			}
		}
		// A building's screen or a talk box needs the pointer (plans village-npcs, village-walkers): free look lets it
		// go while one is open.
		if (const bool relative = looking || (game.cam.freeLook && !links->open() && !restScreen->isOpen());
			relative != pointerHeld) {
			SDL_SetWindowRelativeMouseMode(window.window, relative);
			pointerHeld = relative;
		}
		if (o.use && frame == 1) { // --use: after the first frame
			if (links->open())
				trip = links->choose(0);
			else
				use();
			o.use = false;
		}
		if (trip) {
			bool quitDuringTrip = false; // the window closed while the loading screen was up (plan loading-screen)
			const bool took =
				TakeTrip(window, quitDuringTrip, *trip, tables, game.mapDir, world, scene, game.cam, models, errors);
			if (quitDuringTrip)
				running = false;
			if (took) {
				game.time.passDays(trip->days); // the days on the road (plan time-of-day)
				indoors = std::get_if<Indoors>(world.get());
				outdoors = std::get_if<Outdoors>(world.get());
				enterFight();
				for (const std::string& e : errors)
					LOG_ERROR("fight", e);
				edgeWatch = EdgeWatch{};
				doorNear = -1;
				switchNear = -1;
				ui::message(
					trip->days > 0 ? std::format(
										 "{}: {} day{} on the road",
										 displayName(trip->map),
										 trip->days,
										 trip->days == 1 ? "" : "s"
									 )
								   : displayName(trip->map)
				);
				if (game.waking)
					ui::message("The party wakes in " + displayName(trip->map) + ", half its gold gone");
			} else {
				printErrors(errors);
				ui::message("The way to " + displayName(trip->map) + " is blocked (see game.log)");
				for (const std::string& e : errors)
					LOG_ERROR("links", e);
			}
			errors.clear();
			trip.reset();
			game.waking = false;
		}
		const int now = GameClock::now();
		const float seconds = static_cast<float>(now - last) / 1000.f;
		// A screen holds the party and the world still; the rest screen runs the clock itself (plan calendar).
		const bool still = spellbook || screen >= 0 || links->open() || restScreen->isOpen();
		if (outdoors != nullptr) { // the living monsters block the party (plan monster-combat)
			outdoors->withMonsters = outdoors->obstacles;
			fight->state().addObstacles(outdoors->withMonsters);
			villagers->addObstacles(outdoors->withMonsters); // plan village-walkers: they block the party too
		}
		enemiesNear = fight->state().enemyNear(game.cam.body.x, game.cam.body.z, SAFE_DISTANCE);
		if (restScreen->isOpen()) {
			RestContext context = restContext();
			restScreen->update(seconds, context);
		}
		if (!still && game.downFor < 0.f)
			Move(*world, tables, game.cam, *sounds, Scenario::keyboard(SDL_GetKeyboardState(nullptr)), seconds);
		if (!still) {
			game.time.pass(seconds); // a screen holds the clock too (plan time-of-day)
			const Ground& base = indoors != nullptr ? static_cast<const Ground&>(*indoors->ground) : *outdoors->ground;
			const ObstacleGround ground(base, indoors != nullptr ? indoors->obstacles : outdoors->obstacles);
			fight->update(ground, fightParty(), seconds);
			villagers->update(ground, partySpot(), seconds);
		}
		// The whole party down (plan monster-combat): the view fades out, then it wakes at the first village.
		if (fight->state().partyDown() && game.downFor < 0.f) {
			game.downFor = 0.f;
			ui::message("The whole party is down");
		}
		if (game.downFor >= 0.f) {
			game.downFor += seconds;
			if (game.downFor >= DOWN_FADE_SECONDS) {
				wakeParty(game.party);
				fight->state().clearDown();
				game.downFor = -1.f;
				game.waking = true;
				trip = Trip{.map = FIRST_VILLAGE};
			}
		}
		last = now;
		if (indoors != nullptr) { // the doors and lifts (plan map-movers), the party on them
			const MapMovers::Update moved = indoors->movers->update(
				game.cam.body,
				std::min(seconds, MAX_MOVER_SECONDS),
				[&](std::string_view item) { return carries(game.party, item); }
			);
			if (moved.moved)
				indoors->view->rebuildMoving(indoors->map, tables);
			if (moved.stepped.result == Triggered::Result::Locked)
				if (const ItemRow* key = tables.item(moved.stepped.key))
					ui::message(std::format("Locked: it takes the {}", key->name));
			if (const int near = indoors->movers->switchInReach(game.cam.body, game.cam.yawDeg); near != switchNear) {
				switchNear = near;
				if (near >= 0)
					ui::message("A switch: Space to pull");
			}
		}
		if (outdoors != nullptr && !links->open())
			if (const std::optional<Side> side = edgeWatch.update(outdoors->region, game.cam.body.x, game.cam.body.z))
				if (const std::optional<Trip> over =
						tripOver(outdoors->region, *side, game.cam.body.x, game.cam.body.z, game.cam.yawDeg))
					links->askTravel(*over);
		if (const int near = doorInReach(scene.doors, game.cam.body, game.cam.yawDeg); near != doorNear) {
			doorNear = near;
			if (near >= 0)
				ui::message(DoorHint(*world, near));
		}
		game.hurtFaces.update(game.party, now);
		for (const Options::MemberValue& h : o.hurts) // --hurt: after the first frame's look, so the next sees the loss
			loseHealth(game.party.members[static_cast<size_t>(h.member)], h.value);
		o.hurts.clear();
		game.selected = keepSelection(*partyTables, game.party, game.selected);
		// The worn gear's hit_points and spell_points and attributes: the maxima follow at once (plan
		// character-stats-page).
		for (Character& c : game.party.members)
			updateMaxima(tables, *partyTables, c);

		int w = 0, h = 0;
		window.pixelSize(w, h);
		// A screen takes the window above the party bar: no 3D view behind it (plan full-screen-screens).
		if (screen >= 0 || spellbook || links->fullScreen() || restScreen->isOpen()) {
			glViewport(0, 0, w, h);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			ui::screenGround(w, h);
		} else
			DrawScene(
				*world,
				game.cam,
				scene.standing,
				scene.flames,
				*fight,
				*villagers,
				dayAt(dayOfYear(game.time.day()), game.time.minuteOfDay(), static_cast<float>(Z_FAR)),
				w,
				h
			);
		MinimapView& minimap = scene.minimap;
		if (indoors != nullptr)
			minimap.follow(indoors->map, tables, game.cam.body.x, game.cam.body.z, game.cam.body.feet);
		else
			minimap.follow(outdoors->region, game.cam.body.x, game.cam.body.z);
		minimap.monsters.clear();
		fight->minimapDots(minimap.monsters);
		PartyHudFrame hudFrame{partyTables.operator->(), &game, &minimap};
		hudFrame.spellbook = spellbook;
		hudFrame.characterScreen = screen >= 0 || restScreen->isOpen(); // a screen with its own info boxes
		for (int i = 0; i < PARTY_SIZE; i++) // plan monster-combat: recovering portraits grey, the acting one flashes
			hudFrame.recovering[static_cast<size_t>(i)] = fight->state().recovering(i);
		hudFrame.acted = fight->state().acted();
		hudFrame.actedAt = fight->state().actedAt();
		hudFrame.fade = game.downFor >= 0.f ? std::min(1.f, game.downFor / DOWN_FADE_SECONDS) : 0.f;
		hudFrame.crosshair = game.cam.freeLook && screen < 0 && !spellbook;
		hudFrame.months = &tables.months; // plan calendar
		hudFrame.calendar = knows(game.party, "calendar");
		float mx = 0.f, my = 0.f;
		SDL_GetMouseState(&mx, &my);
		if (!game.cam.freeLook && !looking) {
			hudFrame.pointer = true;
			barPoint(mx, my, hudFrame.pointerX, hudFrame.pointerY);
		}
		hud->draw(hudFrame, w, h, now);
		if (screen >= 0) {
			CharacterViewFrame view{&tables, &*partyTables, &game.party, screen, page, held ? &*held : nullptr};
			view.awardsScroll = awardsScroll;
			view.pointer = hudFrame.pointer;
			view.pictures = &itemPictures;
			screenPoint(mx, my, view.x, view.y);
			characterView->draw(view, w, h);
		}
		if (restScreen->isOpen()) {
			int ww = 1, wh = 1;
			SDL_GetWindowSize(window.window, &ww, &wh);
			std::optional<ui::Point> mouse;
			if (hudFrame.pointer || game.cam.freeLook)
				mouse = ui::Point{mx, my};
			restScreen->draw(w, h, mouse, ww, wh, restContext());
		}
		if (links->open()) {
			int ww = 1, wh = 1;
			SDL_GetWindowSize(window.window, &ww, &wh);
			std::optional<ui::Point> mouse;
			if (hudFrame.pointer || game.cam.freeLook) { // free look lets the pointer go while one is open
				float mx = 0.f, my = 0.f;
				SDL_GetMouseState(&mx, &my);
				mouse = ui::Point{mx, my};
			}
			links->draw(w, h, mouse, ww, wh);
		}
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
	scene = Scene{};
	models.clear();
	sounds.reset();
	hud.reset();
	restScreen.reset();
	characterView.reset();
	links.reset();
	fight.reset();
	villagers.reset();
	ui::releaseTextures();
	world.reset(); // its GL buffers before the context goes
	window.close();
	SDL_Quit();
	return Scenario::finish(status);
}
