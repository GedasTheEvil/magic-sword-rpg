#include "settings_ini.h"
#include "logger.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
std::string trim(const std::string& s) {
	const size_t begin = s.find_first_not_of(" \t\r");
	if (begin == std::string::npos)
		return "";
	return s.substr(begin, s.find_last_not_of(" \t\r") - begin + 1);
}

std::string lower(std::string s) {
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

bool parseBool(const std::string& value, bool& out) {
	const std::string v = lower(value);
	if (v == "on" || v == "1" || v == "true" || v == "yes")
		out = true;
	else if (v == "off" || v == "0" || v == "false" || v == "no")
		out = false;
	else
		return false;
	return true;
}

bool parseInt(const std::string& value, int lo, int hi, int& out) {
	int v = 0;
	char rest = 0;
	if (std::sscanf(value.c_str(), "%d%c", &v, &rest) != 1 || v < lo || v > hi)
		return false;
	out = v;
	return true;
}

const char* onOff(bool on) { return on ? "on" : "off"; }

// One key of a section: where its value goes. A bool when `boolean` is set, else a number lo to hi.
struct Key {
	const char* section;
	const char* name;
	bool* boolean;
	int* integer;
	int lo, hi;
};

std::vector<Key> keysOf(Settings& s) {
	return {
		{"display", "window_width", nullptr, &s.display.width, MIN_WINDOW_W, MAX_WINDOW_W},
		{"display", "window_height", nullptr, &s.display.height, MIN_WINDOW_H, MAX_WINDOW_H},
		{"display", "fullscreen", &s.display.fullscreen, nullptr, 0, 0},
		{"display", "brightness", nullptr, &s.display.brightness, MIN_BRIGHTNESS, MAX_BRIGHTNESS},
		{"display", "ui_scale", nullptr, &s.display.uiScale, MIN_UI_SCALE, MAX_UI_SCALE},
		{"graphics", "vsync", &s.graphics.vsync, nullptr, 0, 0},
		{"graphics", "anisotropy", nullptr, &s.graphics.anisotropy, 1, MAX_ANISOTROPY},
		{"graphics", "show_fps", &s.graphics.showFps, nullptr, 0, 0},
		{"sound", "effects_volume", nullptr, &s.sound.effects, 0, 100},
		{"sound", "music_volume", nullptr, &s.sound.music, 0, 100},
		{"mouse", "sensitivity", nullptr, &s.mouse.sensitivity, MIN_MOUSE_SENSITIVITY, MAX_MOUSE_SENSITIVITY},
		{"mouse", "invert_y", &s.mouse.invertY, nullptr, 0, 0},
		{"controls", "always_run", &s.controls.alwaysRun, nullptr, 0, 0},
	};
}

// Empty when the value was taken, else the warning.
std::string readKey(Settings& settings, const std::string& section, const std::string& name, const std::string& value) {
	for (const Key& key : keysOf(settings)) {
		if (section != key.section || name != key.name)
			continue;
		if (key.boolean != nullptr && !parseBool(value, *key.boolean))
			return name + ": '" + value + "' is not on / off";
		if (key.integer != nullptr && !parseInt(value, key.lo, key.hi, *key.integer))
			return name + ": '" + value + "' is not a number from " + std::to_string(key.lo) + " to " +
				   std::to_string(key.hi);
		return "";
	}
	return "unknown key '" + name + "' in [" + section + "]";
}

bool gEnabled = false; // SettingsFile::setEnabled
std::string gWritten; // the file's text as last read or written: an unchanged save does not write

std::string filePath() { return settingsPath(std::getenv("XDG_CONFIG_HOME"), std::getenv("HOME")); }
} // namespace

float brightenedChannel(float value, int percent) {
	return std::pow(std::clamp(value, 0.f, 1.f), 100.f / static_cast<float>(std::max(percent, 1)));
}

MouseTurn mouseTurnPerPixel(const Settings::Mouse& mouse) {
	const float turn = MOUSE_DEG_PER_PIXEL * static_cast<float>(mouse.sensitivity) / 100.f;
	return {turn, mouse.invertY ? -turn : turn};
}

std::vector<WindowSize> windowSizes(int desktopW, int desktopH) {
	constexpr std::array<WindowSize, 10> COMMON = {{
		{1024, 640},
		{1280, 720},
		{1366, 768},
		{1600, 900},
		{1920, 1080},
		{2560, 1440},
		{3200, 1800},
		{3840, 2160},
		{5120, 2880},
		{7680, 4320},
	}};
	const bool known = desktopW > 0 && desktopH > 0;
	std::vector<WindowSize> sizes;
	for (const WindowSize& size : COMMON)
		if (!known || (size.w <= desktopW && size.h <= desktopH))
			sizes.push_back(size);
	const WindowSize desktop = {std::min(desktopW, MAX_WINDOW_W), std::min(desktopH, MAX_WINDOW_H)};
	if (known && desktop.w >= MIN_WINDOW_W && desktop.h >= MIN_WINDOW_H && !std::ranges::contains(sizes, desktop))
		sizes.push_back(desktop);
	if (sizes.empty())
		sizes.push_back(COMMON.front());
	return sizes;
}

