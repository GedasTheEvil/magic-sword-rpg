// Magic Sword RPG: a map seen at eye level: an outdoor region (plan map-outdoor), its trees and monsters standing on
// it, or an indoor map (plan map-indoor), its rooms lit by their lights. The camera follows the ground (indoors: the
// floor under it, stepping up 0.5 m, falling down, stopped where no sector is); the party's real movement comes with
// plan first-person-movement. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/game [--map content/maps/NAME] [--at X Z] [--entrance ID] [--yaw DEG] [--pitch DEG] [--shot FILE.png]
// [--frames N]
//                 [--size WxH]
//   --map DIR        the map to show (default content/maps/test-region): a region (DIR/region.map) or an indoor map
//                    (DIR/indoor.map); its errors are printed and the game ends
// The tables (content/tables, plan data-tables) load first: on any error in them the game prints them all and ends.
//   --at X Z         where to stand, metres from the north-west corner (default: the region's `start` line, the indoor
//                    map's first entrance); indoors on the highest floor there
//   --entrance ID    indoors: stand at this entrance
//   --yaw DEG        the way to look, 0 north, 90 west (default: the start's)
//   --pitch DEG      up (above 0) or down (default 0)
//   --shot FILE.png  draws N frames (default 3), writes the last one to FILE.png and exits (headless check, see
//                    docs/testing.md)
// Keys: W A S D or arrows move and turn, Q E strafe, hold the right mouse button to look, Escape quits.

#include "gl_window.h"
#include "indoor_view.h"
#include "terrain_view.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../render/animated_model.h"
#include "../render/fire.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/textures.h"
#include "../world/indoor.h"
#include "../world/region.h"
#include "../world/tables.h"
#include "../../external/stb/stb_image_write.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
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
constexpr float EYE_HEIGHT = 1.6f; // metres (design.md, The body)
constexpr float STEP_HEIGHT = 0.5f; // the highest step up (design.md, The body)
constexpr float WALK_SPEED = 6.f; // metres a second
constexpr float TURN_SPEED = 120.f; // degrees a second
constexpr float MOUSE_DEG_PER_PIXEL = 0.15f;
constexpr float SKY[3] = {0.62f, 0.75f, 0.9f};

