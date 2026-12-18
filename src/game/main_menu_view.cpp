#include "main_menu_view.h"
#include "scenario.h"
#include "shot.h"
#include "../audio/sound.h"
#include "../render/brightness.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include <SDL3/SDL_video.h>
#include <string>

using ui::Rect;

namespace {

constexpr const char* GAME_NAME = "Magic Sword";
constexpr const char* TITLE_STILL = MEDIA_DIR "textures/ui/title.png";

// A field label with its text centred, framed in wood (red when focused).
void label(Font& font, const Rect& r, const char* text, bool focused) {
	ui::beginShapes();
	ui::field(r, 1.f);
	if (focused)
		ui::hoverFill(r);
	ui::strokeRect(r, focused ? ui::ORNAMENT_RED : ui::WOOD, 1.f, focused ? 2.f : 1.5f);
	ui::beginText();
	ui::textCenteredIn(font, r, text, ui::palette().ink);
	ui::beginShapes();
}

std::optional<MenuKey> keyOf(SDL_Scancode key, bool repeat) {
	switch (key) {
	case SDL_SCANCODE_UP:
	case SDL_SCANCODE_W:
		return MenuKey::Up;
	case SDL_SCANCODE_DOWN:
	case SDL_SCANCODE_S:
		return MenuKey::Down;
	case SDL_SCANCODE_LEFT:
	case SDL_SCANCODE_A:
		return MenuKey::Left;
	case SDL_SCANCODE_RIGHT:
	case SDL_SCANCODE_D:
		return MenuKey::Right;
	case SDL_SCANCODE_RETURN:
	case SDL_SCANCODE_KP_ENTER:
	case SDL_SCANCODE_SPACE:
		return repeat ? std::nullopt : std::optional(MenuKey::Enter);
	case SDL_SCANCODE_ESCAPE:
	case SDL_SCANCODE_BACKSPACE:
		return repeat ? std::nullopt : std::optional(MenuKey::Back);
	default:
		return std::nullopt;
	}
}

ui::Point canvasPoint(float mx, float my, int windowW, int windowH) {
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
	ui::Point p{0.f, 0.f};
	ui::toCanvas(area, windowW, windowH, static_cast<int>(mx), static_cast<int>(my), p.x, p.y);
	return p;
}

// Apply: the settings in force and written to the file.
void apply(const GlWindow& window, Settings& settings, const Settings& applied) {
	ApplySettings(window, applied, &settings);
	settings = applied;
	SettingsFile::save(settings);
}

} // namespace

void ApplySettings(const GlWindow& window, const Settings& settings, const Settings* before) {
	Brightness::set(settings.display.brightness);
	Audio::SetVolumes(settings.sound.music, settings.sound.effects);
	const Settings::Display& d = settings.display;
	if (before == nullptr || before->display.fullscreen != d.fullscreen)
		SDL_SetWindowFullscreen(window.window, d.fullscreen);
	if (!d.fullscreen && (before == nullptr || before->display.width != d.width || before->display.height != d.height ||
						  before->display.fullscreen))
		SDL_SetWindowSize(window.window, d.width, d.height);
}

std::vector<WindowSize> WindowSizesFor(const GlWindow& window) {
	const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(window.window));
	return mode != nullptr ? windowSizes(mode->w, mode->h) : windowSizes(0, 0);
}

void MainMenuView::draw(const MainMenu& menu, int resX, int resY) {
	if (!loaded_ && !menu.inGame) {
		loaded_ = true;
		if (still_.LoadPNG(TITLE_STILL, TexFilter::Flat) != 0)
			still_.ClampToEdge();
	}
	ui::ensureScreenFonts(title_, heading_, body_, small_, 11.f, fontGeneration_);
	glViewport(0, 0, resX, resY);
	glDisable(GL_DEPTH_TEST);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	if (!menu.inGame)
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	ui::beginCanvas(area);
	ui::beginShapes();
	if (!menu.inGame && still_.ID() != 0) {
		// The still covers the window, cut at the sides or the top and bottom to keep its 16:9.
		constexpr float STILL_ASPECT = 16.f / 9.f;
		const float aspect = area.w / area.h;
		const float cutU = aspect < STILL_ASPECT ? (1.f - aspect / STILL_ASPECT) / 2.f : 0.f;
		const float cutV = aspect > STILL_ASPECT ? (1.f - STILL_ASPECT / aspect) / 2.f : 0.f;
		ui::texturedRect(area, still_.ID(), {1.f, 1.f, 1.f}, cutU, cutV, 1.f - cutU, 1.f - cutV);
		ui::fillRect(area, ui::BLACK, ui::BLACK, 0.2f);
	} else
		ui::fillRect(area, ui::BLACK, ui::BLACK, menu.inGame ? 0.6f : 1.f);
	const MainMenuLayout l = mainMenuLayout(menu);
	switch (menu.page) {
	case MenuPage::Main:
		mainPage(menu, l);
		break;
	case MenuPage::Options:
		optionsPage(menu, l);
		break;
	case MenuPage::Confirm:
		confirmPage(menu, l);
		break;
	}
	ui::endScreen();
}

void MainMenuView::button(const Rect& r, const char* text, bool focused, bool enabled) {
	const ui::TileStyle style = !enabled  ? ui::TileStyle::Disabled
								: focused ? ui::TileStyle::Red
										  : ui::TileStyle::Linen;
	const Rect t = ui::tile(r, style, focused, false);
	ui::beginText();
	ui::textCenteredIn(body_, t, text, !enabled ? ui::palette().inkDim : focused ? ui::LINEN : ui::palette().ink);
	ui::beginShapes();
}

