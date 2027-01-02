#ifndef KEY_ACTIONS_H
#define KEY_ACTIONS_H

// The exploration's keys (plan exploration-split): one table, key -> action, read by Exploration::handle and the
// scenario runner's use, attack, kill and respawn. The screens' own keys (the character's A, the spellbook's Z) and
// the walk keys held (party_move.h) are not in it. A key has one action; an action may have several keys (Space and
// F use). The debug rows work only while DEBUG_KEYS (on until a release turns it off).

#include <SDL3/SDL_scancode.h>
#include <array>
#include <utility>

enum class Action {
	None,
	Menu, // Escape: an aimed spell dropped, else the main menu (plan main-menu)
	Select1, // 1 to 4: select that one, or the aimed character spell's target
	Select2,
	Select3,
	Select4,
	Use, // a corpse, a villager, a door, a plant, a switch (plan map-links)
	Attack, // Q (plan monster-combat), or the aimed monster spell at the closest
	QuickSpell, // plan magic-normal-spells
	Rest, // plan calendar
	Map, // plans map-screen, cartography
	MinimapIn, // plan minimap-zoom
	MinimapOut,
	TurnMode, // plan turn-mode: on and off
	TurnPass, // plan turn-mode: the acting one waits, or the walk ends
	Spellbook, // open and close
	Notes, // plan party-notes
	Character, // the selected one's screen (plan inventory-screen)
	FreeLook, // plan monster-combat: the mouse turns the view
	QuickSave, // F5 (plan save-load)
	QuickLoad, // F9
	FpsOverlay, // F3 (plan perf-tools): FPS, the passes' times, off
	DebugKill, // the nearest monster killed (plan monster-combat)
	DebugRespawn, // the map's monsters back, its kills forgotten (plan monster-combat)
	DebugHurt, // the selected one loses 3 health (plan portraits)
};

struct KeyBinding {
	SDL_Scancode key;
	Action action;
	bool debug = false;
};

// The debug keys (K, F6, H) work; off for a release.
inline constexpr bool DEBUG_KEYS = true;

inline constexpr auto KEY_BINDINGS = std::to_array<KeyBinding>({
	{SDL_SCANCODE_ESCAPE, Action::Menu},
	{SDL_SCANCODE_1, Action::Select1},
	{SDL_SCANCODE_2, Action::Select2},
	{SDL_SCANCODE_3, Action::Select3},
	{SDL_SCANCODE_4, Action::Select4},
	{SDL_SCANCODE_SPACE, Action::Use},
	{SDL_SCANCODE_F, Action::Use}, // F talks too (plans village-npcs, village-walkers)
	{SDL_SCANCODE_Q, Action::Attack},
	{SDL_SCANCODE_Z, Action::QuickSpell},
	{SDL_SCANCODE_R, Action::Rest},
	{SDL_SCANCODE_M, Action::Map},
	{SDL_SCANCODE_EQUALS, Action::MinimapIn},
	{SDL_SCANCODE_KP_PLUS, Action::MinimapIn},
	{SDL_SCANCODE_MINUS, Action::MinimapOut},
	{SDL_SCANCODE_KP_MINUS, Action::MinimapOut},
	{SDL_SCANCODE_RETURN, Action::TurnMode},
	{SDL_SCANCODE_KP_ENTER, Action::TurnMode},
	{SDL_SCANCODE_B, Action::TurnPass},
	{SDL_SCANCODE_C, Action::Spellbook},
	{SDL_SCANCODE_N, Action::Notes},
	{SDL_SCANCODE_I, Action::Character},
	{SDL_SCANCODE_TAB, Action::FreeLook},
	{SDL_SCANCODE_F3, Action::FpsOverlay},
	{SDL_SCANCODE_F5, Action::QuickSave},
	{SDL_SCANCODE_F9, Action::QuickLoad},
	{SDL_SCANCODE_K, Action::DebugKill, true},
	{SDL_SCANCODE_F6, Action::DebugRespawn, true},
	{SDL_SCANCODE_H, Action::DebugHurt, true},
});

// The key's action; None for a key not in the table, or a debug key while `debugKeys` is off.
constexpr Action actionOf(SDL_Scancode key, bool debugKeys = DEBUG_KEYS) {
	for (const KeyBinding& b : KEY_BINDINGS)
		if (b.key == key)
			return !b.debug || debugKeys ? b.action : Action::None;
	return Action::None;
}

// The action's first key (the scenario runner's use, attack, kill, respawn); SDL_SCANCODE_UNKNOWN: none.
constexpr SDL_Scancode keyOf(Action action) {
	for (const KeyBinding& b : KEY_BINDINGS)
		if (b.action == action)
			return b.key;
	return SDL_SCANCODE_UNKNOWN;
}

// Select1 to Select4: the member 0 to 3; -1 for any other action.
constexpr int memberOf(Action action) {
	const int i = std::to_underlying(action) - std::to_underlying(Action::Select1);
	return i >= 0 && i < 4 ? i : -1;
}

#endif
