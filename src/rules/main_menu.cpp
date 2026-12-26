#include "main_menu.h"
#include "party_tables.h"
#include "../world/monster_row.h"
#include "../core/utf8.h"
#include <algorithm>
#include <array>
#include <format>
#include <utility>

using ui::Rect;

namespace {

bool enabledAt(const MainMenu& menu, int i) {
	const std::vector<MenuEntry> entries = menuEntries(menu.inGame, menu.canSave);
	return i >= 0 && i < static_cast<int>(entries.size()) && entries[static_cast<size_t>(i)].enabled;
}

// A slot row Load can take: a save there that is not broken; Save takes any; Back always.
bool slotEnabled(const MainMenu& menu, int i) {
	if (i == slotsBack(menu))
		return true;
	if (i < 0 || i > slotsBack(menu))
		return false;
	const SlotInfo& s = menu.slots[static_cast<size_t>(i)];
	return menu.saving || (s.used && !s.broken);
}

// Whether the focus may rest on `i`: the greyed entries and the slots Load can't take are skipped.
bool selectable(const MainMenu& menu, int i) {
	switch (menu.page) {
	case MenuPage::Main:
		return enabledAt(menu, i);
	case MenuPage::Slots:
		return slotEnabled(menu, i);
	default:
		return true;
	}
}

int focusCount(const MainMenu& menu);

// The next selectable part from `from` going `step`, round the ends; `from` itself when none other.
int nextFocus(const MainMenu& menu, int from, int step) {
	const int n = focusCount(menu);
	for (int k = 1; k <= n; k++)
		if (const int i = ((from + step * k) % n + n) % n; selectable(menu, i))
			return i;
	return from;
}

int focusCount(const MainMenu& menu) {
	switch (menu.page) {
	case MenuPage::Main:
		return static_cast<int>(menuEntries(menu.inGame).size());
	case MenuPage::Options:
		return optionBack(menu) + 1;
	case MenuPage::Confirm:
	case MenuPage::Name:
		return 2;
	case MenuPage::Credits:
		return 1; // Back
	case MenuPage::Slots:
		return slotsBack(menu) + 1;
	}
	return 0;
}

void backToMain(MainMenu& menu, MenuItem item) {
	menu.page = MenuPage::Main;
	const std::vector<MenuEntry> entries = menuEntries(menu.inGame, menu.canSave);
	const auto it = std::ranges::find(entries, item, &MenuEntry::item);
	menu.focus = it != entries.end() ? static_cast<int>(it - entries.begin()) : 0;
}

void openTab(MainMenu& menu, OptionTab tab) {
	menu.tab = tab;
	menu.focus = 0;
}

// The row focused steps; false on Apply and Back.
bool stepFocused(MainMenu& menu, int step) {
	const std::vector<OptionRow> rows = optionRows(menu.tab);
	if (menu.focus >= static_cast<int>(rows.size()))
		return false;
	stepOption(menu.settings, rows[static_cast<size_t>(menu.focus)], step, menu.sizes);
	return true;
}

void openSlots(MainMenu& menu, bool saving) {
	menu.page = MenuPage::Slots;
	menu.saving = saving;
	menu.slots = listSlots(menu.savesDir, saving);
	menu.notice.clear();
	menu.chosen = -1;
	menu.focus = nextFocus(menu, -1, 1);
}

void backToSlots(MainMenu& menu) {
	menu.page = MenuPage::Slots;
	menu.focus = menu.chosen >= 0 ? menu.chosen : slotsBack(menu);
}

void ask(MainMenu& menu, MenuItem item) {
	menu.page = MenuPage::Confirm;
	menu.asking = item;
	menu.focus = 1; // No: Enter twice does not lose the game
}

// A slot's row taken: Load loads it (or asks first), Save asks its name.
MenuAction takeSlot(MainMenu& menu) {
	if (menu.focus == slotsBack(menu)) {
		backToMain(menu, menu.saving ? MenuItem::Save : MenuItem::Load);
		return MenuAction::None;
	}
	if (!slotEnabled(menu, menu.focus))
		return MenuAction::None;
	menu.chosen = menu.focus;
	const SlotInfo& slot = menu.slots[static_cast<size_t>(menu.chosen)];
	if (!menu.saving) {
		if (menu.inGame && menu.unsaved) {
			ask(menu, MenuItem::Load);
			return MenuAction::None;
		}
		return MenuAction::Load;
	}
	menu.page = MenuPage::Name;
	menu.typed = slot.used && !slot.broken && !slot.head.name.empty() ? slot.head.name : menu.defaultName;
	menu.focus = 0;
	return MenuAction::None;
}

// The Name page's Save: over a used slot it asks first.
MenuAction takeName(MainMenu& menu) {
	if (menu.focus == 1) {
		backToSlots(menu);
		return MenuAction::None;
	}
	if (menu.typed.empty())
		menu.typed = menu.defaultName;
	if (const SlotInfo* slot = chosenSlot(menu); slot != nullptr && slot->used) {
		ask(menu, MenuItem::Save);
		return MenuAction::None;
	}
	return MenuAction::Save;
}

// Yes on the Confirm page.
MenuAction confirmed(const MainMenu& menu) {
	switch (menu.asking) {
	case MenuItem::NewGame:
		return MenuAction::NewGame;
	case MenuItem::Load:
		return MenuAction::Load;
	case MenuItem::Save:
		return MenuAction::Save;
	default:
		return MenuAction::Exit;
	}
}

// No (or Back) on the Confirm page: where it was asked from.
void declined(MainMenu& menu) {
	if (menu.asking == MenuItem::Load)
		backToSlots(menu);
	else if (menu.asking == MenuItem::Save) {
		menu.page = MenuPage::Name;
		menu.focus = 0;
	} else
		backToMain(menu, menu.asking);
}

MenuAction takeEntry(MainMenu& menu) {
	if (!enabledAt(menu, menu.focus))
		return MenuAction::None;
	switch (const MenuItem item = menuEntries(menu.inGame, menu.canSave)[static_cast<size_t>(menu.focus)].item) {
	case MenuItem::Resume:
		return MenuAction::Resume;
	case MenuItem::Options:
		menu.page = MenuPage::Options;
		openTab(menu, OptionTab::Graphics);
		menu.settings = menu.applied;
		return MenuAction::None;
	case MenuItem::NewGame:
	case MenuItem::Exit:
		if (!menu.inGame || !menu.unsaved) // nothing to lose
			return item == MenuItem::NewGame ? MenuAction::NewGame : MenuAction::Exit;
		ask(menu, item);
		return MenuAction::None;
	case MenuItem::Load:
	case MenuItem::Save:
		openSlots(menu, item == MenuItem::Save);
		return MenuAction::None;
	case MenuItem::Credits:
		menu.page = MenuPage::Credits;
		menu.focus = 0;
		menu.scroll = 0;
		menu.credits = loadCredits(menu.creditsPath);
		return MenuAction::None;
	}
	return MenuAction::None;
}

MenuAction enter(MainMenu& menu) {
	switch (menu.page) {
	case MenuPage::Main:
		return takeEntry(menu);
	case MenuPage::Options:
		if (stepFocused(menu, 1))
			return MenuAction::None;
		if (menu.focus == optionBack(menu)) {
			backToMain(menu, MenuItem::Options);
			return MenuAction::None;
		}
		menu.applied = menu.settings; // the page stays: the change is seen at once, Back leaves
		return MenuAction::Apply;
	case MenuPage::Confirm:
		if (menu.focus == 0)
			return confirmed(menu);
		declined(menu);
		return MenuAction::None;
	case MenuPage::Slots:
		return takeSlot(menu);
	case MenuPage::Name:
		return takeName(menu);
	case MenuPage::Credits:
		backToMain(menu, MenuItem::Credits);
		return MenuAction::None;
	}
	return MenuAction::None;
}

bool isSaveNameLetter(unsigned long codePoint) {
	return (codePoint >= 0x20 && codePoint < 0x7F) || std::ranges::contains(LETTER_CODE_POINTS, codePoint);
}

} // namespace