void MainMenuView::mainPage(const MainMenu& menu, const MainMenuLayout& l) {
	// The game's name on a field label, the ornament band either side.
	const float nameW = title_.TextWidth(GAME_NAME) + 10.f;
	const Rect name = {l.title.cx() - nameW / 2, l.title.y, nameW, l.title.h};
	const float bandH = 2.4f, bandY = name.cy() - bandH / 2;
	ui::ornamentBand({l.title.x, bandY, name.x - 1.f - l.title.x, bandH});
	ui::ornamentBand({name.x + name.w + 1.f, bandY, l.title.x + l.title.w - name.x - name.w - 1.f, bandH});
	label(title_, name, GAME_NAME, false);
	ui::panel(l.panel, 1.f);
	const std::vector<MenuEntry> entries = menuEntries(menu.inGame);
	for (size_t i = 0; i < entries.size(); i++)
		button(l.buttons[i], entries[i].label, static_cast<int>(i) == menu.focus, entries[i].enabled);
}

void MainMenuView::optionsPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	const float titleW = heading_.TextWidth("Options") + 10.f;
	label(heading_, {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h}, "Options", false);
	for (int i = 0; i < OPTION_ROWS; i++) {
		const OptionRowRects& r = l.rows[static_cast<size_t>(i)];
		const auto row = static_cast<OptionRow>(i);
		const bool focused = menu.focus == i;
		ui::field(r.label, 1.f);
		if (focused)
			ui::hoverFill(r.label);
		ui::strokeRect(r.label, focused ? ui::ORNAMENT_RED : ui::WOOD_LIGHT, 1.f, focused ? 2.f : 1.f);
		ui::beginText();
		ui::textMiddle(body_, r.label.x + 2.f, r.label.cy(), optionLabel(row), ui::palette().ink);
		ui::beginShapes();
		button(r.lower, "<", false, true);
		label(body_, r.value, optionValue(menu.settings, row).c_str(), focused);
		button(r.raise, ">", false, true);
	}
	button(l.apply, "Apply", menu.focus == OPTION_APPLY, true);
	button(l.back, "Back", menu.focus == OPTION_BACK, true);
}

void MainMenuView::confirmPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	ui::field(l.question, 1.f);
	ui::strokeRect(l.question, ui::WOOD, 1.f, 1.5f);
	const Rect top = {l.question.x, l.question.cy(), l.question.w, l.question.h / 2};
	const Rect bottom = {l.question.x, l.question.y, l.question.w, l.question.h / 2};
	ui::beginText();
	ui::textCenteredIn(
		heading_,
		top,
		menu.asking == MenuItem::NewGame ? "Start a new game?" : "Exit the game?",
		ui::palette().ink
	);
	ui::textCenteredIn(small_, bottom, "Unsaved progress is lost.", ui::palette().inkDim);
	ui::beginShapes();
	button(l.yes, "Yes", menu.focus == 0, true);
	button(l.no, "No", menu.focus == 1, true);
}

MenuAction MenuEvent(MainMenu& menu, const SDL_Event& event, int windowW, int windowH) {
	if (event.type == SDL_EVENT_KEY_DOWN) {
		const std::optional<MenuKey> key = keyOf(event.key.scancode, event.key.repeat);
		return key ? menuKey(menu, *key) : MenuAction::None;
	}
	if (event.type == SDL_EVENT_MOUSE_MOTION) {
		const ui::Point p = canvasPoint(event.motion.x, event.motion.y, windowW, windowH);
		menuHover(menu, menuAt(menu, mainMenuLayout(menu), p.x, p.y));
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
		const ui::Point p = canvasPoint(event.button.x, event.button.y, windowW, windowH);
		return menuClick(menu, menuAt(menu, mainMenuLayout(menu), p.x, p.y));
	}
	return MenuAction::None;
}

void MainMenuScreen::open() {
	menu_ = openMenu(true, settings_, WindowSizesFor(window_));
	open_ = true;
	ending_.reset();
}

bool MainMenuScreen::handle(const SDL_Event& event, ScreenContext& c) {
	switch (const MenuAction action = MenuEvent(menu_, event, c.windowW, c.windowH)) {
	case MenuAction::Resume:
		close();
		break;
	case MenuAction::Apply:
		apply(window_, settings_, menu_.applied);
		break;
	case MenuAction::NewGame:
	case MenuAction::Exit:
		ending_ = action;
		break;
	case MenuAction::None:
		break;
	}
	return true; // it takes every event while open
}

void MainMenuScreen::draw(const ScreenContext& c) { view_.draw(menu_, c.resX, c.resY); }

MenuAction RunTitleMenu(GlWindow& window, Settings& settings, const Options& o, int& status) {
	MainMenu menu = openMenu(false, settings, WindowSizesFor(window));
	MainMenuView view; // its textures go before the GL context: at the return
	int frame = 0;
	for (;;) {
		Scenario::beforeEvents({.window = window.window, .screen = "title"});
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (Scenario::ignored(event))
				continue;
			if (event.type == SDL_EVENT_QUIT)
				return MenuAction::Exit;
			int ww = 1, wh = 1;
			SDL_GetWindowSize(window.window, &ww, &wh);
			const MenuAction action = MenuEvent(menu, event, ww, wh);
			if (action == MenuAction::Apply)
				apply(window, settings, menu.applied);
			else if (action == MenuAction::NewGame || action == MenuAction::Exit)
				return action;
		}
		int w = 0, h = 0;
		window.pixelSize(w, h);
		view.draw(menu, w, h);
		Brightness::apply(w, h);
		if (ShotTaken(o.shotPath, o.shotFrames, frame, w, h, status) || Scenario::afterDraw(w, h))
			return MenuAction::Exit;
		window.swap();
	}
}
