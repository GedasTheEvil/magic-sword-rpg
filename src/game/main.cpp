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

constexpr double Z_NEAR = 0.1;
constexpr double Z_FAR = 1000.0;
constexpr float BEHIND_MARGIN = 12.f; // metres: a model this far behind the eye's plane still reaches into the view
// Metres from the party a model or the ground casts the shadows from (plan realistic-shadows): past the sun's last
// cascade (SunShadow::SPLITS) and its reach.
constexpr float CAST_RANGE = 160.f;
constexpr float MAP_LIGHT_SHADOW = 1.f; // how dark the shadows from an indoor map's own lights are (LightDef::shadow)
constexpr float MOUSE_DEG_PER_PIXEL = 0.15f;
constexpr float EYE_CATCH_UP = 3.f; // metres a second: the eye after a step up
constexpr float SOFT_LANDING = 0.4f; // a fall this high sounds as a landing
constexpr float MAX_MOVER_SECONDS = 0.1f; // a long frame moves the doors and lifts no farther (as the party)
constexpr float VIEW_FOV_DEG = 70.f; // the view's height
constexpr float DOWN_FADE_SECONDS = 2.f; // the whole party down: the view fades out this long (plan monster-combat)
constexpr const char* FIRST_VILLAGE = "pagirys"; // where the party wakes: the map's start

// The party (its body, src/world/movement.h) and where it looks.
struct Camera {
	Body body;
	float yawDeg = 0.f; // 0: looking north (-z), anticlockwise from above
	float pitchDeg = 0.f;
	float eyeLag = 0.f; // below 0 after a step up: the eye follows the feet smoothly
	bool freeLook = false; // the mouse turns the view; otherwise it is a pointer

	[[nodiscard]] float eye() const { return body.eye() + eyeLag; }
};

// A model file with one texture, loaded once and drawn wherever it stands.
struct Shared {
	std::unique_ptr<AnimatedModel> model;
	Texture texture;
};

// One placed model or monster: which one, where, its own animation playback.
struct Standing {
	Shared* shared = nullptr;
	float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	float scale = 1.f; // a monster's size (its model is unit size); a decor model is in metres
	AnimPlayback playback{};
};

// The fire of each flame kind (its light: render/flame_light.h).
const FireStyle& fireOf(FlameKind kind) {
	return kind == FlameKind::Brazier ? Fire::BRAZIER : kind == FlameKind::Lamp ? Fire::OIL_LAMP : Fire::TORCH;
}

// Loads media/models/<dir>/<model>.md3 with media/textures/<dir>/<texture>.png once per pair. Null, with the error
// added, without the model file.
Shared* loadShared(
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	const std::string& dir,
	const std::string& model,
	const std::string& texture,
	std::vector<std::string>& errors
) {
	const std::string key = dir + "/" + model + "/" + texture;
	if (auto it = cache.find(key); it != cache.end())
		return it->second.get();
	const std::string path = MEDIA_DIR "models/" + dir + "/" + model + ".md3";
	auto shared = std::make_unique<Shared>();
	shared->model = std::make_unique<AnimatedModel>();
	if (!std::filesystem::exists(path) || shared->model->Load(path.c_str()) == 0) {
		errors.push_back("no model " + path);
		cache[key] = nullptr;
		return nullptr;
	}
	shared->texture.LoadPNG((MEDIA_DIR "textures/" + dir + "/" + texture + ".png").c_str());
	shared->model->BindTexture(shared->texture.ID());
	if (dir == "monsters")
		shared->model->Centrify();
	shared->model->Compile();
	cache[key] = std::move(shared);
	return cache[key].get();
}

// The map --map loaded, with its drawn ground (null until the GL context is up).
struct Outdoors {
	Region region;
	std::unique_ptr<TerrainView> view;
	std::unique_ptr<OutdoorGround> ground; // over region: made once the world stands where it stays
	std::vector<Obstacle> obstacles; // the boxes of its decor (plan object-collision)
	std::vector<Obstacle> withMonsters; // and its living monsters' this frame (plan monster-combat): the party's
};
struct Indoors {
	IndoorMap map;
	std::unique_ptr<IndoorView> view;
	std::unique_ptr<IndoorGround> ground;
	std::vector<Obstacle> obstacles;
	std::unique_ptr<MapMovers> movers; // its doors and lifts (plan map-movers), moving map's sectors
};
using World = std::variant<Outdoors, Indoors>;

// What a placed thing blocks (plan object-collision): its row's box, else the box round its model's frame 0 at its
// scale; none for a row with `box none`. The monsters' are the fight's (fight.h).
void addObstacle(std::vector<Obstacle>& obstacles, const BoxColumn& column, const Standing& s) {
	if (!column.solid)
		return;
	for (const CollisionBox& box : column.boxes)
		obstacles.push_back({box, s.x, s.y, s.z, s.yawDeg, true, true});
	if (column.boxes.empty()) {
		const AnimatedModel& model = *s.shared->model;
		const XZBox foot = model.Footprint(0);
		const CollisionBox box =
			boxOfExtents(foot.minX, foot.maxX, foot.minZ, foot.maxZ, model.YRange(0).second, s.scale);
		obstacles.push_back({box, s.x, s.y, s.z, s.yawDeg, true, true});
	}
}

// The region's decor on its ground, as their table rows draw them (plan data-tables); its monsters are the fight's
// (plan monster-combat, fight.h).
std::vector<Standing> placeOutdoors(
	Outdoors& outdoors,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<Flame>& flames,
	std::vector<std::string>& errors,
	LoadingScreen* loading
) {
	const Region& region = outdoors.region;
	std::vector<Standing> all;
	for (const PlacedDecor& d : region.text.decor) {
		const DecorRow& row = *tables.decorRow(d.id); // loadRegion checked the id
		const float y = region.heightAt(d.x, d.z);
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors)) {
			all.push_back({s, d.x, y, d.z, d.yawDeg});
			addObstacle(outdoors.obstacles, row.box, all.back());
		}
		if (const std::optional<Flame> f = flameOf(row, d.x, y, d.z, d.yawDeg, d.line))
			flames.push_back(*f);
		if (loading != nullptr)
			loading->step();
	}
	return all;
}

// The indoor map's decor where its lines put them, and their flames (plan map-indoor).
std::vector<Standing> placeIndoors(
	Indoors& indoors,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<Flame>& flames,
	std::vector<std::string>& errors,
	LoadingScreen* loading
) {
	const IndoorMap& map = indoors.map;
	std::vector<Standing> all;
	for (const IndoorDecor& d : map.decor) {
		const DecorRow& row = *tables.decorRow(d.id); // loadIndoor checked the id
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors)) {
			all.push_back({s, d.x, d.y, d.z, d.yawDeg});
			addObstacle(indoors.obstacles, row.box, all.back());
		}
		if (const std::optional<Flame> f = flameOf(row, d.x, d.y, d.z, d.yawDeg, d.line))
			flames.push_back(*f);
		if (loading != nullptr)
			loading->step();
	}
	return all;
}

