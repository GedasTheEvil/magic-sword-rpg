#ifndef SETTINGS_INI_H
#define SETTINGS_INI_H

// The player's Options choices (plan main-menu), kept between runs in settings.ini in the user's config dir
// ($XDG_CONFIG_HOME/magic-sword-rpg/, else ~/.config/magic-sword-rpg/), a file a player can also edit by hand. Ported
// from dungeon-crawl's settings-ini (its src/level/files/settings_ini.h): `[section]`, `key = value`, `;` and `#`
// comments; a bad value warns and keeps the default; saving rewrites the whole file in a fixed order. GL-free.
// Command-line flags win over it (--size, --no-sound); a scenario run and a shot neither read nor write it.

#include <istream>
#include <string>
#include <vector>

struct Settings {
	struct Display {
		int width = 1280; // the window, when not full screen
		int height = 720;
		bool fullscreen = false;
		int brightness = 100; // the finished picture's gamma in percent (render/brightness.h)
		int uiScale = 100; // the party bar and the screens in percent (ui::setScale; plan ui-scale)
		bool operator==(const Display&) const = default;
	} display;
	// Plan graphics-options: the quality settings.
	struct Graphics {
		bool vsync = true; // a frame waits for the display
		int anisotropy = 8; // the ground's and walls' textures seen aslant: 1 (off), 2, 4 or 8 (render/textures.h)
		bool showFps = false; // the FPS overlay (game/fps_overlay.h; plan perf-tools)
		bool operator==(const Graphics&) const = default;
	} graphics;
	struct Sound {
		int effects = 100; // volume 0-100
		int music = 80;
		bool operator==(const Sound&) const = default;
	} sound;
	struct Mouse {
		int sensitivity = 100; // percent of MOUSE_DEG_PER_PIXEL, free look's turn
		bool invertY = false; // the mouse moved up looks down
		bool operator==(const Mouse&) const = default;
	} mouse;
	struct Controls {
		bool alwaysRun = false; // run unless Shift is held (plan always-run)
		bool operator==(const Controls&) const = default;
	} controls;
	bool operator==(const Settings&) const = default;
};

constexpr int MIN_WINDOW_W = 640;
constexpr int MIN_WINDOW_H = 400;
constexpr int MAX_WINDOW_W = 7680;
constexpr int MAX_WINDOW_H = 4320;
constexpr int MIN_BRIGHTNESS = 70;
constexpr int MAX_BRIGHTNESS = 150;
constexpr int MIN_UI_SCALE = 70;
constexpr int MAX_UI_SCALE = 130;
constexpr int MAX_ANISOTROPY = 8;
constexpr int MIN_MOUSE_SENSITIVITY = 20;
constexpr int MAX_MOUSE_SENSITIVITY = 300;
constexpr float MOUSE_DEG_PER_PIXEL = 0.15f; // free look's turn at sensitivity 100

// The run rule (plan always-run): Shift XOR the always-run option; a jump's rules do not change with it.
[[nodiscard]] constexpr bool runs(bool shiftHeld, bool alwaysRun) { return shiftHeld != alwaysRun; }

// One colour channel (0..1) at a brightness in percent: a gamma, pow(v, 100 / percent). Above 100 the dark parts
// lighten, below they darken; black and white stay. The brightness shader does the same (render/brightness.cpp).
[[nodiscard]] float brightenedChannel(float value, int percent);
// Free look's turn per mouse pixel in degrees (x, y), y negative with invert Y.
struct MouseTurn {
	float x, y;
};
[[nodiscard]] MouseTurn mouseTurnPerPixel(const Settings::Mouse& mouse);

// The window sizes Options steps through: the common sizes that fit the desktop (0 x 0 when unknown: all of them),
// smallest first, and the desktop's own size last when it is not one of them.
struct WindowSize {
	int w, h;
	bool operator==(const WindowSize&) const = default;
};
[[nodiscard]] std::vector<WindowSize> windowSizes(int desktopW, int desktopH);

// A bad value, an unknown key or section adds a warning and keeps the default.
Settings parseSettings(std::istream& in, std::vector<std::string>& warnings);
// The whole file: every key in a fixed order, a comment before each section.
std::string writeSettings(const Settings& settings);

// The file's path from $XDG_CONFIG_HOME and $HOME (either null or empty: not set); empty when neither is set.
[[nodiscard]] std::string settingsPath(const char* xdgConfigHome, const char* home);

namespace SettingsFile {
// Off (the default): load and save do nothing. main turns it on for a played game, not a scenario run or a shot.
void setEnabled(bool on);
// A missing file keeps the defaults; its bad lines are logged.
Settings load();
// Rewrites the file (its directory made) when the settings differ from what it holds.
void save(const Settings& settings);
} // namespace SettingsFile

#endif