std::vector<MenuEntry> menuEntries(bool inGame, bool canSave) {
	std::vector<MenuEntry> entries;
	if (inGame)
		entries.push_back({MenuItem::Resume, "Resume", true});
	entries.insert(
		entries.end(),
		{
			{MenuItem::NewGame, "New game", true},
			{MenuItem::Load, "Load", true},
			{MenuItem::Save, "Save", inGame && canSave},
			{MenuItem::Options, "Options", true},
			{MenuItem::Credits, "Credits", true},
			{MenuItem::Exit, "Exit", true},
		}
	);
	return entries;
}

const char* tabLabel(OptionTab tab) {
	switch (tab) {
	case OptionTab::Graphics:
		return "Graphics";
	case OptionTab::Sound:
		return "Sound";
	case OptionTab::Controls:
		return "Controls";
	}
	return "";
}

namespace {

using Sizes = std::vector<WindowSize>;

// One row of a tab: its label, its value's text, its step.
struct OptionDef {
	OptionRow row;
	OptionTab tab;
	const char* label;
	std::string (*value)(const Settings&);
	void (*step)(Settings&, int step, const Sizes&);
};

// A switch: SECTION and FIELD the setting, as &Settings::display, &Settings::Display::fullscreen.
template <auto SECTION, auto FIELD> constexpr OptionDef onOff(OptionRow row, OptionTab tab, const char* label) {
	return {
		row,
		tab,
		label,
		[](const Settings& s) { return std::string(s.*SECTION.*FIELD ? "On" : "Off"); },
		[](Settings& s, int, const Sizes&) { s.*SECTION.*FIELD = !(s.*SECTION.*FIELD); }
	};
}

// A percentage from LOW to HIGH, BY a step.
template <auto SECTION, auto FIELD, int BY, int LOW, int HIGH>
constexpr OptionDef percent(OptionRow row, OptionTab tab, const char* label) {
	return {
		row,
		tab,
		label,
		[](const Settings& s) { return std::format("{}%", s.*SECTION.*FIELD); },
		[](Settings& s, int step, const Sizes&) {
			s.*SECTION.*FIELD = std::clamp(s.*SECTION.*FIELD + step * BY, LOW, HIGH);
		}
	};
}

std::string resolutionText(const Settings& s) { return std::format("{} x {}", s.display.width, s.display.height); }

// From the size shown: the next larger (or smaller) in the list, the ends kept.
void stepResolution(Settings& settings, int step, const Sizes& sizes) {
	if (sizes.empty())
		return;
	const int area = settings.display.width * settings.display.height;
	int i = 0;
	if (step > 0) {
		i = static_cast<int>(sizes.size()) - 1;
		for (int k = static_cast<int>(sizes.size()) - 1; k >= 0; k--)
			if (sizes[static_cast<size_t>(k)].w * sizes[static_cast<size_t>(k)].h > area)
				i = k;
	} else
		for (int k = 0; k < static_cast<int>(sizes.size()); k++)
			if (sizes[static_cast<size_t>(k)].w * sizes[static_cast<size_t>(k)].h < area)
				i = k;
	settings.display.width = sizes[static_cast<size_t>(i)].w;
	settings.display.height = sizes[static_cast<size_t>(i)].h;
}

std::string filteringText(const Settings& s) {
	return s.graphics.anisotropy > 1 ? std::format("{}x", s.graphics.anisotropy) : "Off";
}

// Off (1), 2x, 4x, 8x.
void stepFiltering(Settings& s, int step, const Sizes&) {
	int& level = s.graphics.anisotropy;
	level = std::clamp(step > 0 ? level * 2 : level / 2, 1, MAX_ANISOTROPY);
}

// Every row, a tab's from the top.
constexpr std::array OPTIONS = {
	onOff<&Settings::display, &Settings::Display::fullscreen>(
		OptionRow::FullScreen,
		OptionTab::Graphics,
		"Full screen"
	),
	OptionDef{OptionRow::Resolution, OptionTab::Graphics, "Resolution", resolutionText, stepResolution},
	percent<&Settings::display, &Settings::Display::brightness, BRIGHTNESS_STEP, MIN_BRIGHTNESS, MAX_BRIGHTNESS>(
		OptionRow::Brightness,
		OptionTab::Graphics,
		"Brightness"
	),
	percent<&Settings::display, &Settings::Display::uiScale, UI_SCALE_STEP, MIN_UI_SCALE, MAX_UI_SCALE>(
		OptionRow::UiScale,
		OptionTab::Graphics,
		"UI scale"
	),
	onOff<&Settings::graphics, &Settings::Graphics::vsync>(OptionRow::Vsync, OptionTab::Graphics, "VSync"),
	OptionDef{OptionRow::TextureFiltering, OptionTab::Graphics, "Texture filtering", filteringText, stepFiltering},
	onOff<&Settings::graphics, &Settings::Graphics::showFps>(OptionRow::ShowFps, OptionTab::Graphics, "Show FPS"),
	percent<&Settings::sound, &Settings::Sound::effects, VOLUME_STEP, 0, 100>(
		OptionRow::EffectsVolume,
		OptionTab::Sound,
		"Sound volume"
	),
	percent<&Settings::sound, &Settings::Sound::music, VOLUME_STEP, 0, 100>(
		OptionRow::MusicVolume,
		OptionTab::Sound,
		"Music volume"
	),
	percent<
		&Settings::mouse,
		&Settings::Mouse::sensitivity,
		SENSITIVITY_STEP,
		MIN_MOUSE_SENSITIVITY,
		MAX_MOUSE_SENSITIVITY>(OptionRow::MouseSensitivity, OptionTab::Controls, "Mouse sensitivity"),
	onOff<&Settings::mouse, &Settings::Mouse::invertY>(OptionRow::InvertMouse, OptionTab::Controls, "Invert mouse"),
	onOff<&Settings::controls, &Settings::Controls::alwaysRun>(OptionRow::AlwaysRun, OptionTab::Controls, "Always run"),
};

const OptionDef& optionDef(OptionRow row) { return *std::ranges::find(OPTIONS, row, &OptionDef::row); }

} // namespace

