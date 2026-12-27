#ifndef PARTY_SCREENS_H
#define PARTY_SCREENS_H

// The party's screens (src/game/screen.h; out of main.cpp, plan architecture-game-state): the character's screen
// (plan inventory-screen: its pages, the items dragged on it, the portraits switching whose it is) and the spellbook
// (plan party-ui: the party bar draws it).

#include "action_sounds.h"
#include "character_view.h"
#include "spellbook_view.h"
#include "../rules/spellbook_page.h"
#include "screen.h"
#include "../rules/character.h"
#include "../rules/character_screen.h"
#include "../rules/game_state.h"
#include "../world/tables_fwd.h"
#include "../world/monster_row.h"
#include <functional>
#include <optional>

class CharacterScreen : public Screen {
  public:
	// `select` selects a member as the 1 to 4 keys do (the message line says why one cannot act); `sounds` (plan
	// action-sounds) outlives it; `read` casts a member's scroll (plan spell-scrolls), the screen closed.
	CharacterScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		const ActionSounds& sounds,
		std::function<void(int)> select,
		std::function<void(int, const ItemRow&)> read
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
	[[nodiscard]] bool needsPointer() const override {
		return true;
	} // also in free look (plan inventory-free-look-pointer)
	[[nodiscard]] bool ownsInfo() const override { return true; }

  private:
	void show(CharacterPage page);
	void leftDown(const SDL_Event& event, const ScreenContext& c);
	void take(const ui::Point& p); // the item under the pointer, if any
	void leftUp(const SDL_Event& event, const ScreenContext& c, const HeldItem& held);

	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	const ActionSounds& sounds_;
	std::function<void(int)> select_;
	std::function<void(int, const ItemRow&)> read_;
	int member_ = -1;
	std::optional<HeldItem> held_; // the item the pointer drags
	CharacterPage page_ = CharacterPage::Inventory; // its page left of the doll (plan character-stats-page)
	int awardsScroll_ = 0; // the Awards page's lines scrolled (plan awards-page)
	CharacterScreenLayout layout_ = characterScreen(page_);
	ItemPictures pictures_{MEDIA_DIR};
	CharacterView view_; // its textures go before the GL context
};

// The spellbook (plan magic-normal-spells, design.md Magic): the selected character's book, one school at a time
// (src/rules/spellbook_page.h, drawn by spellbook_view.h). A click on a spell picks it (`pick`: the exploration casts
// it, or aims it at a monster or a portrait) and closes the book; after the Quick spell button it sets the quick spell
// instead, as Z on a hovered spell does; a bookmark shows its school. 1 to 4 (or a portrait) show another's book;
// Escape, C or Close close it.
class SpellbookScreen : public Screen {
  public:
	SpellbookScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		const ActionSounds& sounds,
		std::function<void(int)> select,
		std::function<void(const SpellRow&)> pick
	);
	void open() {
		open_ = true;
		sounds_.play({ActionEvent::Kind::OpenSpellbook});
	}
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override {
		open_ = false;
		setting_ = false;
	}
	[[nodiscard]] const char* name() const override { return "spellbook"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }
	[[nodiscard]] bool ownsInfo() const override { return true; }

  private:
	[[nodiscard]] Character* shown() const; // the selected one's book; null: no one
	[[nodiscard]] int& tab(); // the school shown in the shown one's book
	void click(const ScreenContext& c, float x, float y);
	// The spell of a slot of the shown school, if the shown one knows it.
	[[nodiscard]] const SpellRow* spellAt(int slot);
	void setQuick(const SpellRow& spell);
	// What a window point is on, in the shown book.
	[[nodiscard]] SpellbookHit hitAt(const ScreenContext& c, float x, float y);

	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	const ActionSounds& sounds_;
	std::function<void(int)> select_;
	std::function<void(const SpellRow&)> pick_;
	bool open_ = false;
	bool setting_ = false; // the Quick spell button pressed: the next spell clicked is set
	std::array<int, PARTY_SIZE> tabs_{}; // per character: the school its book shows
	SpellbookView view_;
};

#endif
