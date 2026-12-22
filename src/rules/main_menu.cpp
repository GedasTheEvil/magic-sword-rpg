#include "main_menu.h"
#include "party_tables.h"
#include "../core/utf8.h"
#include <algorithm>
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
		return OPTION_BACK + 1;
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
		menu.focus = 0;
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
		if (menu.focus < OPTION_ROWS) {
			stepOption(menu.settings, static_cast<OptionRow>(menu.focus), 1, menu.sizes);
			return MenuAction::None;
		}
		if (menu.focus == OPTION_BACK) {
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

const char* optionLabel(OptionRow row) {
	switch (row) {
	case OptionRow::EffectsVolume:
		return "Sound volume";
	case OptionRow::MusicVolume:
		return "Music volume";
	case OptionRow::MouseSensitivity:
		return "Mouse sensitivity";
	case OptionRow::InvertMouse:
		return "Invert mouse";
	case OptionRow::AlwaysRun:
		return "Always run";
	case OptionRow::FullScreen:
		return "Full screen";
	case OptionRow::Resolution:
		return "Resolution";
	case OptionRow::Brightness:
		return "Brightness";
	}
	return "";
}

std::string optionValue(const Settings& settings, OptionRow row) {
	switch (row) {
	case OptionRow::EffectsVolume:
		return std::format("{}%", settings.sound.effects);
	case OptionRow::MusicVolume:
		return std::format("{}%", settings.sound.music);
	case OptionRow::MouseSensitivity:
		return std::format("{}%", settings.mouse.sensitivity);
	case OptionRow::InvertMouse:
		return settings.mouse.invertY ? "On" : "Off";
	case OptionRow::AlwaysRun:
		return settings.controls.alwaysRun ? "On" : "Off";
	case OptionRow::FullScreen:
		return settings.display.fullscreen ? "On" : "Off";
	case OptionRow::Resolution:
		return std::format("{} x {}", settings.display.width, settings.display.height);
	case OptionRow::Brightness:
		return std::format("{}%", settings.display.brightness);
	}
	return "";
}

void stepOption(Settings& settings, OptionRow row, int step, const std::vector<WindowSize>& sizes) {
	auto stepped = [step](int& value, int by, int lo, int hi) { value = std::clamp(value + step * by, lo, hi); };
	switch (row) {
	case OptionRow::EffectsVolume:
		stepped(settings.sound.effects, VOLUME_STEP, 0, 100);
		break;
	case OptionRow::MusicVolume:
		stepped(settings.sound.music, VOLUME_STEP, 0, 100);
		break;
	case OptionRow::MouseSensitivity:
		stepped(settings.mouse.sensitivity, SENSITIVITY_STEP, MIN_MOUSE_SENSITIVITY, MAX_MOUSE_SENSITIVITY);
		break;
	case OptionRow::InvertMouse:
		settings.mouse.invertY = !settings.mouse.invertY;
		break;
	case OptionRow::AlwaysRun:
		settings.controls.alwaysRun = !settings.controls.alwaysRun;
		break;
	case OptionRow::FullScreen:
		settings.display.fullscreen = !settings.display.fullscreen;
		break;
	case OptionRow::Resolution: {
		if (sizes.empty())
			break;
		// From the size shown: the next larger (or smaller) in the list, the ends kept.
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
		break;
	}
	case OptionRow::Brightness:
		stepped(settings.display.brightness, BRIGHTNESS_STEP, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
		break;
	}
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
		else if (menu.page == MenuPage::Options && menu.focus >= OPTION_APPLY)
			menu.focus = step > 0 ? 0 : OPTION_ROWS - 1; // Apply and Back side by side under the last row
		else
			menu.focus = ((menu.focus + step) % n + n) % n;
		return MenuAction::None;
	}
	case MenuKey::Left:
	case MenuKey::Right: {
		const int step = key == MenuKey::Right ? 1 : -1;
		if (menu.page == MenuPage::Options && menu.focus < OPTION_ROWS)
			stepOption(menu.settings, static_cast<OptionRow>(menu.focus), step, menu.sizes);
		else if (menu.page == MenuPage::Options)
			menu.focus = step > 0 ? OPTION_BACK : OPTION_APPLY;
		else if (menu.page == MenuPage::Confirm || menu.page == MenuPage::Name)
			menu.focus = step > 0 ? 1 : 0;
		return MenuAction::None;
	}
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
		constexpr float ROW_H = 6.5f, ROW_GAP = 1.2f, TOP = 80.f;
		l.panel = {20.f, 5.f, 120.f, 90.f};
		l.title = {20.f, 84.f, 120.f, 9.f};
		for (int i = 0; i < OPTION_ROWS; i++) {
			const float y = TOP - ROW_H - static_cast<float>(i) * (ROW_H + ROW_GAP);
			l.rows[static_cast<size_t>(i)] = {
				.label = {26.f, y, 52.f, ROW_H},
				.value = {89.f, y, 34.f, ROW_H},
				.lower = {81.f, y, ROW_H, ROW_H},
				.raise = {125.f, y, ROW_H, ROW_H},
			};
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
			return {OPTION_APPLY, 0};
		if (layout.back.contains(x, y))
			return {OPTION_BACK, 0};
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
	if (hit.focus < 0 || !selectable(menu, hit.focus))
		return MenuAction::None;
	menu.focus = hit.focus;
	if (hit.step != 0) {
		stepOption(menu.settings, static_cast<OptionRow>(hit.focus), hit.step, menu.sizes);
		return MenuAction::None;
	}
	return enter(menu);
}