std::vector<OptionRow> optionRows(OptionTab tab) {
	std::vector<OptionRow> rows;
	for (const OptionDef& def : OPTIONS)
		if (def.tab == tab)
			rows.push_back(def.row);
	return rows;
}

const char* optionLabel(OptionRow row) { return optionDef(row).label; }

std::string optionValue(const Settings& settings, OptionRow row) { return optionDef(row).value(settings); }

void stepOption(Settings& settings, OptionRow row, int step, const std::vector<WindowSize>& sizes) {
	optionDef(row).step(settings, step, sizes);
}

MainMenu openMenu(bool inGame, const Settings& applied, std::vector<WindowSize> sizes) {
	MainMenu menu;
	menu.inGame = inGame;
	menu.applied = menu.settings = applied;
	menu.sizes = std::move(sizes);
	menu.focus = nextFocus(menu, -1, 1);
	return menu;
}

const SlotInfo* chosenSlot(const MainMenu& menu) {
	return menu.chosen >= 0 && menu.chosen < slotsBack(menu) ? &menu.slots[static_cast<size_t>(menu.chosen)] : nullptr;
}

void typeSaveName(MainMenu& menu, std::string_view text) {
	const std::string copy(text); // NUL-terminated for the reader
	size_t letters = utf8Letters(menu.typed).value_or(menu.typed.size());
	for (size_t at = 0; at < copy.size() && letters < SAVE_NAME_LETTERS;) {
		const Decoded d = decodeUtf8(copy.c_str() + at);
		const bool bad = d.codePoint == 0xFFFD && d.length == 1;
		if (!bad && isSaveNameLetter(d.codePoint) && (d.codePoint != ' ' || !menu.typed.empty())) {
			menu.typed.append(copy, at, static_cast<size_t>(d.length));
			letters++;
		}
		at += static_cast<size_t>(d.length);
	}
}

