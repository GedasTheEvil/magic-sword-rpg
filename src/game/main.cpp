// Magic Sword RPG: an outdoor region (plan map-outdoor) seen at ground level, its trees and monsters standing on it.
// The camera follows the ground; the party's real movement comes with plan first-person-movement. Runs from the repo
// root (Paths::enterRootDir).
//
// Usage: bin/game [--map content/maps/NAME] [--at X Z] [--yaw DEG] [--shot FILE.png] [--frames N] [--size WxH]
//   --map DIR        the region to show (default content/maps/test-region); its errors are printed and the game ends
// The tables (content/tables, plan data-tables) load first: on any error in them the game prints them all and ends.
//   --at X Z         where to stand, metres from the north-west corner (default: the region's `start` line)
//   --yaw DEG        the way to look, 0 north, 90 west (default: the start's)
//   --shot FILE.png  draws N frames (default 3), writes the last one to FILE.png and exits (headless check, see
//                    docs/testing.md)
// Keys: W A S D or arrows move and turn, Q E strafe, hold the right mouse button to look, Escape quits.

#include "gl_window.h"
#include "terrain_view.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../render/animated_model.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/textures.h"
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
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <print>
#include <string>
#include <vector>

namespace {

constexpr double Z_NEAR = 0.1;
constexpr double Z_FAR = 1000.0;
constexpr float EYE_HEIGHT = 1.6f; // metres (design.md, The body)
constexpr float WALK_SPEED = 6.f; // metres a second
constexpr float TURN_SPEED = 120.f; // degrees a second
constexpr float MOUSE_DEG_PER_PIXEL = 0.15f;
constexpr float SKY[3] = {0.62f, 0.75f, 0.9f};

struct Camera {
	float x = 0.f, z = 0.f;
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

// The region's decor and monsters on its ground, as their table rows draw them (plan data-tables). A group of
// monsters spreads over its radius (a sunflower spiral).
std::vector<Standing> placeAll(
	const Region& region,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<std::string>& errors
) {
	std::vector<Standing> all;
	for (const PlacedDecor& d : region.text.decor) {
		const DecorRow& row = *tables.decorRow(d.id); // loadRegion checked the id
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors))
			all.push_back({s, d.x, region.heightAt(d.x, d.z), d.z, d.yawDeg});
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

// The eye's height: the ground's, or the water's where it is deeper (the party swims, plan first-person-movement).
float eyeY(const Region& region, const Camera& cam) {
	float ground = region.heightAt(cam.x, cam.z);
	if (region.text.water)
		ground = std::max(ground, *region.text.water);
	return ground + EYE_HEIGHT;
}

void DrawScene(
	const Region& region,
	TerrainView& terrain,
	const Camera& cam,
	std::vector<Standing>& standing,
	int width,
	int height
) {
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gProj.load(Mat4::perspective(70.0, static_cast<double>(width) / static_cast<double>(height), Z_NEAR, Z_FAR));
	gMv.loadIdentity();
	gMv.rotate(-cam.pitchDeg, 1.f, 0.f, 0.f);
	gMv.rotate(-cam.yawDeg, 0.f, 1.f, 0.f);
	gMv.translate(-cam.x, -eyeY(region, cam), -cam.z);

	// Daylight until plan outdoor-lighting: a bright ambient, a far point light as the sun, haze into the sky.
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
	Lighting::commit();

	terrain.draw();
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
	terrain.drawWater();
	Lighting::end();
}

void Move(const Region& region, Camera& cam, const bool* keys, float seconds) {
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
	cam.x += (-std::sin(yaw) * forward + std::cos(yaw) * strafe) * step;
	cam.z += (-std::cos(yaw) * forward - std::sin(yaw) * strafe) * step;
	cam.x = std::clamp(cam.x, 0.f, region.sizeX());
	cam.z = std::clamp(cam.z, 0.f, region.sizeZ());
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
		} else if (option == "--shot")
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

// Where the camera starts: --at and --yaw, else the region's start line, else its middle.
Camera StartCamera(const Region& region, const Options& o) {
	Camera cam;
	const std::optional<RegionStart>& start = region.text.start;
	cam.x = o.atX.value_or(start ? start->x : region.sizeX() / 2.f);
	cam.z = o.atZ.value_or(start ? start->z : region.sizeZ() / 2.f);
	cam.yawDeg = o.yawDeg.value_or(start ? start->yawDeg : 0.f);
	return cam;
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
	// The tables first (plan data-tables): the game refuses to start on any error in them, printing them all.
	std::vector<std::string> errors;
	const std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
	if (!loaded)
		return printErrors(errors);
	const Tables& tables = *loaded;
	checkTableFiles(tables, TABLES_DIR, MEDIA_DIR, errors);
	if (!errors.empty())
		return printErrors(errors);
	std::optional<Region> region = loadRegion(o.map, tables, errors);
	if (!region)
		return printErrors(errors);
	if (!region->contains(o.atX.value_or(0.f), o.atZ.value_or(0.f))) {
		std::println(stderr, "--at is outside the region (x 0 to {}, z 0 to {})", region->sizeX(), region->sizeZ());
		return 1;
	}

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
	glClearColor(SKY[0], SKY[1], SKY[2], 1.f);

	auto terrain = std::make_unique<TerrainView>();
	terrain->build(*region);
	std::map<std::string, std::unique_ptr<Shared>> models;
	std::vector<Standing> standing = placeAll(*region, tables, models, errors);
	if (!errors.empty()) {
		window.close();
		SDL_Quit();
		return printErrors(errors);
	}
	Camera cam = StartCamera(*region, o);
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
		Move(*region, cam, SDL_GetKeyboardState(nullptr), static_cast<float>(now - last) / 1000.f);
		last = now;

		int w = 0, h = 0;
		window.pixelSize(w, h);
		DrawScene(*region, *terrain, cam, standing, w, h);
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
	terrain.reset(); // its GL buffers before the context goes
	window.close();
	SDL_Quit();
	return status;
}
