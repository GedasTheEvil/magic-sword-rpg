#ifndef SHOP_PAGE_H
#define SHOP_PAGE_H

// A shop's page (plan village-shops; its own file since plan talk-options), behind a keeper's Trade tile on a
// building's screen: its tiles (Buy: the wares on the shelf; Sell, Identify: the selected character's pack), then
// Back. A click on a ware buys it, on an item of the pack sells it or has it identified (src/rules/shops.h). The
// building's screen (link_screens.h) owns it and passes the deal and the look on.

#include "item_icons.h"
#include "item_info_view.h"
#include "../core/dialog_layout.h"
#include "../render/font.h"
#include "../rules/character.h"
#include "../rules/character_screen.h"
#include "../rules/party_names.h"
#include "../rules/shops.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <string>
#include <vector>

// The title on a field label of its own over `strip`: dark text reads on any skin's panel.
[[nodiscard]] ui::Rect titleLabel(Font& font, const ui::Rect& strip, const std::string& title);

// Who deals with the shop: the tables, the party, the trader (`member`), the keeper and the deal's tongue.
struct ShopDeal {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	Party* party = nullptr;
	int member = 0;
	const NpcRow* keeper = nullptr;
	Tongue tongue = Tongue::Shared;
	int reputation = 0; // its faction's percent (reputationPrice, plan reputation)
};

// What the page is drawn with: the screen's fonts.
struct ShopLook {
	Font* heading = nullptr;
	Font* small = nullptr;
};

class ShopPage {
  public:
	// The picked keeper's shop (null: none): its tiles; the page closed.
	void setShop(const ShopRow* shop);
	[[nodiscard]] const ShopRow* shop() const { return shop_; }
	[[nodiscard]] bool isOpen() const { return page_ != Page::None; }
	// Trade taken: its first tile's page.
	void openFirst();
	// The tiles' titles, then Back and Leave (the screen's: it closes itself).
	[[nodiscard]] std::vector<std::string> options() const;
	// A tile taken: its page; Back (the last, or past it) closes the page.
	void choose(int option);
	[[nodiscard]] int shownOption() const; // the page shown's, in options()
	// The page shown, for the scenarios: "buy", "sell", "identify", "repair"; empty: closed.
	[[nodiscard]] std::string topic() const;
	// A click at (x, y) on the canvas: a ware bought, an item sold or identified (the message line says so). False: it
	// is not on the grid.
	bool click(const ui::TalkLayout& l, float x, float y, const ShopDeal& deal);
	// The wheel over the grid (plan magic-expert-effects): the next shelf of wares (down below 0). False: not over it.
	bool wheel(const ui::TalkLayout& l, float x, float y, float notches, const ShopDeal& deal);
	// The field over the picture with its grid, the pointer at (x, y) on the canvas; the bar is the screen's.
	void draw(const ui::TalkLayout& l, float x, float y, const ShopDeal& deal, const ShopLook& look);

  private:
	enum class Page : std::uint8_t { None, Buy, Sell, Identify, Repair };
	Page page_ = Page::None;
	const ShopRow* shop_ = nullptr;
	std::vector<Page> tiles_; // before Back
	int shelf_ = 0; // the shelf of wares shown (Ware::page); past the last: wraps round
	ItemPictures cells_{MEDIA_DIR}; // the items' cells
	ItemIcons icons_;
	ItemInfoFonts infoFonts_;

	[[nodiscard]] ui::FieldGrid grid(const ui::TalkLayout& l) const;
	// The wares of the shelf shown, how many shelves there are.
	struct Shelf {
		std::vector<Ware> wares;
		int shown = 0, of = 1;
	};
	[[nodiscard]] Shelf shelfShown(const ShopDeal& deal);
};

#endif