struct Camera {
	float x = 0.f, z = 0.f;
	float feet = 0.f; // indoors: the floor it stands on
	float yawDeg = 0.f; // 0: looking north (-z), anticlockwise from above
	float pitchDeg = 0.f;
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

// A flame a decor model carries (decor.tsv's fire), where it burns in the world.
struct Flame {
	FlameKind kind = FlameKind::None;
	float x = 0.f, y = 0.f, z = 0.f;
	std::uint32_t seed = 0;
};

// The fire and the light of each flame kind (dungeon-crawl's, in metres: Fire::METRES_PER_UNIT).
const FireStyle& fireOf(FlameKind kind) {
	return kind == FlameKind::Brazier ? Fire::BRAZIER : kind == FlameKind::Lamp ? Fire::OIL_LAMP : Fire::TORCH;
}
Lighting::LightDef lightOf(FlameKind kind) {
	const Lighting::LightDef& def = kind == FlameKind::Brazier ? Lighting::BRAZIER
									: kind == FlameKind::Lamp  ? Lighting::OIL_LAMP
															   : Lighting::TORCH;
	return {def.r, def.g, def.b, def.radius * Fire::METRES_PER_UNIT, def.flicker, 0.f};
}
constexpr float FLAME_LIGHT_LIFT = 0.25f; // the light above and in front of the flame, metres (dungeon-crawl's)

// The flame of a decor row placed at (x, y, z) turned by yawDeg; none for a row without fire.
std::optional<Flame> flameOf(const DecorRow& row, float x, float y, float z, float yawDeg, int line) {
	if (row.fire == FlameKind::None)
		return std::nullopt;
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float c = std::cos(yaw), s = std::sin(yaw);
	return Flame{
		row.fire,
		x + row.fireX * c + row.fireZ * s,
		y + row.fireY,
		z - row.fireX * s + row.fireZ * c,
		static_cast<std::uint32_t>(line) * 2654435761U
	};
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
};
struct Indoors {
	IndoorMap map;
	std::unique_ptr<IndoorView> view;
};
using World = std::variant<Outdoors, Indoors>;

// The region's decor and monsters on its ground, as their table rows draw them (plan data-tables). A group of
// monsters spreads over its radius (a sunflower spiral).
std::vector<Standing> placeOutdoors(
	const Region& region,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<Flame>& flames,
	std::vector<std::string>& errors
) {
	std::vector<Standing> all;
	for (const PlacedDecor& d : region.text.decor) {
		const DecorRow& row = *tables.decorRow(d.id); // loadRegion checked the id
		const float y = region.heightAt(d.x, d.z);
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors))
			all.push_back({s, d.x, y, d.z, d.yawDeg});
		if (const std::optional<Flame> f = flameOf(row, d.x, y, d.z, d.yawDeg, d.line))
			flames.push_back(*f);
	}
	constexpr float GOLDEN_ANGLE = 2.39996f;
	for (const PlacedMonster& m : region.text.monsters) {
		const MonsterRow& row = *tables.monster(m.id);
		Shared* s = loadShared(cache, "monsters", row.model, row.texture, errors);
		for (int i = 0; s != nullptr && i < m.count; i++) {
			const float r = m.count == 1
								? 0.f
								: m.radius * std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(m.count));
			const float a = GOLDEN_ANGLE * static_cast<float>(i);
			const float x = m.x + r * std::cos(a), z = m.z + r * std::sin(a);
			const float yaw = static_cast<float>((m.line * 97 + i * 61) % 360) + row.facingDeg;
			Standing st{s, x, region.heightAt(x, z), z, yaw, row.size};
			st.playback.frame = static_cast<float>(i * 3);
			all.push_back(st);
		}
	}
	return all;
}

// The indoor map's decor where its lines put them, and their flames (plan map-indoor).
std::vector<Standing> placeIndoors(
	const IndoorMap& map,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<Flame>& flames,
	std::vector<std::string>& errors
) {
	std::vector<Standing> all;
	for (const IndoorDecor& d : map.decor) {
		const DecorRow& row = *tables.decorRow(d.id); // loadIndoor checked the id
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors))
			all.push_back({s, d.x, d.y, d.z, d.yawDeg});
		if (const std::optional<Flame> f = flameOf(row, d.x, d.y, d.z, d.yawDeg, d.line))
			flames.push_back(*f);
	}
	return all;
}

// The eye's height: outdoors the ground's, or the water's where it is deeper (the party swims, plan
// first-person-movement); indoors the floor's it stands on.
float eyeY(const World& world, const Camera& cam) {
	const auto* outdoors = std::get_if<Outdoors>(&world);
	if (outdoors == nullptr)
		return cam.feet + EYE_HEIGHT;
	const Region& region = outdoors->region;
	return std::max(region.heightAt(cam.x, cam.z), region.text.water.value_or(std::numeric_limits<float>::lowest())) +
		   EYE_HEIGHT;
}

// Daylight until plan outdoor-lighting: a bright ambient, a far point light as the sun, haze into the sky.
// The flames' lights, a little above and in front of each.
void addFlameLights(const std::vector<Flame>& flames) {
	for (const Flame& f : flames)
		Lighting::add(f.x, f.y + FLAME_LIGHT_LIFT, f.z, lightOf(f.kind), f.seed);
}

void lightOutdoors(const Region& region, const std::vector<Flame>& flames) {
	Lighting::Atmosphere air;
	air.ambient[0] = 0.36f, air.ambient[1] = 0.39f, air.ambient[2] = 0.45f;
	air.fog[0] = SKY[0], air.fog[1] = SKY[1], air.fog[2] = SKY[2];
	air.fogDensity = 0.004f;
	air.fogStart = 150.f;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	constexpr Lighting::LightDef SUN = {1.2f, 1.12f, 0.98f, 30000.f, 0.f, 0.f};
	Lighting::add(
		region.sizeX() / 2.f - 3000.f,
		3000.f,
		region.sizeZ() / 2.f - 2000.f,
		SUN,
		0
	); // north-west, 35 degrees up
	addFlameLights(flames);
	Lighting::commit();
}

