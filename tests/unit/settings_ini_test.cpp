// The settings file (plan main-menu): its defaults, its parse (bad values warn and keep the default), the round trip
// through the written file, its path in the user's config dir, the window sizes Options offers.
#include "../../external/doctest/doctest.h"
#include "../../src/core/settings_ini.h"
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace {
Settings parsed(const std::string& text, std::vector<std::string>& warnings) {
	std::istringstream in(text);
	return parseSettings(in, warnings);
}
} // namespace

TEST_CASE("settings: an empty file keeps the defaults") {
	std::vector<std::string> warnings;
	const Settings s = parsed("", warnings);
	CHECK(warnings.empty());
	CHECK(s == Settings{});
	CHECK(s.display.width == 1280);
	CHECK(s.display.height == 720);
	CHECK_FALSE(s.display.fullscreen);
	CHECK(s.display.brightness == 100);
	CHECK(s.display.uiScale == 100); // plan ui-scale
	CHECK(s.graphics.vsync); // plan graphics-options: a file from before it
	CHECK(s.graphics.anisotropy == 8);
	CHECK_FALSE(s.graphics.showFps); // plan perf-tools
	CHECK(s.sound.effects == 100);
	CHECK(s.mouse.sensitivity == 100);
	CHECK_FALSE(s.mouse.invertY);
	CHECK_FALSE(s.controls.alwaysRun); // plan always-run
}

TEST_CASE("settings: values read, comments and case ignored") {
	std::vector<std::string> warnings;
	const Settings s = parsed(
		"; a comment\n[Display]\nwindow_width = 1920\n window_height=1080\nFULLSCREEN = on\nbrightness = 120\n"
		"# another\n[sound]\neffects_volume = 40\nmusic_volume = 0\n[mouse]\nsensitivity = 250\ninvert_y = "
		"yes\n[controls]\nalways_run = on\n",
		warnings
	);
	CHECK(warnings.empty());
	CHECK(s.display.width == 1920);
	CHECK(s.display.height == 1080);
	CHECK(s.display.fullscreen);
	CHECK(s.display.brightness == 120);
	CHECK(s.sound.effects == 40);
	CHECK(s.sound.music == 0);
	CHECK(s.mouse.sensitivity == 250);
	CHECK(s.mouse.invertY);
	CHECK(s.controls.alwaysRun);
}

TEST_CASE("settings: a bad line warns and keeps the default") {
	std::vector<std::string> warnings;
	const Settings s = parsed(
		"[display]\nbrightness = 300\nfullscreen = maybe\nwindow_width = 12x\n[sound]\nloud = 5\nno "
		"equals\n[colours]\n",
		warnings
	);
	CHECK(warnings.size() == 6);
	CHECK(s == Settings{});
	CHECK(warnings[0].starts_with("line 2: brightness"));
}

TEST_CASE("settings: the written file reads back the same") {
	Settings s;
	s.display = {.width = 1600, .height = 900, .fullscreen = true, .brightness = 85, .uiScale = 130};
	s.graphics = {.vsync = false, .anisotropy = 2, .showFps = true};
	s.sound = {.effects = 30, .music = 70};
	s.mouse = {.sensitivity = 140, .invertY = true};
	s.controls.alwaysRun = true;
	std::vector<std::string> warnings;
	CHECK(parsed(writeSettings(s), warnings) == s);
	CHECK(warnings.empty());
}

TEST_CASE("settings: the file lives in the user's config dir") {
	CHECK(settingsPath("/x/conf", "/home/a") == "/x/conf/magic-sword-rpg/settings.ini");
	CHECK(settingsPath("", "/home/a") == "/home/a/.config/magic-sword-rpg/settings.ini");
	CHECK(settingsPath(nullptr, "/home/a") == "/home/a/.config/magic-sword-rpg/settings.ini");
	CHECK(settingsPath(nullptr, nullptr).empty());
}

TEST_CASE("settings: the mouse's turn, the brightness curve") {
	CHECK(mouseTurnPerPixel({.sensitivity = 100, .invertY = false}).x == doctest::Approx(MOUSE_DEG_PER_PIXEL));
	CHECK(mouseTurnPerPixel({.sensitivity = 200, .invertY = true}).y == doctest::Approx(-2 * MOUSE_DEG_PER_PIXEL));
	CHECK(brightenedChannel(0.5f, 100) == doctest::Approx(0.5f));
	CHECK(brightenedChannel(0.5f, 150) > 0.5f);
	CHECK(brightenedChannel(1.f, 70) == doctest::Approx(1.f));
}

TEST_CASE("settings: the run rule is Shift XOR always run (plan always-run)") {
	CHECK_FALSE(runs(false, false));
	CHECK(runs(true, false));
	CHECK(runs(false, true));
	CHECK_FALSE(runs(true, true));
}

TEST_CASE("settings: the window sizes fit the desktop, its own size last") {
	const std::vector<WindowSize> sizes = windowSizes(1920, 1200);
	CHECK(sizes.front() == WindowSize{1024, 640});
	CHECK(sizes[sizes.size() - 2] == WindowSize{1920, 1080});
	CHECK(sizes.back() == WindowSize{1920, 1200});
	CHECK(windowSizes(0, 0).size() == 10);
	CHECK(windowSizes(1920, 1080).back() == WindowSize{1920, 1080});
}

TEST_CASE("settings: saved to the config dir, loaded back; off, neither") {
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / "msr-settings-test";
	std::filesystem::remove_all(dir);
	const char* old = std::getenv("XDG_CONFIG_HOME");
	const std::string kept = old != nullptr ? old : "";
	setenv("XDG_CONFIG_HOME", dir.c_str(), 1);
	Settings s;
	s.display.brightness = 130;
	SettingsFile::save(s); // off (the default): nothing written
	CHECK_FALSE(std::filesystem::exists(dir));
	SettingsFile::setEnabled(true);
	CHECK(SettingsFile::load() == Settings{}); // no file: the defaults
	SettingsFile::save(s);
	CHECK(std::filesystem::exists(dir / "magic-sword-rpg/settings.ini"));
	CHECK(SettingsFile::load() == s);
	SettingsFile::setEnabled(false);
	CHECK(SettingsFile::load() == Settings{});
	std::filesystem::remove_all(dir);
	if (old != nullptr)
		setenv("XDG_CONFIG_HOME", kept.c_str(), 1);
	else
		unsetenv("XDG_CONFIG_HOME");
}
