#include "main_menu_view.h"
#include "fps_overlay.h"
#include "saves.h"
#include "scenario.h"
#include "shot.h"
#include "../render/brightness.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../rules/soundscape_mix.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_video.h>
#include <filesystem>
#include <format>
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

std::optional<MenuKey> keyOf(const SDL_KeyboardEvent& event) {
	const bool repeat = event.repeat;
	switch (event.scancode) {
	case SDL_SCANCODE_E:
		return MenuKey::NextTab;
	case SDL_SCANCODE_Q:
		return MenuKey::PreviousTab;
	case SDL_SCANCODE_TAB:
		return (event.mod & SDL_KMOD_SHIFT) != 0 ? MenuKey::PreviousTab : MenuKey::NextTab;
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
	const Rect area = ui::pageArea(windowW, windowH);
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
	SDL_GL_SetSwapInterval(settings.graphics.vsync ? 1 : 0);
	ui::setScale(settings.display.uiScale);
	setAnisotropy(settings.graphics.anisotropy);
	FpsOverlay::show(settings.graphics.showFps); // plan perf-tools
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
	const Rect area = ui::pageArea(resX, resY);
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
	case MenuPage::Slots:
		slotsPage(menu, l);
		break;
	case MenuPage::Name:
		namePage(menu, l);
		break;
	case MenuPage::Credits:
		creditsPage(menu, l);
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
	const std::vector<MenuEntry> entries = menuEntries(menu.inGame, menu.canSave);
	for (size_t i = 0; i < entries.size(); i++)
		button(l.buttons[i], entries[i].label, static_cast<int>(i) == menu.focus, entries[i].enabled);
}

void MainMenuView::pageTitle(const MainMenuLayout& l, const char* text) {
	const float titleW = heading_.TextWidth(text) + 10.f;
	label(heading_, {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h}, text, false);
}

void MainMenuView::optionsPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	pageTitle(l, "Options");
	for (int i = 0; i < OPTION_TABS; i++) {
		const auto tab = static_cast<OptionTab>(i);
		button(l.tabs[static_cast<size_t>(i)], tabLabel(tab), tab == menu.tab, true);
	}
	const std::vector<OptionRow> rows = optionRows(menu.tab);
	for (size_t i = 0; i < rows.size(); i++) {
		const OptionRowRects& r = l.rows[i];
		const OptionRow row = rows[i];
		const bool focused = menu.focus == static_cast<int>(i);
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
	button(l.apply, "Apply", menu.focus == optionApply(menu), true);
	button(l.back, "Back", menu.focus == optionBack(menu), true);
}

void MainMenuView::confirmPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	ui::field(l.question, 1.f);
	ui::strokeRect(l.question, ui::WOOD, 1.f, 1.5f);
	const Rect top = {l.question.x, l.question.cy(), l.question.w, l.question.h / 2};
	const Rect bottom = {l.question.x, l.question.y, l.question.w, l.question.h / 2};
	const char* question = "Exit the game?";
	std::string detail = "Unsaved progress is lost.";
	switch (menu.asking) {
	case MenuItem::NewGame:
		question = "Start a new game?";
		break;
	case MenuItem::Load:
		question = "Load this game?";
		break;
	case MenuItem::Save:
		question = "Overwrite this save?";
		detail = chosenSlot(menu) != nullptr ? slotName(*chosenSlot(menu)) : "";
		break;
	default:
		break;
	}
	ui::beginText();
	ui::textCenteredIn(heading_, top, question, ui::palette().ink);
	ui::textCenteredIn(small_, bottom, detail.c_str(), ui::palette().inkDim);
	ui::beginShapes();
	button(l.yes, "Yes", menu.focus == 0, true);
	button(l.no, "No", menu.focus == 1, true);
}

int MainMenuView::picture(const std::string& path, std::int64_t savedAt) {
	auto it = pictures_.find(path);
	if (it == pictures_.end() || it->second.first != savedAt) {
		std::error_code ec;
		Texture t;
		if (std::filesystem::exists(path, ec) && t.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			t.ClampToEdge();
		it = pictures_.insert_or_assign(path, std::pair{savedAt, std::move(t)}).first;
	}
	return it->second.second.ID();
}

void MainMenuView::slotsPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	pageTitle(l, menu.saving ? "Save" : "Load");
	for (size_t i = 0; i < menu.slots.size(); i++) {
		const SlotInfo& slot = menu.slots[i];
		const bool focused = static_cast<int>(i) == menu.focus;
		const bool enabled = menu.saving || (slot.used && !slot.broken);
		const ui::TileStyle style = !enabled  ? ui::TileStyle::Disabled
									: focused ? ui::TileStyle::Red
											  : ui::TileStyle::Linen;
		const Rect t = ui::tile(l.slotRows[i], style, focused, false);
		const std::string number = slot.slot == QUICK_SLOT ? "Q" : std::format("{}", slot.slot + 1);
		const ui::Color ink = !enabled ? ui::palette().inkDim : focused ? ui::LINEN : ui::palette().ink;
		ui::beginText();
		ui::textMiddle(body_, t.x + 2.f, t.cy(), number.c_str(), ink);
		ui::textMiddle(body_, t.x + 8.f, t.cy(), slotName(slot).c_str(), ink);
		ui::beginShapes();
	}
	if (menu.slots.empty()) {
		ui::beginText();
		ui::textMiddle(body_, 14.f, 78.f, "No saved games", ui::palette().inkDim);
		ui::beginShapes();
	}
	const int shown = menu.focus < slotsBack(menu) ? menu.focus : menu.chosen;
	if (shown >= 0 && shown < slotsBack(menu))
		slotDetails(menu, l, menu.slots[static_cast<size_t>(shown)]);
	if (!menu.notice.empty()) {
		ui::beginText();
		ui::textCenteredIn(small_, l.notice, menu.notice.c_str(), ui::ORNAMENT_RED);
		ui::beginShapes();
	}
	button(l.back, "Back", menu.focus == slotsBack(menu), true);
}