// The map's ambient, its lights and its flames', the nearest to the eye first (Lighting keeps MAX_LIGHTS of them).
void lightIndoors(const IndoorMap& map, const std::vector<Flame>& flames, const Camera& cam, float eye) {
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
		near.push_back({l.x, l.y, l.z, {l.r, l.g, l.b, l.radius, l.flicker, 0.f}, static_cast<std::uint32_t>(l.line)});
	for (const Flame& f : flames)
		near.push_back({f.x, f.y + FLAME_LIGHT_LIFT, f.z, lightOf(f.kind), f.seed});
	auto distance2 = [&](const Source& l) {
		const float dx = l.x - cam.x, dy = l.y - eye, dz = l.z - cam.z;
		return dx * dx + dy * dy + dz * dz;
	};
	std::ranges::sort(near, {}, distance2);
	for (const Source& l : near)
		Lighting::add(l.x, l.y, l.z, l.def, l.seed);
	Lighting::commit();
}

void DrawScene(
	World& world,
	const Camera& cam,
	std::vector<Standing>& standing,
	const std::vector<Flame>& flames,
	int width,
	int height
) {
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gProj.load(Mat4::perspective(70.0, static_cast<double>(width) / static_cast<double>(height), Z_NEAR, Z_FAR));
	gMv.loadIdentity();
	gMv.rotate(-cam.pitchDeg, 1.f, 0.f, 0.f);
	gMv.rotate(-cam.yawDeg, 0.f, 1.f, 0.f);
	const float eye = eyeY(world, cam);
	gMv.translate(-cam.x, -eye, -cam.z);

	auto* outdoors = std::get_if<Outdoors>(&world);
	if (auto* indoors = std::get_if<Indoors>(&world)) {
		lightIndoors(indoors->map, flames, cam, eye);
		indoors->view->draw();
	} else if (outdoors != nullptr) {
		lightOutdoors(outdoors->region, flames);
		outdoors->view->draw();
	}
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	for (Standing& s : standing) {
		gMv.push();
		gMv.translate(s.x, s.y, s.z);
		gMv.rotate(s.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(s.scale, s.scale, s.scale);
		s.shared->model->Advance(s.playback);
		s.shared->model->Show(s.playback);
		gMv.pop();
	}
	if (outdoors != nullptr)
		outdoors->view->drawWater();
	for (const Flame& f : flames) // after everything opaque: the sprites do not write depth
		Fire::draw(fireOf(f.kind), f.x, f.y, f.z, f.seed);
	Lighting::end();
}

// Indoors: onto the floor at (x, z) if one is in reach (a step up at most), else stay. True when it moved.
bool stepTo(const IndoorMap& map, Camera& cam, float x, float z) {
	const std::optional<float> floor = map.floorUnder(x, z, cam.feet, STEP_HEIGHT);
	if (!floor)
		return false;
	cam.x = x;
	cam.z = z;
	cam.feet = *floor;
	return true;
}

void Move(const World& world, Camera& cam, const bool* keys, float seconds) {
	const float turn = TURN_SPEED * seconds;
	if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
		cam.yawDeg += turn;
	if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
		cam.yawDeg -= turn;
	float forward = 0.f, strafe = 0.f;
	if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])
		forward += 1.f;
	if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])
		forward -= 1.f;
	if (keys[SDL_SCANCODE_E])
		strafe += 1.f;
	if (keys[SDL_SCANCODE_Q])
		strafe -= 1.f;
	const float yaw = cam.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float step = WALK_SPEED * seconds;
	const float x = cam.x + (-std::sin(yaw) * forward + std::cos(yaw) * strafe) * step;
	const float z = cam.z + (-std::cos(yaw) * forward - std::sin(yaw) * strafe) * step;
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		// Along a wall when straight on is blocked.
		if (!stepTo(indoors->map, cam, x, z) && !stepTo(indoors->map, cam, x, cam.z))
			stepTo(indoors->map, cam, cam.x, z);
	} else if (const auto* outdoors = std::get_if<Outdoors>(&world)) {
		cam.x = std::clamp(x, 0.f, outdoors->region.sizeX());
		cam.z = std::clamp(z, 0.f, outdoors->region.sizeZ());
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
	std::string map = CONTENT_DIR "maps/test-region";
	std::optional<float> atX, atZ, yawDeg;
	float pitchDeg = 0.f;
	std::string entrance;
	std::string shotPath;
	int shotFrames = 3;
	int width = 1280, height = 720;
};

