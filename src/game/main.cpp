// Magic Sword RPG: the engine bootstrap (plan engine-bootstrap). A first-person camera over a ground grid with a ring
// of the reused monster models, so the window, the GL core path and the MD3 loading are proven before the real world
// (outdoor maps, indoor maps, the party) lands. Runs from the repo root (Paths::enterRootDir).
//
// Usage: bin/game [--shot FILE.png] [--frames N] [--size WxH]
//   --shot FILE.png  draws N frames (default 3), writes the last one to FILE.png and exits (headless check, see
//                    docs/testing.md)
// Keys: W A S D or arrows move and turn, Q E strafe, hold the right mouse button to look, Escape quits.

#include "gl_window.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/timer.h"
#include "../render/animated_model.h"
#include "../render/gl/batch.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/textures.h"
#include "../../external/stb/stb_image_write.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <numbers>
#include <print>
#include <string>
#include <vector>

namespace {

constexpr double Z_NEAR = 0.05;
constexpr double Z_FAR = 400.0;
constexpr float EYE_HEIGHT = 1.6f; // metres: the world is in metres from the start
constexpr float WALK_SPEED = 4.f; // metres a second
constexpr float TURN_SPEED = 120.f; // degrees a second
constexpr float MOUSE_DEG_PER_PIXEL = 0.15f;
constexpr int GRID_HALF = 40; // the ground grid: -40..40 m
constexpr float RING_RADIUS = 8.f;

struct Camera {
	float x = 0.f, z = 0.f;
	float yawDeg = 0.f; // 0: looking down -z
	float pitchDeg = 0.f;
};

// One placed model: its own copy of the mesh (each keeps its own playback), scaled to `height` metres.
struct Placed {
	std::unique_ptr<AnimatedModel> model;
	Texture texture;
	float x = 0.f, z = 0.f, yawDeg = 0.f, height = 1.f;
};

// The reused monsters shown in the ring (media/models/monsters/<name>.md3, the walk clip).
constexpr std::array RING = {"rat", "bat", "scorpion", "cobra", "crocodile", "mummy", "anubis", "hippo"};
constexpr std::array RING_HEIGHT = {0.5f, 0.6f, 0.8f, 1.0f, 0.9f, 1.8f, 2.2f, 1.7f};

Batch gGround;

void DrawGround() {
	gGround.style.kind = DefaultShader::Kind::Colour;
	gGround.begin(Primitive::Quads);
	for (int x = -GRID_HALF; x < GRID_HALF; x++)
		for (int z = -GRID_HALF; z < GRID_HALF; z++) {
			const bool dark = ((x + z) & 1) != 0;
			const float g = dark ? 0.30f : 0.36f;
			gGround.colour(0.16f, g, 0.12f);
			const auto fx = static_cast<float>(x), fz = static_cast<float>(z);
			gGround.vertex(fx, 0.f, fz);
			gGround.vertex(fx, 0.f, fz + 1.f);
			gGround.vertex(fx + 1.f, 0.f, fz + 1.f);
			gGround.vertex(fx + 1.f, 0.f, fz);
		}
	gGround.end();
}

std::vector<Placed> LoadRing() {
	std::vector<Placed> placed;
	for (std::size_t i = 0; i < RING.size(); i++) {
		Placed p;
		p.model = std::make_unique<AnimatedModel>();
		const std::string stem = RING[i];
		if (p.model->Load((MEDIA_DIR "models/monsters/" + stem + ".md3").c_str()) == 0) {
			LOG_WARNINGF("game", "No model %s", stem.c_str());
			continue;
		}
		p.texture.LoadPNG((MEDIA_DIR "textures/monsters/" + stem + ".png").c_str());
		p.model->BindTexture(p.texture.ID());
		p.model->Centrify();
		p.model->Compile();
		const float angle = 2.f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(RING.size());
		p.x = RING_RADIUS * std::sin(angle);
		p.z = -RING_RADIUS * std::cos(angle);
		p.yawDeg = 180.f - angle * 180.f / std::numbers::pi_v<float>; // facing the centre
		p.height = RING_HEIGHT[i];
		placed.push_back(std::move(p));
	}
	return placed;
}

void DrawScene(const Camera& cam, std::vector<Placed>& ring, int width, int height) {
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gProj.load(Mat4::perspective(70.0, static_cast<double>(width) / static_cast<double>(height), Z_NEAR, Z_FAR));
	gMv.loadIdentity();
	gMv.rotate(-cam.pitchDeg, 1.f, 0.f, 0.f);
	gMv.rotate(-cam.yawDeg, 0.f, 1.f, 0.f);
	gMv.translate(-cam.x, -EYE_HEIGHT, -cam.z);

	DrawGround();
	for (Placed& p : ring) {
		gMv.push();
		gMv.translate(p.x, 0.f, p.z);
		gMv.rotate(p.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(p.height, p.height, p.height);
		p.model->Advance();
		p.model->Show();
		gMv.pop();
	}
}

void Move(Camera& cam, const bool* keys, float seconds) {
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
}

bool WriteShot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	stbi_flip_vertically_on_write(1);
	return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

} // namespace

int main(int argc, char* argv[]) {
	Paths::enterRootDir();
	Logger::initialize();

	std::string shotPath;
	int shotFrames = 3;
	int width = 1280, height = 720;
	for (int i = 1; i < argc; i++) {
		const std::string option = argv[i];
		if (i + 1 >= argc) {
			std::println(stderr, "Unknown or incomplete option: {} (see src/game/main.cpp)", option);
			return 1;
		}
		const char* value = argv[++i];
		if (option == "--shot")
			shotPath = Paths::fromLaunchDir(value);
		else if (option == "--frames")
			shotFrames = std::max(1, std::atoi(value));
		else if (option == "--size") {
			if (std::sscanf(value, "%dx%d", &width, &height) != 2 || width <= 0 || height <= 0) {
				std::println(stderr, "Invalid --size: {} (e.g. 1280x720)", value);
				return 1;
			}
		} else {
			std::println(stderr, "Unknown option: {}", option);
			return 1;
		}
	}

	if (!shotPath.empty())
		setenv("SDL_VIDEO_DRIVER", "x11", 0); // a headless run: on xvfb-run's display, not on a Wayland desktop
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::println(stderr, "SDL_Init: {}", SDL_GetError());
		return 1;
	}
	GlWindow window;
	if (!window.open("Magic Sword RPG", width, height, SDL_WINDOW_RESIZABLE)) {
		std::println(stderr, "No OpenGL 3.3 window: {}", SDL_GetError());
		return 1;
	}
	SDL_GL_SetSwapInterval(1);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glClearColor(0.45f, 0.65f, 0.9f, 1.f); // sky

	std::vector<Placed> ring = LoadRing();
	Camera cam;
	cam.z = RING_RADIUS + 6.f; // outside the ring, facing it
	bool running = true;
	bool looking = false;
	int frame = 0;
	int last = GameClock::now();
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
		Move(cam, SDL_GetKeyboardState(nullptr), static_cast<float>(now - last) / 1000.f);
		last = now;

		int w = 0, h = 0;
		window.pixelSize(w, h);
		DrawScene(cam, ring, w, h);
		if (!shotPath.empty() && ++frame >= shotFrames) {
			const bool ok = WriteShot(shotPath, w, h);
			std::println("{} {}", ok ? "Wrote" : "Failed to write", shotPath);
			window.close();
			SDL_Quit();
			return ok ? 0 : 1;
		}
		window.swap();
	}
	ring.clear();
	window.close();
	SDL_Quit();
	return 0;
}