void MainMenuView::slotDetails(const MainMenu& menu, const MainMenuLayout& l, const SlotInfo& slot) {
	ui::field(l.picture, 1.f);
	const bool readable = slot.used && !slot.broken;
	if (const int id = readable ? picture(slotPicture(menu.savesDir, slot.slot), slot.head.savedAt) : 0; id != 0)
		ui::texturedRect(l.picture, id, {1.f, 1.f, 1.f});
	ui::strokeRect(l.picture, ui::WOOD, 1.f, 1.5f);
	ui::beginText();
	ui::textCenteredIn(body_, l.slotName, slotName(slot).c_str(), ui::palette().ink);
	if (readable) {
		ui::textCenteredIn(small_, l.slotPlace, slotPlace(slot.head).c_str(), ui::palette().ink);
		ui::textCenteredIn(small_, l.slotTimes, slotTimes(slot.head).c_str(), ui::palette().inkDim);
	}
	ui::beginShapes();
	if (!readable)
		return;
	for (size_t i = 0; i < l.portraits.size(); i++) {
		ui::field(l.portraits[i], 1.f);
		if (const int id = portraits_.texture(slot.head.portraits[i], Expression::Neutral); id != 0)
			ui::texturedRect(l.portraits[i], id, {1.f, 1.f, 1.f});
		ui::strokeRect(l.portraits[i], ui::WOOD, 1.f, 1.f);
	}
}

void MainMenuView::namePage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	pageTitle(l, "Name the save");
	ui::field(l.nameField, 1.f);
	ui::strokeRect(l.nameField, ui::ORNAMENT_RED, 1.f, 2.f);
	ui::beginText();
	const std::string shown = menu.typed + "_"; // the caret
	ui::textMiddle(body_, l.nameField.x + 2.f, l.nameField.cy(), shown.c_str(), ui::palette().ink);
	ui::beginShapes();
	button(l.save, "Save", menu.focus == 0, true);
	button(l.back, "Back", menu.focus == 1, true);
}

// Plan credits: a heading over a rule; a lone line centred; a row's name, author (from the middle) and licence (at the
// right).
void MainMenuView::creditsRow(const CreditsRow& row, const Rect& r) {
	if (row.cells.empty())
		return;
	if (row.heading) {
		ui::beginText();
		ui::textMiddle(body_, r.x, r.cy(), row.cells[0].c_str(), ui::palette().inkDim);
		ui::beginShapes();
		ui::fillRect({r.x, r.y, r.w, 0.25f}, ui::WOOD_LIGHT, ui::WOOD_LIGHT, 1.f);
		return;
	}
	ui::beginText();
	if (row.cells.size() == 1)
		ui::textCenteredIn(small_, r, row.cells[0].c_str(), ui::palette().ink);
	else {
		ui::textMiddle(small_, r.x + 1.f, r.cy(), row.cells[0].c_str(), ui::palette().ink);
		ui::textMiddle(small_, r.x + r.w * 0.55f, r.cy(), row.cells[1].c_str(), ui::palette().ink);
		if (row.cells.size() > 2) {
			const float x = r.x + r.w - 1.f - small_.TextWidth(row.cells[2].c_str());
			ui::textMiddle(small_, x, r.cy(), row.cells[2].c_str(), ui::palette().inkDim);
		}
	}
	ui::beginShapes();
}

void MainMenuView::creditsPage(const MainMenu& menu, const MainMenuLayout& l) {
	ui::panel(l.panel, 1.f);
	pageTitle(l, "Credits");
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD, 1.f, 1.5f);
	const float rowH = (l.text.h - 2.f) / CREDITS_SHOWN;
	const int rows = static_cast<int>(menu.credits.size());
	for (int i = 0; i < CREDITS_SHOWN && menu.scroll + i < rows; i++)
		creditsRow(
			menu.credits[static_cast<size_t>(menu.scroll) + static_cast<size_t>(i)],
			{l.text.x + 2.f, l.text.y + l.text.h - 1.f - static_cast<float>(i + 1) * rowH, l.text.w - 6.f, rowH}
		);
	ui::beginText();
	if (menu.scroll > 0) // more above, more below: as the Awards page's marks
		ui::textMiddle(body_, l.text.x + l.text.w - 3.f, l.text.y + l.text.h - 3.f, "^", ui::palette().ink);
	if (menu.scroll + CREDITS_SHOWN < rows)
		ui::textMiddle(body_, l.text.x + l.text.w - 3.f, l.text.y + 3.f, "v", ui::palette().ink);
	ui::beginShapes();
	button(l.back, "Back", true, true);
}