// The flames' lights, a little above and in front of each.
void addFlameLights(const std::vector<Flame>& flames) {
	for (const Flame& f : flames)
		Lighting::add(f.x, f.y + FLAME_LIGHT_LIFT, f.z, lightOf(f.kind), f.seed);
}

// The day's light (plan outdoor-lighting): the sun, the sky's ambient, the haze into the horizon; the flames' lights.
// Lighting::commit is the caller's, after the shadows' casters.
void lightOutdoors(const Daylight& day, const std::vector<Flame>& flames) {
	Lighting::Atmosphere air;
	for (size_t i = 0; i < 3; i++) {
		air.ambient[i] = day.ambient[i];
		air.fog[i] = day.horizon[i];
		air.sunDir[i] = day.sunDir[i];
		air.sun[i] = day.sun[i];
	}
	air.fogDensity = day.fogDensity;
	air.fogStart = day.fogStart;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	addFlameLights(flames);
}

// The map's ambient, its lights and its flames', the nearest to the eye first (Lighting keeps MAX_LIGHTS of them).
// Lighting::commit is the caller's, after the shadows' casters.
void lightIndoors(const IndoorMap& map, const std::vector<Flame>& flames, const Body& body, float eye) {
	Lighting::Atmosphere air;
	air.ambient[0] = air.ambient[1] = air.ambient[2] = map.ambient;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	struct Source {
		float x, y, z;
		Lighting::LightDef def;
		std::uint32_t seed;
	};
	std::vector<Source> near;
	near.reserve(map.lights.size() + flames.size());
	for (const IndoorLight& l : map.lights)
		near.push_back(
			{l.x, l.y, l.z, {l.r, l.g, l.b, l.radius, l.flicker, MAP_LIGHT_SHADOW}, static_cast<std::uint32_t>(l.line)}
		);
	for (const Flame& f : flames)
		near.push_back({f.x, f.y + FLAME_LIGHT_LIFT, f.z, lightOf(f.kind), f.seed});
	auto distance2 = [&](const Source& l) {
		const float dx = l.x - body.x, dy = l.y - eye, dz = l.z - body.z;
		return dx * dx + dy * dy + dz * dz;
	};
	std::ranges::sort(near, {}, distance2);
	for (const Source& l : near)
		Lighting::add(l.x, l.y, l.z, l.def, l.seed);
}