bool parseNumber(const char* text, float& out) {
	char* end = nullptr;
	out = std::strtof(text, &end);
	return end != text && *end == '\0' && std::isfinite(out);
}

bool ParseOptions(int argc, char* argv[], Options& o) {
	for (int i = 1; i < argc; i++) {
		const std::string option = argv[i];
		const int values = option == "--at" ? 2 : 1;
		if (i + values >= argc) {
			std::println(stderr, "Unknown or incomplete option: {} (see src/game/main.cpp)", option);
			return false;
		}
		const char* value = argv[++i];
		float a = 0.f, b = 0.f;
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
		} else if (option == "--entrance")
			o.entrance = value;
		else if (option == "--shot")
			o.shotPath = Paths::fromLaunchDir(value);
		else if (option == "--frames")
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

int printErrors(const std::vector<std::string>& errors) {
	for (const std::string& e : errors)
		std::println(stderr, "{}", e);
	return 1;
}

// Where the camera starts outdoors: --at and --yaw, else the region's start line, else its middle.
Camera StartOutdoors(const Region& region, const Options& o) {
	Camera cam;
	const std::optional<RegionStart>& start = region.text.start;
	cam.x = o.atX.value_or(start ? start->x : region.sizeX() / 2.f);
	cam.z = o.atZ.value_or(start ? start->z : region.sizeZ() / 2.f);
	cam.yawDeg = o.yawDeg.value_or(start ? start->yawDeg : 0.f);
	return cam;
}

// Indoors: --at on the highest floor there, else the entrance (--entrance or the first) on the floor under it. None
// (with the error printed) for an unknown entrance or a point in no sector.
std::optional<Camera> StartIndoors(const IndoorMap& map, const Options& o) {
	const Entrance* entrance = o.entrance.empty() ? &map.entrances.front() : map.entrance(o.entrance);
	if (entrance == nullptr) {
		std::println(stderr, "No entrance '{}' in {}", o.entrance, o.map);
		return std::nullopt;
	}
	Camera cam;
	cam.x = o.atX.value_or(entrance->x);
	cam.z = o.atZ.value_or(entrance->z);
	cam.yawDeg = o.yawDeg.value_or(entrance->yawDeg);
	const float feet = o.atX ? std::numeric_limits<float>::max() : entrance->y;
	const std::optional<float> floor = map.floorUnder(cam.x, cam.z, feet, STEP_HEIGHT);
	if (!floor) {
		std::println(stderr, "--at {} {} is in no sector", cam.x, cam.z);
		return std::nullopt;
	}
	cam.feet = *floor;
	return cam;
}

// Loads the map --map names: an indoor map or a region, its errors printed. None on any.
std::optional<World> LoadWorld(const Tables& tables, const Options& o) {
	std::vector<std::string> errors;
	if (std::filesystem::exists(o.map + "/indoor.map")) {
		std::optional<IndoorMap> map = loadIndoor(o.map, tables, errors);
		printErrors(errors);
		if (!map)
			return std::nullopt;
		return World{Indoors{std::move(*map), nullptr}};
	}
	std::optional<Region> region = loadRegion(o.map, tables, errors);
	if (!region) {
		printErrors(errors);
		return std::nullopt;
	}
	if (!region->contains(o.atX.value_or(0.f), o.atZ.value_or(0.f))) {
		std::println(stderr, "--at is outside the region (x 0 to {}, z 0 to {})", region->sizeX(), region->sizeZ());
		return std::nullopt;
	}
	return World{Outdoors{std::move(*region), nullptr}};
}

} // namespace