void eraseSaveName(MainMenu& menu) {
	std::string& name = menu.typed;
	while (!name.empty() && (static_cast<unsigned char>(name.back()) & 0xC0U) == 0x80U) // a letter's continuation bytes
		name.pop_back();
	if (!name.empty())
		name.pop_back();
}

void scrollCredits(MainMenu& menu, int rows) {
	const int last = std::max(static_cast<int>(menu.credits.size()) - CREDITS_SHOWN, 0);
	menu.scroll = std::clamp(menu.scroll + rows, 0, last);
}

MenuAction menuKey(MainMenu& menu, MenuKey key) {
	const int n = focusCount(menu);
	switch (key) {
	case MenuKey::Up:
	case MenuKey::Down: {
		const int step = key == MenuKey::Down ? 1 : -1;
		if (menu.page == MenuPage::Credits)
			scrollCredits(menu, step);
		else if (menu.page == MenuPage::Main || menu.page == MenuPage::Slots)
			menu.focus = nextFocus(menu, menu.focus, step);
		else if (menu.page == MenuPage::Options && menu.focus >= optionApply(menu))
			menu.focus = step > 0 ? 0 : optionApply(menu) - 1; // Apply and Back side by side under the last row
		else
			menu.focus = ((menu.focus + step) % n + n) % n;
		return MenuAction::None;
	}
	case MenuKey::Left:
	case MenuKey::Right: {
		const int step = key == MenuKey::Right ? 1 : -1;
		if (menu.page == MenuPage::Options) {
			if (!stepFocused(menu, step))
				menu.focus = step > 0 ? optionBack(menu) : optionApply(menu);
		} else if (menu.page == MenuPage::Confirm || menu.page == MenuPage::Name)
			menu.focus = step > 0 ? 1 : 0;
		return MenuAction::None;
	}
	case MenuKey::NextTab:
	case MenuKey::PreviousTab:
		if (menu.page == MenuPage::Options) {
			const int step = key == MenuKey::NextTab ? 1 : OPTION_TABS - 1;
			openTab(menu, static_cast<OptionTab>((static_cast<int>(menu.tab) + step) % OPTION_TABS));
		}
		return MenuAction::None;
	case MenuKey::Enter:
		return enter(menu);
	case MenuKey::Back:
		if (menu.page == MenuPage::Options)
			backToMain(menu, MenuItem::Options);
		else if (menu.page == MenuPage::Confirm)
			declined(menu);
		else if (menu.page == MenuPage::Slots)
			backToMain(menu, menu.saving ? MenuItem::Save : MenuItem::Load);
		else if (menu.page == MenuPage::Name)
			backToSlots(menu);
		else if (menu.page == MenuPage::Credits)
			backToMain(menu, MenuItem::Credits);
		else if (menu.inGame)
			return MenuAction::Resume;
		return MenuAction::None;
	}
	return MenuAction::None;
}