Settings parseSettings(std::istream& in, std::vector<std::string>& warnings) {
	Settings settings;
	std::string section;
	std::string line;
	for (int number = 1; std::getline(in, line); number++) {
		line = trim(line);
		if (line.empty() || line[0] == ';' || line[0] == '#')
			continue;
		const std::string where = "line " + std::to_string(number) + ": ";
		if (line[0] == '[') {
			if (line.back() != ']') {
				warnings.push_back(where + "a section needs a closing ]");
				continue;
			}
			section = lower(trim(line.substr(1, line.size() - 2)));
			if (section != "display" && section != "graphics" && section != "sound" && section != "mouse" &&
				section != "controls")
				warnings.push_back(where + "unknown section [" + section + "]");
			continue;
		}
		const size_t eq = line.find('=');
		if (eq == std::string::npos) {
			warnings.push_back(where + "expected key = value");
			continue;
		}
		const std::string error =
			readKey(settings, section, lower(trim(line.substr(0, eq))), trim(line.substr(eq + 1)));
		if (!error.empty())
			warnings.push_back(where + error);
	}
	return settings;
}

std::string writeSettings(const Settings& settings) {
	std::ostringstream out;
	out << "; Magic Sword RPG settings (Options in the main menu). The game rewrites this file on every change: own "
		   "comments and unknown keys are lost.\n";
	out << "\n; The window in pixels when not full screen (" << MIN_WINDOW_W << "x" << MIN_WINDOW_H << " up), "
		<< "fullscreen on/off, brightness in percent (" << MIN_BRIGHTNESS << "-" << MAX_BRIGHTNESS
		<< "),\n; ui_scale the party bar and the screens in percent (" << MIN_UI_SCALE << "-" << MAX_UI_SCALE
		<< ").\n[display]\n";
	out << "window_width = " << settings.display.width << "\n";
	out << "window_height = " << settings.display.height << "\n";
	out << "fullscreen = " << onOff(settings.display.fullscreen) << "\n";
	out << "brightness = " << settings.display.brightness << "\n";
	out << "ui_scale = " << settings.display.uiScale << "\n";
	out << "\n; vsync on/off, texture filtering at a slant: anisotropy 1 (off), 2, 4 or 8,\n; show_fps on/off: the "
		   "frames a second in a "
		   "corner (F3).\n[graphics]\n";
	out << "vsync = " << onOff(settings.graphics.vsync) << "\n";
	out << "anisotropy = " << settings.graphics.anisotropy << "\n";
	out << "show_fps = " << onOff(settings.graphics.showFps) << "\n";
	out << "\n; Volumes 0-100.\n[sound]\n";
	out << "effects_volume = " << settings.sound.effects << "\n";
	out << "music_volume = " << settings.sound.music << "\n";
	out << "\n; Free look's speed in percent (" << MIN_MOUSE_SENSITIVITY << "-" << MAX_MOUSE_SENSITIVITY
		<< "), invert_y on/off.\n[mouse]\n";
	out << "sensitivity = " << settings.mouse.sensitivity << "\n";
	out << "invert_y = " << onOff(settings.mouse.invertY) << "\n";
	out << "\n; Always run on/off: run by default, Shift walks (plan always-run).\n[controls]\n";
	out << "always_run = " << onOff(settings.controls.alwaysRun) << "\n";
	return out.str();
}

std::string settingsPath(const char* xdgConfigHome, const char* home) {
	constexpr const char* FILE = "magic-sword-rpg/settings.ini";
	if (xdgConfigHome != nullptr && *xdgConfigHome != '\0')
		return std::string(xdgConfigHome) + "/" + FILE;
	if (home != nullptr && *home != '\0')
		return std::string(home) + "/.config/" + FILE;
	return "";
}

void SettingsFile::setEnabled(bool on) { gEnabled = on; }

Settings SettingsFile::load() {
	Settings settings;
	const std::string path = filePath();
	gWritten = writeSettings(settings);
	if (!gEnabled || path.empty())
		return settings;
	std::ifstream f(path, std::ios::binary);
	if (!f)
		return settings;
	std::vector<std::string> warnings;
	settings = parseSettings(f, warnings);
	for (const std::string& warning : warnings)
		Logger::warning("settings", path + ": " + warning);
	// The text the file would have: hand-written comments or a bad value are rewritten on the first change only.
	gWritten = writeSettings(settings);
	return settings;
}

void SettingsFile::save(const Settings& settings) {
	const std::string path = filePath();
	if (!gEnabled || path.empty())
		return;
	const std::string text = writeSettings(settings);
	if (text == gWritten)
		return;
	std::error_code error;
	std::filesystem::create_directories(std::filesystem::path(path).parent_path(), error);
	std::ofstream f(path, std::ios::binary);
	f << text;
	if (!f) {
		Logger::warning("settings", "Cannot write " + path);
		return;
	}
	gWritten = text;
}