// The shadows' casters (plan realistic-shadows): the models and the monsters within CAST_RANGE of the party, behind
// it too (a low sun throws their shadows ahead), and outdoors the ground; recorded, not drawn.
void CaptureCasters(
	const std::vector<Standing>& standing,
	const Fight& fight,
	const Villagers& villagers,
	const TerrainView* ground,
	const Body& body
) {
	ShadowMaps::beginCapture();
	for (const Standing& s : standing) {
		if (std::hypot(s.x - body.x, s.z - body.z) > CAST_RANGE)
			continue;
		gMv.push();
		gMv.translate(s.x, s.y, s.z);
		gMv.rotate(s.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(s.scale, s.scale, s.scale);
		s.shared->model->Show(s.playback);
		gMv.pop();
	}
	fight.castShadows(body.x, body.z, CAST_RANGE);
	villagers.castShadows(body.x, body.z, CAST_RANGE);
	if (ground != nullptr)
		ground->castShadows(body.x, body.z, CAST_RANGE);
	ShadowMaps::endCapture();
}

void DrawScene(
	World& world,
	const Camera& cam,
	std::vector<Standing>& standing,
	const std::vector<Flame>& flames,
	Fight& fight,
	Villagers& villagers,
	const Daylight& day,
	int width,
	int height
) {
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gProj.load(
		Mat4::perspective(
			static_cast<double>(VIEW_FOV_DEG),
			static_cast<double>(width) / static_cast<double>(height),
			Z_NEAR,
			Z_FAR
		)
	);
	gMv.loadIdentity();
	gMv.rotate(-cam.pitchDeg, 1.f, 0.f, 0.f);
	gMv.rotate(-cam.yawDeg, 0.f, 1.f, 0.f);
	const float eye = cam.eye();
	gMv.translate(-cam.body.x, -eye, -cam.body.z);

	auto* outdoors = std::get_if<Outdoors>(&world);
	if (auto* indoors = std::get_if<Indoors>(&world)) {
		lightIndoors(indoors->map, flames, cam.body, eye);
		CaptureCasters(standing, fight, villagers, nullptr, cam.body);
		Lighting::commit();
		indoors->view->draw();
	} else if (outdoors != nullptr) {
		Sky::draw(day, cam.body.x, eye, cam.body.z);
		lightOutdoors(day, flames);
		CaptureCasters(standing, fight, villagers, outdoors->view.get(), cam.body);
		Lighting::commit();
		outdoors->view->draw();
	}
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	// Behind the eye's plane by more than the largest model's reach: not drawn (plan village-map: the forest's many
	// trees). Animations still advance.
	const float yaw = cam.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	for (Standing& s : standing) {
		if ((s.x - cam.body.x) * aheadX + (s.z - cam.body.z) * aheadZ < -BEHIND_MARGIN) {
			s.shared->model->Advance(s.playback);
			continue;
		}
		gMv.push();
		gMv.translate(s.x, s.y, s.z);
		gMv.rotate(s.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(s.scale, s.scale, s.scale);
		s.shared->model->Advance(s.playback);
		s.shared->model->Show(s.playback);
		gMv.pop();
	}
	fight.draw(cam.body.x, cam.body.z, aheadX, aheadZ);
	villagers.draw(cam.body.x, cam.body.z, aheadX, aheadZ);
	if (outdoors != nullptr)
		outdoors->view->drawWater();
	for (const Flame& f : flames) // after everything opaque: the sprites do not write depth
		Fire::draw(fireOf(f.kind), f.x, f.y, f.z, f.seed);
	Lighting::end();
}

// The ray from the eye through the view's point (ndcX, ndcY), each -1 to 1 (plan monster-combat: a click on a monster).
ViewRay RayThrough(const Camera& cam, float ndcX, float ndcY, float aspect) {
	const float half = std::tan(VIEW_FOV_DEG / 2.f * std::numbers::pi_v<float> / 180.f);
	const float cx = ndcX * half * aspect, cy = ndcY * half, cz = -1.f;
	const float p = cam.pitchDeg * std::numbers::pi_v<float> / 180.f;
	const float y = cam.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float py = cy * std::cos(p) - cz * std::sin(p), pz = cy * std::sin(p) + cz * std::cos(p); // the pitch
	const float dx = cx * std::cos(y) + pz * std::sin(y), dz = -cx * std::sin(y) + pz * std::cos(y); // the yaw
	const float len = std::sqrt(dx * dx + py * py + dz * dz);
	return {cam.body.x, cam.eye(), cam.body.z, dx / len, py / len, dz / len};
}

// The sounds of the party's movement; none load with --no-sound (or a shot).
struct MoveSounds {
	// steps[kind][foot]: media/sounds/steps/<kind>_<1|2>.wav (tools/audio/footsteps.py), by SurfaceKind, the last
	// the wading step.
	std::array<std::array<Sound, 2>, SURFACE_KINDS + 1> steps;
	Sound jump, landSoft, landHard;
	int foot = 0; // the left and the right in turn
};

// The step file of a surface kind: lakebed is under water (dry, it sounds as dirt).
const char* stepFile(size_t kind) {
	if (kind == SURFACE_KINDS)
		return "water";
	return static_cast<SurfaceKind>(kind) == SurfaceKind::Lakebed ? "dirt" : SURFACE_NAMES[kind];
}

void LoadMoveSounds(MoveSounds& sounds) {
	for (size_t k = 0; k < sounds.steps.size(); k++)
		for (size_t foot = 0; foot < 2; foot++)
			sounds.steps[k][foot].Load(
				(MEDIA_DIR "sounds/steps/" + std::string(stepFile(k)) + "_" + std::to_string(foot + 1) + ".wav").c_str()
			);
	sounds.jump.Load(MEDIA_DIR "sounds/characters/archeologist_jump.wav");
	sounds.landSoft.Load(MEDIA_DIR "sounds/characters/archeologist_land_soft.wav");
	sounds.landHard.Load(MEDIA_DIR "sounds/characters/archeologist_land_hard.wav");
}

// The keys held as the body's move; the turn and look keys turn the camera.
// A D strafe in both camera modes, X jumps (plan key-rebind); Q (attack) and E do nothing yet.
MoveInput ReadKeys(Camera& cam, const bool* keys, float seconds) {
	const float turn = BodyTuning::TURN_SPEED * seconds;
	MoveInput in;
	auto held = [&](SDL_Scancode a, SDL_Scancode b = SDL_SCANCODE_UNKNOWN) {
		return keys[a] || (b != SDL_SCANCODE_UNKNOWN && keys[b]);
	};
	if (held(SDL_SCANCODE_LEFT))
		cam.yawDeg += turn;
	if (held(SDL_SCANCODE_RIGHT))
		cam.yawDeg -= turn;
	in.strafe = (held(SDL_SCANCODE_D) ? 1.f : 0.f) - (held(SDL_SCANCODE_A) ? 1.f : 0.f);
	const float look = BodyTuning::LOOK_SPEED * seconds;
	if (held(SDL_SCANCODE_PAGEUP))
		cam.pitchDeg += look;
	if (held(SDL_SCANCODE_PAGEDOWN))
		cam.pitchDeg -= look;
	if (held(SDL_SCANCODE_END))
		cam.pitchDeg = 0.f;
	cam.pitchDeg = std::clamp(cam.pitchDeg, -BodyTuning::MAX_PITCH_DEG, BodyTuning::MAX_PITCH_DEG);
	in.forward = (held(SDL_SCANCODE_W, SDL_SCANCODE_UP) ? 1.f : 0.f) -
				 (held(SDL_SCANCODE_S, SDL_SCANCODE_DOWN) ? 1.f : 0.f);
	in.yawDeg = cam.yawDeg;
	in.run = held(SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT);
	in.jump = held(SDL_SCANCODE_X);
	return in;
}

// One update of the party: the keys, the body's move, the eye after a step, the sounds.
void Move(const World& world, const Tables& tables, Camera& cam, MoveSounds& sounds, const bool* keys, float seconds) {
	const MoveInput in = ReadKeys(cam, keys, seconds);
	const float feet = cam.body.feet;
	const bool wasGrounded = cam.body.grounded;
	const auto* indoors = std::get_if<Indoors>(&world);
	const auto* outdoors = std::get_if<Outdoors>(&world);
	const Ground& base = indoors != nullptr ? static_cast<const Ground&>(*indoors->ground) : *outdoors->ground;
	const ObstacleGround ground(base, indoors != nullptr ? indoors->obstacles : outdoors->withMonsters);
	const MoveEvents events = moveBody(ground, cam.body, in, seconds);
	if (wasGrounded && cam.body.grounded && cam.body.feet > feet)
		cam.eyeLag = std::max(cam.eyeLag - (cam.body.feet - feet), -BodyTuning::STEP);
	cam.eyeLag = std::min(0.f, cam.eyeLag + EYE_CATCH_UP * seconds);

	if (events.jumped)
		sounds.jump.Play(0.6f);
	if (events.landed && *events.landed >= BodyTuning::FALL_DAMAGE_FROM) {
		sounds.landHard.Play();
		ui::message(std::format("The party fell {:.0f} m", *events.landed));
		LOG_INFO("move", std::format("The party fell {:.1f} m (fall damage: plan party-stats)", *events.landed));
	} else if (events.landed && *events.landed >= SOFT_LANDING)
		sounds.landSoft.Play(0.6f);
	if (events.footsteps > 0) {
		const Tread tread = indoors != nullptr ? treadIndoors(indoors->map, tables, cam.body)
											   : treadOutdoors(outdoors->region, cam.body);
		const size_t kind = tread.water ? SURFACE_KINDS : static_cast<size_t>(tread.surface);
		sounds.steps[kind][static_cast<size_t>(sounds.foot)].Play(0.7f);
		sounds.foot = 1 - sounds.foot;
	}
}

bool WriteShot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	stbi_flip_vertically_on_write(1);
	return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

// The command line; false (with the error printed) on a bad one.
struct Options {
	std::string map = CONTENT_DIR "maps/pagirys";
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
	int character = -1; // --character: the screen open at the start, 0 to 3
	struct SkillGift {
		int member = 0;
		Skill skill = Skill::None;
		Rank rank = Rank::Normal;
	};
	std::vector<SkillGift> skills; // --skill
	struct MemberValue {
		int member = 0, value = 0;
	};
	std::vector<MemberValue> hurts, conditions, points; // --hurt (health), --condition (a Condition), --points
	bool use = false;
	std::vector<std::string> without; // --without: items taken from the party at the start
	int shotFrames = 3;
	int width = 1280, height = 720;
	std::string script; // a scenario script (plan scenario-runner): run, or with --play its setup only
	bool play = false;
	std::optional<int> startMinute; // --time, a script's `time` (plan time-of-day)
	std::optional<Date> startDate; // a script's `date` (plan calendar)
};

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

// --skill N SKILL RANK.
bool parseSkillGift(const char* member, const char* skill, const char* rank, Options& o) {
	const std::optional<int> m = parseMember(member);
	const auto* s = std::ranges::find(SKILL_NAMES, std::string_view(skill));
	const auto* r = std::ranges::find(RANK_NAMES, std::string_view(rank));
	if (!m || s == SKILL_NAMES.begin() || s == SKILL_NAMES.end() || r == RANK_NAMES.end()) {
		std::println(
			stderr,
			"Invalid --skill: give N (1 to {}) SKILL (skills.tsv's id) RANK (normal ... grandmaster)",
			PARTY_SIZE
		);
		return false;
	}
	o.skills.push_back({*m, static_cast<Skill>(s - SKILL_NAMES.begin()), static_cast<Rank>(r - RANK_NAMES.begin())});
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

bool ParseOptions(int argc, char* argv[], Options& o) {
	for (int i = 1; i < argc; i++) {
		const std::string option = argv[i];
		if (option == "--no-sound") {
			o.sound = false;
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
		if (option == "--create" || option == "--quick") {
			(option == "--create" ? o.create : o.quick) = true;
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
			o.map = Paths::fromLaunchDir(value);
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
		} else if (option == "--frames")
			o.shotFrames = std::max(1, std::atoi(value));
		else if (option == "--size") {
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
	if (s.startDate) {
		const Date date{(*s.startDate)[0], (*s.startDate)[1], (*s.startDate)[2]};
		if (!validDate(date)) {
			std::println(stderr, "{}: date: no day {} in month {}", o.script, date.day, date.month);
			return false;
		}
		o.startDate = date;
	}
	if (s.size) {
		o.width = s.size->first;
		o.height = s.size->second;
	}
	o.create = s.create.value_or(o.create);
	o.quick = !o.create;
	o.sound = o.sound && o.play;
	for (const auto& [member, skill, rank] : s.skills)
		if (!parseSkillGift(member.c_str(), skill.c_str(), rank.c_str(), o))
			return false;
	for (const auto& [member, condition] : s.conditions)
		if (!parseMemberValue("--condition", member.c_str(), condition.c_str(), o))
			return false;
	for (const auto& [member, points] : s.points)
		o.points.push_back({member, points});
	return true;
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

// Where the party starts outdoors: --at and --yaw, else the region's start line, else its middle; on the ground (in
// deep water too: it walks out).
Camera StartOutdoors(const Outdoors& outdoors, const Options& o) {
	const Region& region = outdoors.region;
	Camera cam;
	const std::optional<RegionStart>& start = region.text.start;
	float x = o.atX.value_or(start ? start->x : region.sizeX() / 2.f);
	float z = o.atZ.value_or(start ? start->z : region.sizeZ() / 2.f);
	outdoors.ground->pushOut(x, z, 0.f, 0.f);
	cam.body.x = x;
	cam.body.z = z;
	cam.body.feet = region.heightAt(x, z);
	cam.yawDeg = o.yawDeg.value_or(start ? start->yawDeg : 0.f);
	return cam;
}

// Indoors: --at on the highest floor there, else the entrance (--entrance or the first) on the floor under it. None
// (with the error printed) for an unknown entrance or a point in no sector.
std::optional<Camera> StartIndoors(const Indoors& indoors, const Options& o) {
	const IndoorMap& map = indoors.map;
	const Entrance* entrance = o.entrance.empty() ? &map.entrances.front() : map.entrance(o.entrance);
	if (entrance == nullptr) {
		std::println(stderr, "No entrance '{}' in {}", o.entrance, o.map);
		return std::nullopt;
	}
	const float x = o.atX.value_or(entrance->x), z = o.atZ.value_or(entrance->z);
	float feet = entrance->y;
	if (o.atX) { // the highest floor there (a huge `feet` would leave no headroom over any)
		feet = std::numeric_limits<float>::lowest();
		for (const Sector& s : map.sectors)
			if (s.contains(x, z))
				feet = std::max(feet, s.floorAt(x, z));
	}
	const std::optional<Body> body = placeBody(*indoors.ground, x, z, feet);
	if (!body) {
		std::println(stderr, "--at {} {}: no floor with room for the party there", x, z);
		return std::nullopt;
	}
	Camera cam;
	cam.body = *body;
	cam.yawDeg = o.yawDeg.value_or(entrance->yawDeg);
	return cam;
}

// Loads the map in `dir`: an indoor map or a region, with its ground (made where the world stays: it holds the map by
// reference). Null, with the errors, on any.
std::unique_ptr<World> LoadWorld(const Tables& tables, const std::string& dir, std::vector<std::string>& errors) {
	if (std::filesystem::exists(dir + "/indoor.map")) {
		std::optional<IndoorMap> map = loadIndoor(dir, tables, errors);
		if (!map)
			return nullptr;
		auto world = std::make_unique<World>(Indoors{std::move(*map), nullptr, nullptr});
		auto* indoors = std::get_if<Indoors>(world.get());
		indoors->ground = std::make_unique<IndoorGround>(indoors->map);
		indoors->movers = std::make_unique<MapMovers>(indoors->map);
		return world;
	}
	std::optional<Region> region = loadRegion(dir, tables, errors);
	if (!region)
		return nullptr;
	auto world = std::make_unique<World>(Outdoors{std::move(*region), nullptr, nullptr});
	auto* outdoors = std::get_if<Outdoors>(world.get());
	outdoors->ground = std::make_unique<OutdoorGround>(outdoors->region);
	return world;
}

// What shows of a world (with the GL context): its views, its placed models and flames, the minimap's dots.
struct Scene {
	std::vector<Standing> standing;
	std::vector<Flame> flames;
	MinimapView minimap;
	std::vector<DoorSpot> doors; // where its doors are used (plan map-links)
};

// The steps ShowWorld reports to the loading screen (plan loading-screen): its view, then each placed decor.
int ShowWorldSteps(const World& world) {
	if (const auto* indoors = std::get_if<Indoors>(&world))
		return 1 + static_cast<int>(indoors->map.decor.size());
	const auto* outdoors = std::get_if<Outdoors>(&world);
	return outdoors != nullptr ? 1 + static_cast<int>(outdoors->region.text.decor.size()) : 0;
}

// `loading` (plan loading-screen, may be null) steps once per ShowWorldSteps.
Scene ShowWorld(
	World& world,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors,
	LoadingScreen* loading
) {
	Scene scene;
	if (auto* indoors = std::get_if<Indoors>(&world)) {
		{
			const LoadPhase phase("build the view");
			indoors->view = std::make_unique<IndoorView>();
			indoors->view->build(indoors->map, tables);
		}
		if (loading != nullptr)
			loading->step();
		{
			const LoadPhase phase("place decor");
			scene.standing = placeIndoors(*indoors, tables, models, scene.flames, errors, loading);
		}
		for (const IndoorDecor& d : indoors->map.decor)
			scene.minimap.decor.push_back({d.x, d.z});
		scene.doors = doorSpots(indoors->map);
	} else if (auto* outdoors = std::get_if<Outdoors>(&world)) {
		{
			const LoadPhase phase("build the view");
			outdoors->view = std::make_unique<TerrainView>();
			outdoors->view->build(outdoors->region);
		}
		if (loading != nullptr)
			loading->step();
		{
			const LoadPhase phase("place decor");
			scene.standing = placeOutdoors(*outdoors, tables, models, scene.flames, errors, loading);
		}
		for (const PlacedDecor& d : outdoors->region.text.decor)
			scene.minimap.decor.push_back({d.x, d.z});
		scene.doors = doorSpots(outdoors->region);
	}
	return scene;
}

// The door in reach used (plan map-links): its building's screen opens, or the trip to its map comes back.
std::optional<Trip>
UseDoor(const World& world, const Scene& scene, const Camera& cam, const std::string& mapDir, LinkScreens& screens) {
	const int i = doorInReach(scene.doors, cam.body, cam.yawDeg);
	if (i < 0)
		return std::nullopt;
	const auto at = static_cast<size_t>(i);
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		const IndoorDoor& door = indoors->map.doors[at];
		if (!door.screen.empty())
			screens.openBuilding(door.screen);
		return tripThrough(door, mapName(mapDir));
	}
	const auto* outdoors = std::get_if<Outdoors>(&world);
	if (outdoors == nullptr)
		return std::nullopt;
	const RegionDoor& door = outdoors->region.text.doors[at];
	if (!door.screen.empty())
		screens.openBuilding(door.screen);
	return tripThrough(door);
}

// The use key where no door to a map or building is in reach (plan map-movers): a switch or a mover, the locked one's
// message.
void UseMover(Indoors& indoors, const Tables& tables, const Party& party, const Camera& cam) {
	const Triggered t = indoors.movers->use(cam.body, cam.yawDeg, [&](std::string_view item) {
		return carries(party, item);
	});
	const ItemRow* key = t.key.empty() ? nullptr : tables.item(t.key);
	if (key == nullptr)
		return;
	if (t.result == Triggered::Result::Locked)
		ui::message(std::format("Locked: it takes the {}", key->name));
	else if (t.result == Triggered::Result::Moved && t.opening)
		ui::message(std::format("The {} opens it", key->name));
}

// What a door in reach says on the message line.
std::string DoorHint(const World& world, int door) {
	const auto at = static_cast<size_t>(door);
	std::string screen, map;
	bool exit = false;
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		const IndoorDoor& d = indoors->map.doors[at];
		screen = d.screen;
		map = d.map;
		exit = d.exit;
	} else if (const auto* outdoors = std::get_if<Outdoors>(&world)) {
		const RegionDoor& d = outdoors->region.text.doors[at];
		screen = d.screen;
		map = d.map;
	}
	return std::format("{}: Space to {}", displayName(screen.empty() ? map : screen), exit ? "go out" : "enter");
}

// The trip taken (plan map-links): its map loaded beside `mapDir` and shown, the party at its arrival on the walkable
// ground nearest it. False, with the errors, when the map does not load or has no such arrival: the party stays.
bool TakeTrip(
	const GlWindow& window,
	bool& quit,
	const Trip& trip,
	const Tables& tables,
	std::string& mapDir,
	std::unique_ptr<World>& world,
	Scene& scene,
	Camera& cam,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	const std::string dir = siblingMap(mapDir, trip.map);
	// The loading screen (plan loading-screen) from the trip's start; a quit request ends the game after it.
	LoadingScreen loading(window, displayName(trip.map), 0);
	loading.draw();
	const LoadPhase tripTotal("trip total");
	std::unique_ptr<World> next;
	{
		const LoadPhase phase("LoadWorld");
		next = LoadWorld(tables, dir, errors);
	}
	if (!next)
		return false;
	loading.setTotal(ShowWorldSteps(*next));
	Scene shown = ShowWorld(*next, tables, models, errors, &loading);
	quit = loading.quit();
	std::string error;
	std::optional<ArrivalSpot> spot;
	std::optional<Body> body;
	if (auto* indoors = std::get_if<Indoors>(next.get())) {
		spot = arrivalIn(indoors->map, trip, error);
		const ObstacleGround ground(*indoors->ground, indoors->obstacles);
		if (spot)
			body = standNear(ground, nullptr, spot->x, spot->z, spot->feet);
	} else if (auto* outdoors = std::get_if<Outdoors>(next.get())) {
		spot = arrivalIn(outdoors->region, trip, error);
		const ObstacleGround ground(*outdoors->ground, outdoors->obstacles);
		if (spot)
			body = standNear(ground, &outdoors->region, spot->x, spot->z, spot->feet);
	}
	if (spot && !body)
		error = std::format("{}: no walkable ground near {:.1f} {:.1f}", dir, spot->x, spot->z);
	if (!spot || !body || !errors.empty()) {
		if (!error.empty())
			errors.push_back(error);
		return false;
	}
	scene = std::move(shown);
	world = std::move(next);
	mapDir = dir;
	cam.body = *body;
	cam.yawDeg = spot->yawDeg;
	cam.eyeLag = 0.f;
	return true;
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
	Party party = defaultParty(*partyTables);
	// Its starting items (each row's stay with its place), the --skill gifts, the --without items taken and the
	// --condition ones (plan portraits).
	auto fitOut = [&] {
		giveStartingItems(tables, *partyTables, TABLES_DIR, MEDIA_DIR, party, errors);
		for (const Options::SkillGift& g : o.skills)
			giveSkill(*partyTables, party.members[static_cast<size_t>(g.member)], g.skill, g.rank);
		Scenario::giveItems(tables, party, errors);
		Scenario::grantAwards(*partyTables, party, errors);
		for (const std::string& item : o.without)
			takeAway(party, item);
		for (const Options::MemberValue& c : o.conditions)
			party.members[static_cast<size_t>(c.member)].conditions.set(static_cast<size_t>(c.value));
		for (const Options::MemberValue& p : o.points)
			party.members[static_cast<size_t>(p.member)].skillPoints = p.value;
	};
	fitOut();
	if (!errors.empty())
		return printErrors(errors);
	HurtFaces hurtFaces; // when each member last lost health: the portraits' hurt face (plan portraits)
	if (o.partyDump) {
		std::print("{}", partyDump(*partyTables, party));
		return 0;
	}
	std::unique_ptr<World> world;
	{
		const LoadPhase phase("LoadWorld");
		world = LoadWorld(tables, o.map, errors);
	}
	if (!world)
		return printErrors(errors);
	std::string mapDir = o.map; // where the party is (plan map-links: a trip changes it)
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
		party = std::move(*made);
		fitOut();
	}
	int selected = keepSelection(*partyTables, party, 0); // the one who acts (plan party-ui)
	if (o.character >= 0)
		selected = selectMember(*partyTables, party, selected, o.character);
	Logger::info("party", partyDump(*partyTables, party));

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
	auto fight = std::make_unique<Fight>(o.sound, Scenario::running() ? 1U : SDL_GetTicksNS());
	auto villagers = std::make_unique<Villagers>(); // plan village-walkers
	auto enterFight = [&] {
		static const std::vector<Obstacle> NO_DECOR;
		fight->enter(
			outdoors != nullptr ? &outdoors->region : nullptr,
			tables,
			outdoors != nullptr ? outdoors->obstacles : NO_DECOR,
			mapName(mapDir),
			errors
		);
		villagers->enter(
			outdoors != nullptr ? &outdoors->region : nullptr,
			tables,
			outdoors != nullptr ? outdoors->obstacles : NO_DECOR,
			errors
		);
		if (fight->provoked()) // plan village-walkers: attacked once, the villagers stay monsters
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
	float downFor = -1.f; // seconds since the whole party went down (plan monster-combat): the fade; -1 up
	bool waking = false; // the trip to the village after it
	Camera cam = *start;
	cam.pitchDeg = o.pitchDeg;
	auto screensPhase = std::make_unique<LoadPhase>("HUD and screens");
	auto hud = std::make_unique<PartyHud>(); // its textures go before the GL context
	auto restScreen = std::make_unique<RestScreen>(); // plan calendar: its fonts too
	auto characterView = std::make_unique<CharacterView>();
	auto links = std::make_unique<LinkScreens>(); // its fonts too
	links->setPeople(&tables, &talk);
	links->setParty(&party, &*partyTables); // a teacher's lessons (plan knowledge)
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
			putBack(party, *held);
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
		const int was = selected;
		selected = selectMember(*partyTables, party, selected, wanted);
		if (selected == was && wanted != was && wanted >= 0 && wanted < PARTY_SIZE) {
			const Character& c = party.members[static_cast<size_t>(wanted)];
			const Condition worst = worstCondition(*partyTables, c.conditions);
			ui::message(std::format("{} is {}", c.name, partyTables->condition(worst).name));
		}
	};
	auto fightParty = [&] { return FightParty{&tables, &*partyTables, &party, &cam.body, cam.yawDeg}; };
	// The use key (plan map-links, map-movers, monster-combat): a corpse in reach, the door in reach, else a switch or
	// a mover.
	auto partySpot = [&] { return PartySpot{cam.body.x, cam.body.feet, cam.body.z, cam.eye()}; };
	auto talkTo = [&](int walker) { links->openTalk(villagers->talkTo(walker, partySpot())); }; // plan village-walkers
	auto use = [&] {
		if (const int corpse = fight->corpseInReach(fightParty()); corpse >= 0)
			fight->loot(fightParty(), corpse); // plan monster-combat: a corpse's gold
		else if (const int walker = villagers->inReach(partySpot(), cam.yawDeg); walker >= 0)
			talkTo(walker);
		else if (doorInReach(scene.doors, cam.body, cam.yawDeg) >= 0)
			trip = UseDoor(*world, scene, cam, mapDir, *links);
		else if (indoors != nullptr)
			UseMover(*indoors, tables, party, cam);
	};
	// A click on the view (plan monster-combat): a monster under it attacked, a corpse looted, else the use key's.
	auto clickView = [&](float mx, float my) {
		int ww = 1, wh = 1;
		SDL_GetWindowSize(window.window, &ww, &wh);
		const float aspect = static_cast<float>(ww) / static_cast<float>(std::max(wh, 1));
		const ViewRay ray = RayThrough(
			cam,
			2.f * mx / static_cast<float>(std::max(ww, 1)) - 1.f,
			1.f - 2.f * my / static_cast<float>(std::max(wh, 1)),
			aspect
		);
		const int i = fight->pick(ray);
		if (const int walker = villagers->pick(ray); walker >= 0 && i < 0) {
			const Walker& w = villagers->walker(walker);
			if (std::hypot(w.x - cam.body.x, w.z - cam.body.z) <=
				WalkerTuning::TALK_REACH + WalkerTuning::RADIUS + BodyTuning::RADIUS)
				talkTo(walker);
			else
				ui::message(w.row->name + " is too far to talk to");
		} else if (i >= 0 && fight->isCorpse(i))
			fight->loot(fightParty(), i);
		else if (i >= 0 && downFor < 0.f)
			fight->attack(fightParty(), selected, i, GameClock::now());
		else
			use();
	};
	int switchNear = -1; // the switch in reach last frame: its hint shows once it comes in reach
	bool running = !quitWhileLoading; // the window closed during the load: the game ends at once
	bool looking = false; // the right mouse button held, in the fixed camera mode
	bool pointerHeld = cam.freeLook; // the window holds the pointer (relative mouse mode) for free look
	int frame = 0;
	int last = GameClock::now();
	int status = 0;
	// The game's clock (plan time-of-day): a scenario run and a shot start at the fixed day's hour unless told.
	GameTime gameTime;
	gameTime.setClock(o.startMinute.value_or(!o.shotPath.empty() || Scenario::running() ? FAIR_MINUTE : START_MINUTE));
	if (o.startDate) // plan calendar: the script's date, the clock's hour kept
		gameTime.passDays(gameDayOf(*o.startDate) - 1);
	bool enemiesNear = false; // a rest refused (plan calendar): set each frame
	auto restContext = [&] { return RestContext{&party, &gameTime, &tables.months, enemiesNear}; };
	// What the scenario runner reads and drives (plan scenario-runner).
	auto scenarioView = [&] {
		const char* shown = links->open()		   ? links->shown()
							: restScreen->isOpen() ? "rest"
							: screen >= 0		   ? "character"
							: spellbook			   ? "spellbook"
												   : "game";
		Scenario::View view{
			window.window,
			&cam.body,
			&cam.yawDeg,
			&cam.pitchDeg,
			&party,
			selected,
			screen,
			spellbook,
			shown,
			mapName(mapDir),
			fight->alive(),
			fight->corpses(),
			fight->hostile()
		};
		view.walkers = villagers->count();
		view.clock = static_cast<float>(gameTime.minuteOfDay());
		view.day = gameTime.day();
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
			} else if (keyDown && !spellbook && screen < 0 && downFor < 0.f && event.key.scancode == SDL_SCANCODE_R) {
				restScreen->open(); // plan calendar
			} else if (keyDown && !spellbook && screen < 0 &&
					   (event.key.scancode == SDL_SCANCODE_SPACE || event.key.scancode == SDL_SCANCODE_F))
				use(); // F talks too (plans village-npcs, village-walkers)
			else if (keyDown && !spellbook && screen < 0 && downFor < 0.f && event.key.scancode == SDL_SCANCODE_Q) {
				// plan monster-combat; a villager nearer than any monster in view (plan village-walkers): the
				// villagers all turn monster (whatever walks outside can be killed) and it is attacked
				int target = -1;
				float distance = 0.f;
				if (const int walker = villagers->inView(partySpot(), cam.yawDeg, distance);
					walker >= 0 && distance < fight->targetDistance(fightParty()))
					target = fight->join(tables, villagers->leave(), walker);
				fight->attack(fightParty(), selected, target, GameClock::now());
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
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_H && selected >= 0) {
				// A debug key until combat (plan portraits): a hit on the selected one.
				loseHealth(party.members[static_cast<size_t>(selected)], 3);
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
								   party,
								   screen,
								   awardsScroll - static_cast<int>(event.wheel.y)
				)
								   .scroll;
			} else if (keyDown && event.key.scancode == SDL_SCANCODE_I) {
				if (screen >= 0)
					closeScreen();
				else {
					spellbook = false;
					screen = std::max(selected, 0);
				}
			} else if (!cam.freeLook && screen >= 0 && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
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
					Character& c = party.members[static_cast<size_t>(screen)];
					if (const std::optional<Skill> skill =
							skillRowAt(skillsPage(screenLayout, *partyTables, c), x, y)) {
						if (const std::string why = clickSkill(c, *skill); !why.empty())
							ui::message(why);
					} else
						held = pickUp(tables, party, screen, screenLayout, itemPictures, x, y); // the doll's
				} else if (!held)
					held = pickUp(tables, party, screen, screenLayout, itemPictures, x, y);
			} else if (screen >= 0 && held && event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
					   event.button.button == SDL_BUTTON_LEFT) {
				float bx = 0.f, by = 0.f, x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, bx, by);
				screenPoint(event.button.x, event.button.y, x, y);
				const int portrait = ui::portraitAt(barLayout(), bx, by);
				const DropTarget target =
					dropTarget(screenLayout, tables, party.members[static_cast<size_t>(screen)], *held, x, y, portrait);
				if (const std::string why = drop(tables, *partyTables, party, screen, *held, target, itemPictures);
					!why.empty())
					ui::message(why);
				held.reset();
			} else if (!cam.freeLook && !spellbook && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_LEFT) {
				float x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, x, y);
				const ui::PartyBarLayout layout = barLayout();
				ui::releaseInfo();
				if (const int slot = ui::portraitAt(layout, x, y); slot >= 0 && slot == selected)
					screen = slot; // the selected one's portrait: its screen
				else if (slot >= 0)
					select(slot);
				else if (layout.spellbook.contains(x, y))
					spellbook = true;
				else if ((layout.dial.contains(x, y) || layout.time.contains(x, y)) && downFor < 0.f)
					restScreen->open(); // the sundial (plan calendar)
				else if (y > layout.bar.y + layout.bar.h) // the view: a monster, a corpse, else use what is there
					clickView(event.button.x, event.button.y);
			} else if (cam.freeLook && !spellbook && screen < 0 && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_LEFT) {
				int ww = 1, wh = 1; // free look: under the crosshair, the view's middle
				SDL_GetWindowSize(window.window, &ww, &wh);
				clickView(static_cast<float>(ww) / 2.f, static_cast<float>(wh) / 2.f);
			} else if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_TAB &&
					   !event.key.repeat) {
				cam.freeLook = !cam.freeLook;
				looking = false;
				closeScreen(); // the free look has no pointer
				SDL_SetWindowRelativeMouseMode(window.window, cam.freeLook);
			} else if (!cam.freeLook && screen >= 0 && !held && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				// On the character's screen: a right-click on an item identifies it (plan unidentified-items), then
				// shows its info box while held (plan right-click-info).
				float x = 0.f, y = 0.f;
				screenPoint(event.button.x, event.button.y, x, y);
				if (const std::string text =
						identifyAt(tables, *partyTables, party, screen, screenLayout, itemPictures, x, y);
					!text.empty())
					ui::message(text);
				ui::holdInfo();
			} else if (!cam.freeLook && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				// The right button on a portrait or the spellbook button: its info box (plan right-click-info);
				// elsewhere it looks around.
				float x = 0.f, y = 0.f;
				barPoint(event.button.x, event.button.y, x, y);
				const ui::PartyBarLayout layout = barLayout();
				if (screen >= 0 || spellbook || ui::portraitAt(layout, x, y) >= 0 || layout.spellbook.contains(x, y) ||
					layout.dial.contains(x, y) || layout.time.contains(x, y) || layout.food.contains(x, y) ||
					layout.gold.contains(x, y))
					ui::holdInfo();
				else
					looking = SDL_SetWindowRelativeMouseMode(window.window, true);
			} else if (!cam.freeLook && event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
					   event.button.button == SDL_BUTTON_RIGHT) {
				ui::releaseInfo();
				if (looking)
					SDL_SetWindowRelativeMouseMode(window.window, false);
				looking = false;
			} else if (event.type == SDL_EVENT_MOUSE_MOTION && (looking || cam.freeLook)) {
				cam.yawDeg -= event.motion.xrel * MOUSE_DEG_PER_PIXEL;
				cam.pitchDeg = std::clamp(
					cam.pitchDeg - event.motion.yrel * MOUSE_DEG_PER_PIXEL,
					-BodyTuning::MAX_PITCH_DEG,
					BodyTuning::MAX_PITCH_DEG
				);
			}
		}
		// A building's screen or a talk box needs the pointer (plans village-npcs, village-walkers): free look lets it
		// go while one is open.
		if (const bool relative = looking || (cam.freeLook && !links->open() && !restScreen->isOpen());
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
				TakeTrip(window, quitDuringTrip, *trip, tables, mapDir, world, scene, cam, models, errors);
			if (quitDuringTrip)
				running = false;
			if (took) {
				gameTime.passDays(trip->days); // the days on the road (plan time-of-day)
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
				if (waking)
					ui::message("The party wakes in " + displayName(trip->map) + ", half its gold gone");
			} else {
				printErrors(errors);
				ui::message("The way to " + displayName(trip->map) + " is blocked (see game.log)");
				for (const std::string& e : errors)
					LOG_ERROR("links", e);
			}
			errors.clear();
			trip.reset();
			waking = false;
		}
		const int now = GameClock::now();
		const float seconds = static_cast<float>(now - last) / 1000.f;
		// A screen holds the party and the world still; the rest screen runs the clock itself (plan calendar).
		const bool still = spellbook || screen >= 0 || links->open() || restScreen->isOpen();
		if (outdoors != nullptr) { // the living monsters block the party (plan monster-combat)
			outdoors->withMonsters = outdoors->obstacles;
			fight->addObstacles(outdoors->withMonsters);
			villagers->addObstacles(outdoors->withMonsters); // plan village-walkers: they block the party too
		}
		enemiesNear = fight->enemyNear(cam.body.x, cam.body.z, SAFE_DISTANCE);
		if (restScreen->isOpen()) {
			RestContext context = restContext();
			restScreen->update(seconds, context);
		}
		if (!still && downFor < 0.f)
			Move(*world, tables, cam, *sounds, Scenario::keyboard(SDL_GetKeyboardState(nullptr)), seconds);
		if (!still) {
			gameTime.pass(seconds); // a screen holds the clock too (plan time-of-day)
			const Ground& base = indoors != nullptr ? static_cast<const Ground&>(*indoors->ground) : *outdoors->ground;
			const ObstacleGround ground(base, indoors != nullptr ? indoors->obstacles : outdoors->obstacles);
			fight->update(ground, fightParty(), seconds);
			villagers->update(ground, partySpot(), seconds);
		}
		// The whole party down (plan monster-combat): the view fades out, then it wakes at the first village.
		if (fight->partyDown() && downFor < 0.f) {
			downFor = 0.f;
			ui::message("The whole party is down");
		}
		if (downFor >= 0.f) {
			downFor += seconds;
			if (downFor >= DOWN_FADE_SECONDS) {
				wakeParty(party);
				fight->clearDown();
				downFor = -1.f;
				waking = true;
				trip = Trip{.map = FIRST_VILLAGE};
			}
		}
		last = now;
		if (indoors != nullptr) { // the doors and lifts (plan map-movers), the party on them
			const MapMovers::Update moved = indoors->movers->update(
				cam.body,
				std::min(seconds, MAX_MOVER_SECONDS),
				[&](std::string_view item) { return carries(party, item); }
			);
			if (moved.moved)
				indoors->view->rebuildMoving(indoors->map, tables);
			if (moved.stepped.result == Triggered::Result::Locked)
				if (const ItemRow* key = tables.item(moved.stepped.key))
					ui::message(std::format("Locked: it takes the {}", key->name));
			if (const int near = indoors->movers->switchInReach(cam.body, cam.yawDeg); near != switchNear) {
				switchNear = near;
				if (near >= 0)
					ui::message("A switch: Space to pull");
			}
		}
		if (outdoors != nullptr && !links->open())
			if (const std::optional<Side> side = edgeWatch.update(outdoors->region, cam.body.x, cam.body.z))
				if (const std::optional<Trip> over =
						tripOver(outdoors->region, *side, cam.body.x, cam.body.z, cam.yawDeg))
					links->askTravel(*over);
		if (const int near = doorInReach(scene.doors, cam.body, cam.yawDeg); near != doorNear) {
			doorNear = near;
			if (near >= 0)
				ui::message(DoorHint(*world, near));
		}
		hurtFaces.update(party, now);
		for (const Options::MemberValue& h : o.hurts) // --hurt: after the first frame's look, so the next sees the loss
			loseHealth(party.members[static_cast<size_t>(h.member)], h.value);
		o.hurts.clear();
		selected = keepSelection(*partyTables, party, selected);
		// The worn gear's hit_points and spell_points and attributes: the maxima follow at once (plan
		// character-stats-page).
		for (Character& c : party.members)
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
				cam,
				scene.standing,
				scene.flames,
				*fight,
				*villagers,
				dayAt(dayOfYear(gameTime.day()), gameTime.minuteOfDay(), static_cast<float>(Z_FAR)),
				w,
				h
			);
		MinimapView& minimap = scene.minimap;
		if (indoors != nullptr)
			minimap.follow(indoors->map, tables, cam.body.x, cam.body.z, cam.body.feet);
		else
			minimap.follow(outdoors->region, cam.body.x, cam.body.z);
		minimap.monsters.clear();
		fight->minimapDots(minimap.monsters);
		PartyHudFrame
			hudFrame{partyTables.operator->(), &party, selected, cam.yawDeg, cam.body.x, cam.body.z, &minimap};
		hudFrame.spellbook = spellbook;
		hudFrame.characterScreen = screen >= 0 || restScreen->isOpen(); // a screen with its own info boxes
		hudFrame.faces = &hurtFaces;
		for (int i = 0; i < PARTY_SIZE; i++) // plan monster-combat: recovering portraits grey, the acting one flashes
			hudFrame.recovering[static_cast<size_t>(i)] = fight->recovering(i);
		hudFrame.acted = fight->acted();
		hudFrame.actedAt = fight->actedAt();
		hudFrame.fade = downFor >= 0.f ? std::min(1.f, downFor / DOWN_FADE_SECONDS) : 0.f;
		hudFrame.crosshair = cam.freeLook && screen < 0 && !spellbook;
		hudFrame.time = &gameTime; // plan time-of-day
		hudFrame.months = &tables.months; // plan calendar
		hudFrame.calendar = knows(party, "calendar");
		float mx = 0.f, my = 0.f;
		SDL_GetMouseState(&mx, &my);
		if (!cam.freeLook && !looking) {
			hudFrame.pointer = true;
			barPoint(mx, my, hudFrame.pointerX, hudFrame.pointerY);
		}
		hud->draw(hudFrame, w, h, now);
		if (screen >= 0) {
			CharacterViewFrame view{&tables, &*partyTables, &party, screen, page, held ? &*held : nullptr};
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
			if (hudFrame.pointer || cam.freeLook)
				mouse = ui::Point{mx, my};
			restScreen->draw(w, h, mouse, ww, wh, restContext());
		}
		if (links->open()) {
			int ww = 1, wh = 1;
			SDL_GetWindowSize(window.window, &ww, &wh);
			std::optional<ui::Point> mouse;
			if (hudFrame.pointer || cam.freeLook) { // free look lets the pointer go while one is open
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