MainMenuLayout mainMenuLayout(const MainMenu& menu) {
	MainMenuLayout l;
	switch (menu.page) {
	case MenuPage::Main: {
		constexpr float BUTTON_W = 46.f, BUTTON_H = 7.5f, GAP = 2.f, TOP = 76.f;
		l.title = {30.f, 83.f, 100.f, 12.f};
		const int n = static_cast<int>(menuEntries(menu.inGame, menu.canSave).size());
		for (int i = 0; i < n; i++)
			l.buttons.push_back(
				{ui::CANVAS_W / 2 - BUTTON_W / 2,
				 TOP - BUTTON_H - static_cast<float>(i) * (BUTTON_H + GAP),
				 BUTTON_W,
				 BUTTON_H}
			);
		const Rect& last = l.buttons.back();
		l.panel = {last.x - 4.f, last.y - 4.f, BUTTON_W + 8.f, TOP - last.y + 8.f};
		break;
	}
	case MenuPage::Options: {
		constexpr float ROW_H = 6.5f, ROW_GAP = 1.2f, TOP = 72.f; // room for 7 rows
		constexpr float TAB_W = 34.f, TAB_H = 7.f, TAB_GAP = 1.75f, TAB_Y = 75.f;
		l.panel = {20.f, 5.f, 120.f, 90.f};
		l.title = {20.f, 84.f, 120.f, 9.f};
		for (int i = 0; i < OPTION_TABS; i++)
			l.tabs[static_cast<size_t>(i)] = {26.f + static_cast<float>(i) * (TAB_W + TAB_GAP), TAB_Y, TAB_W, TAB_H};
		for (int i = 0; i < optionApply(menu); i++) {
			const float y = TOP - ROW_H - static_cast<float>(i) * (ROW_H + ROW_GAP);
			l.rows.push_back({
				.label = {26.f, y, 52.f, ROW_H},
				.value = {89.f, y, 34.f, ROW_H},
				.lower = {81.f, y, ROW_H, ROW_H},
				.raise = {125.f, y, ROW_H, ROW_H},
			});
		}
		l.apply = {42.f, 9.f, 34.f, 8.f};
		l.back = {84.f, 9.f, 34.f, 8.f};
		break;
	}
	case MenuPage::Confirm:
		l.panel = {38.f, 34.f, 84.f, 32.f};
		l.question = {42.f, 50.f, 76.f, 11.f};
		l.yes = {46.f, 39.f, 30.f, 8.f};
		l.no = {84.f, 39.f, 30.f, 8.f};
		break;
	case MenuPage::Slots: {
		constexpr float ROW_H = 6.f, ROW_STEP = 6.8f, TOP = 82.f, SIDE_X = 90.f, SIDE_W = 58.f;
		l.panel = {8.f, 3.f, 144.f, 93.f};
		l.title = {8.f, 85.f, 144.f, 9.f};
		for (int i = 0; i < slotsBack(menu); i++)
			l.slotRows.push_back({12.f, TOP - ROW_H - static_cast<float>(i) * ROW_STEP, 74.f, ROW_H});
		l.picture = {SIDE_X, 49.4f, SIDE_W, SIDE_W * 9.f / 16.f};
		l.slotName = {SIDE_X, 43.5f, SIDE_W, 5.f};
		l.slotPlace = {SIDE_X, 38.f, SIDE_W, 5.f};
		l.slotTimes = {SIDE_X, 33.f, SIDE_W, 4.5f};
		constexpr float FACE = 13.f, FACE_GAP = (SIDE_W - FACE * PARTY_SIZE) / (PARTY_SIZE - 1);
		for (size_t i = 0; i < l.portraits.size(); i++)
			l.portraits[i] = {SIDE_X + static_cast<float>(i) * (FACE + FACE_GAP), 19.f, FACE, FACE};
		l.notice = {SIDE_X, 13.f, SIDE_W, 5.f};
		l.back = {100.f, 5.f, 38.f, 7.f};
		break;
	}
	case MenuPage::Name:
		l.panel = {28.f, 30.f, 104.f, 40.f};
		l.title = {28.f, 60.f, 104.f, 8.f};
		l.nameField = {34.f, 47.f, 92.f, 9.f};
		l.save = {44.f, 35.f, 32.f, 8.f};
		l.back = {84.f, 35.f, 32.f, 8.f};
		break;
	case MenuPage::Credits:
		l.panel = {18.f, 3.f, 124.f, 94.f};
		l.title = {18.f, 86.f, 124.f, 9.f};
		l.text = {23.f, 14.f, 114.f, 70.f};
		l.back = {64.f, 4.5f, 32.f, 7.5f};
		break;
	}
	return l;
}

