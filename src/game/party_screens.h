#ifndef PARTY_SCREENS_H
#define PARTY_SCREENS_H

// The party's screens (src/game/screen.h; out of main.cpp, plan architecture-game-state): the character's screen
// (plan inventory-screen: its pages, the items dragged on it, the portraits switching whose it is) and the spellbook
// (plan party-ui: the party bar draws it).

#include "character_view.h"
#include "screen.h"
#include "../rules/character.h"
#include "../rules/character_screen.h"
#include "../rules/game_state.h"
#include "../world/tables.h"
#include <functional>
#include <optional>

class CharacterScreen : public Screen {
  public:
	// `select` selects a member as the 1 to 4 keys do (the message line says why one cannot act).
	CharacterScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		std::function<void(int)> select
	);

	// Member `member`'s screen, on the page last shown.
	void open(int member) { member_ = member; }
	// Whose it is; -1 closed.
	[[nodiscard]] int member() const { return member_; }
	// An item on the pointer.
	[[nodiscard]] bool holding() const { return held_.has_value(); }

	[[nodiscard]] bool isOpen() const override { return member_ >= 0; }
	// The item held goes back where it came from.
	void close() override;
	[[nodiscard]] const char* name() const override { return "character"; }
	// Escape and I close it, A shows the Awards page, 1 to 4 (or a portrait) show another's; a click takes up or drops
	// an item, presses a button or raises a skill; the right button identifies an item (plan unidentified-items) and
	// holds its info box; the wheel scrolls the Awards page.
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;

  private:
	void show(CharacterPage page);
	void leftDown(const SDL_Event& event, const ScreenContext& c);
	void leftUp(const SDL_Event& event, const ScreenContext& c, const HeldItem& held);

	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	std::function<void(int)> select_;
	int member_ = -1;
	std::optional<HeldItem> held_; // the item the pointer drags
	CharacterPage page_ = CharacterPage::Inventory; // its page left of the doll (plan character-stats-page)
	int awardsScroll_ = 0; // the Awards page's lines scrolled (plan awards-page)
	CharacterScreenLayout layout_ = characterScreen(page_);
	ItemPictures pictures_{MEDIA_DIR};
	CharacterView view_; // its textures go before the GL context
};

// The spellbook: the party bar draws it; Escape closes it.
class SpellbookScreen : public Screen {
  public:
	void open() { open_ = true; }
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override { open_ = false; }
	[[nodiscard]] const char* name() const override { return "spellbook"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;

  private:
	bool open_ = false;
};

#endif