int main(int argc, char* argv[]) {
	Paths::enterRootDir();
	Logger::initialize();
	Options o;
	if (!ParseOptions(argc, argv, o))
		return 1;
	// The tables first (plan data-tables): the game refuses to start on any error in them, printing them all.
	std::vector<std::string> errors;
	const std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
	if (!loaded)
		return printErrors(errors);
	const Tables& tables = *loaded;
	checkTableFiles(tables, TABLES_DIR, MEDIA_DIR, errors);
	if (!errors.empty())
		return printErrors(errors);
	std::optional<World> loadedWorld = LoadWorld(tables, o);
	if (!loadedWorld)
		return 1;
	World& world = *loadedWorld;
	auto* indoors = std::get_if<Indoors>(&world);
	auto* outdoors = std::get_if<Outdoors>(&world);
	const std::optional<Camera> start = indoors != nullptr ? StartIndoors(indoors->map, o)
														   : StartOutdoors(std::get<Outdoors>(world).region, o);
	if (!start)
		return 1;

	if (!o.shotPath.empty())
		setenv("SDL_VIDEO_DRIVER", "x11", 0); // a headless run: on xvfb-run's display, not on a Wayland desktop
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
	if (indoors != nullptr)
		glClearColor(0.f, 0.f, 0.f, 1.f);
	else
		glClearColor(SKY[0], SKY[1], SKY[2], 1.f);

	std::map<std::string, std::unique_ptr<Shared>> models;
	std::vector<Standing> standing;
	std::vector<Flame> flames;
	if (indoors != nullptr) {
		indoors->view = std::make_unique<IndoorView>();
		indoors->view->build(indoors->map, tables);
		standing = placeIndoors(indoors->map, tables, models, flames, errors);
	} else if (outdoors != nullptr) {
		outdoors->view = std::make_unique<TerrainView>();
		outdoors->view->build(outdoors->region);
		standing = placeOutdoors(outdoors->region, tables, models, flames, errors);
	}
	if (!errors.empty()) {
		window.close();
		SDL_Quit();
		return printErrors(errors);
	}
	Camera cam = *start;
	cam.pitchDeg = o.pitchDeg;
	bool running = true;
	bool looking = false;
	int frame = 0;
	int last = GameClock::now();
	int status = 0;
	while (running) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT ||
				(event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE))
				running = false;
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT)
				looking = SDL_SetWindowRelativeMouseMode(window.window, true);
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT) {
				SDL_SetWindowRelativeMouseMode(window.window, false);
				looking = false;
			} else if (event.type == SDL_EVENT_MOUSE_MOTION && looking) {
				cam.yawDeg -= event.motion.xrel * MOUSE_DEG_PER_PIXEL;
				cam.pitchDeg = std::clamp(cam.pitchDeg - event.motion.yrel * MOUSE_DEG_PER_PIXEL, -85.f, 85.f);
			}
		}
		const int now = GameClock::now();
		Move(world, cam, SDL_GetKeyboardState(nullptr), static_cast<float>(now - last) / 1000.f);
		last = now;

		int w = 0, h = 0;
		window.pixelSize(w, h);
		DrawScene(world, cam, standing, flames, w, h);
		if (!o.shotPath.empty() && ++frame >= o.shotFrames) {
			const bool ok = WriteShot(o.shotPath, w, h);
			std::println("{} {}", ok ? "Wrote" : "Failed to write", o.shotPath);
			status = ok ? 0 : 1;
			break;
		}
		window.swap();
	}
	standing.clear();
	models.clear();
	loadedWorld.reset(); // its GL buffers before the context goes
	window.close();
	SDL_Quit();
	return status;
}