MenuHit menuAt(const MainMenu& menu, const MainMenuLayout& layout, float x, float y) {
	switch (menu.page) {
	case MenuPage::Main:
		for (size_t i = 0; i < layout.buttons.size(); i++)
			if (layout.buttons[i].contains(x, y))
				return {static_cast<int>(i), 0};
		break;
	case MenuPage::Options:
		for (size_t i = 0; i < layout.tabs.size(); i++)
			if (layout.tabs[i].contains(x, y))
				return {.tab = static_cast<int>(i)};
		for (size_t i = 0; i < layout.rows.size(); i++) {
			const OptionRowRects& r = layout.rows[i];
			if (r.lower.contains(x, y))
				return {static_cast<int>(i), -1};
			if (r.raise.contains(x, y))
				return {static_cast<int>(i), 1};
			if (r.label.contains(x, y) || r.value.contains(x, y))
				return {static_cast<int>(i), 0};
		}
		if (layout.apply.contains(x, y))
			return {optionApply(menu), 0};
		if (layout.back.contains(x, y))
			return {optionBack(menu), 0};
		break;
	case MenuPage::Confirm:
		if (layout.yes.contains(x, y))
			return {0, 0};
		if (layout.no.contains(x, y))
			return {1, 0};
		break;
	case MenuPage::Slots:
		for (size_t i = 0; i < layout.slotRows.size(); i++)
			if (layout.slotRows[i].contains(x, y))
				return {static_cast<int>(i), 0};
		if (layout.back.contains(x, y))
			return {slotsBack(menu), 0};
		break;
	case MenuPage::Name:
		if (layout.save.contains(x, y))
			return {0, 0};
		if (layout.back.contains(x, y))
			return {1, 0};
		break;
	case MenuPage::Credits:
		return {0, 0}; // a click anywhere goes back
	}
	return {};
}

void menuHover(MainMenu& menu, const MenuHit& hit) {
	if (hit.focus >= 0 && selectable(menu, hit.focus))
		menu.focus = hit.focus;
}

MenuAction menuClick(MainMenu& menu, const MenuHit& hit) {
	if (hit.tab >= 0) {
		openTab(menu, static_cast<OptionTab>(hit.tab));
		return MenuAction::None;
	}
	if (hit.focus < 0 || !selectable(menu, hit.focus))
		return MenuAction::None;
	menu.focus = hit.focus;
	if (hit.step != 0) {
		stepFocused(menu, hit.step);
		return MenuAction::None;
	}
	return enter(menu);
}