MenuAction MenuEvent(MainMenu& menu, const SDL_Event& event, int windowW, int windowH) {
	if (menu.page == MenuPage::Name) { // the letters are typed, not keys (W, Space, Backspace)
		if (event.type == SDL_EVENT_TEXT_INPUT) {
			typeSaveName(menu, event.text.text);
			return MenuAction::None;
		}
		if (event.type == SDL_EVENT_KEY_DOWN) {
			switch (event.key.scancode) {
			case SDL_SCANCODE_BACKSPACE:
				eraseSaveName(menu);
				return MenuAction::None;
			case SDL_SCANCODE_RETURN:
			case SDL_SCANCODE_KP_ENTER:
				return event.key.repeat ? MenuAction::None : menuKey(menu, MenuKey::Enter);
			case SDL_SCANCODE_ESCAPE:
				return event.key.repeat ? MenuAction::None : menuKey(menu, MenuKey::Back);
			case SDL_SCANCODE_LEFT:
			case SDL_SCANCODE_RIGHT:
				return menuKey(menu, event.key.scancode == SDL_SCANCODE_LEFT ? MenuKey::Left : MenuKey::Right);
			default:
				return MenuAction::None;
			}
		}
	}
	if (event.type == SDL_EVENT_MOUSE_WHEEL && menu.page == MenuPage::Credits) {
		scrollCredits(menu, -static_cast<int>(event.wheel.y));
		return MenuAction::None;
	}
	if (event.type == SDL_EVENT_KEY_DOWN) {
		const std::optional<MenuKey> key = keyOf(event.key);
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

void FollowTextInput(SDL_Window* window, const MainMenu& menu) {
	const bool typing = menu.page == MenuPage::Name;
	if (typing != SDL_TextInputActive(window)) {
		if (typing)
			SDL_StartTextInput(window);
		else
			SDL_StopTextInput(window);
	}
}

void MainMenuScreen::open(bool unsaved, bool canSave, std::string defaultName) {
	menu_ = openMenu(true, settings_, WindowSizesFor(window_));
	menu_.unsaved = unsaved;
	menu_.canSave = canSave;
	menu_.savesDir = SavesDir();
	menu_.defaultName = std::move(defaultName);
	open_ = true;
	ending_.reset();
	request_.reset();
}

void MainMenuScreen::notice(std::string text) {
	menu_.notice = std::move(text);
	menu_.page = MenuPage::Slots;
	menu_.focus = menu_.chosen >= 0 ? menu_.chosen : slotsBack(menu_);
}

void MainMenuScreen::saved() {
	menu_.page = MenuPage::Main;
	menu_.focus = 0;
	menu_.unsaved = false;
}

void MainMenuScreen::close() {
	open_ = false;
	FollowTextInput(window_.window, MainMenu{});
}

bool MainMenuScreen::handle(const SDL_Event& event, ScreenContext& c) {
	const MenuAction action = MenuEvent(menu_, event, c.windowW, c.windowH);
	FollowTextInput(window_.window, menu_);
	switch (action) {
	case MenuAction::Resume:
		close();
		break;
	case MenuAction::Load:
	case MenuAction::Save:
		if (const SlotInfo* slot = chosenSlot(menu_))
			request_ = Request{action, *slot, menu_.typed};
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

MenuAction RunTitleMenu(
	GlWindow& window,
	Settings& settings,
	const Options& o,
	int& status,
	const SaveLoader& load,
	std::unique_ptr<GameState>& loaded,
	Music& music
) {
	MainMenu menu = openMenu(false, settings, WindowSizesFor(window));
	menu.savesDir = SavesDir();
	MainMenuView view; // its textures go before the GL context: at the return
	int frame = 0;
	for (;;) {
		Audio::Update();
		music.Play(MENU_TRACK);
		Scenario::beforeEvents({.window = window.window, .screen = "title", .music = trackName(music.Wanted())});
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
			else if (const SlotInfo* slot = chosenSlot(menu); action == MenuAction::Load && slot != nullptr) {
				std::string error;
				loaded = load(slot->path, error);
				if (loaded)
					return action;
				menu.notice = "Can't load: " + error;
			}
		}
		int w = 0, h = 0;
		window.pixelSize(w, h);
		view.draw(menu, w, h);
		FpsOverlay::draw(w, h);
		Brightness::apply(w, h);
		if (ShotTaken(o.shotPath, o.shotFrames, frame, w, h, status) || Scenario::afterDraw(w, h))
			return MenuAction::Exit;
		window.swap();
	}
}
