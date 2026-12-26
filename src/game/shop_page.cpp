#include "shop_page.h"

#include "item_info_view.h"
#include "../render/ui_draw.h"
#include "../world/people_row.h"
#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <utility>

ui::Rect titleLabel(Font& font, const ui::Rect& strip, const std::string& title) {
	const float w = font.TextWidth(title.c_str()) + 8.f;
	return {strip.cx() - w / 2, strip.y, w, strip.h};
}

namespace {

const char* pageTitle(int page) {
	constexpr std::array<const char*, 5> TITLES = {"", "Buy", "Sell", "Identify", "Repair"};
	return TITLES[static_cast<size_t>(page)];
}

} // namespace

void ShopPage::setShop(const ShopRow* shop) {
	shop_ = shop;
	page_ = Page::None;
	tiles_.clear();
	if (shop_ == nullptr)
		return;
	if (!shop_->stock.empty())
		tiles_.push_back(Page::Buy);
	if (std::ranges::contains(shop_->buys, true))
		tiles_.push_back(Page::Sell);
	if (shop_->identify > 0)
		tiles_.push_back(Page::Identify);
	if (shop_->repair > 0) // plan repair-skill
		tiles_.push_back(Page::Repair);
}

void ShopPage::openFirst() {
	if (!tiles_.empty())
		page_ = tiles_.front();
}

std::vector<std::string> ShopPage::options() const {
	std::vector<std::string> options;
	options.reserve(tiles_.size() + 1);
	for (const Page p : tiles_)
		options.emplace_back(pageTitle(static_cast<int>(p)));
	options.emplace_back("Back");
	return options;
}

void ShopPage::choose(int option) {
	const Page before = page_;
	page_ = option >= static_cast<int>(tiles_.size()) ? Page::None : tiles_[static_cast<size_t>(option)];
	shelf_ = page_ == Page::Buy && before == Page::Buy ? shelf_ + 1 : 0; // Buy again: the next shelf
}

std::string ShopPage::topic() const {
	if (page_ == Page::None)
		return {};
	const std::string title = pageTitle(static_cast<int>(page_));
	return {static_cast<char>(title[0] + ('a' - 'A')) + title.substr(1)}; // buy, sell, identify, repair
}

ui::FieldGrid ShopPage::grid(const ui::TalkLayout& l) const {
	return page_ == Page::Buy ? ui::fieldGrid(l.text, SHELF_WIDTH, SHELF_HEIGHT, SHELF_WIDTH)
							  : ui::fieldGrid(l.text, GRID_WIDTH, GRID_HEIGHT, SHELF_WIDTH);
}

ShopPage::Shelf ShopPage::shelfShown(const ShopDeal& deal) {
	Shelf s;
	s.wares = shelf(*deal.tables, *shop_, *deal.party, [this](const ItemRow& row) { return cells_.cells(row); });
	for (const Ware& w : s.wares)
		s.of = std::max(s.of, w.page + 1);
	s.shown = shelf_ = (shelf_ % s.of + s.of) % s.of;
	std::erase_if(s.wares, [&](const Ware& w) { return w.page != s.shown; });
	return s;
}

bool ShopPage::wheel(const ui::TalkLayout& l, float x, float y, float notches, const ShopDeal& deal) {
	if (page_ != Page::Buy || notches == 0.f || !grid(l).grid.contains(x, y))
		return false;
	shelf_ += notches < 0.f ? 1 : -1;
	static_cast<void>(shelfShown(deal)); // wrapped round
	return true;
}

bool ShopPage::click(const ui::TalkLayout& l, float x, float y, const ShopDeal& deal) {
	const auto cell = ui::fieldCellAt(grid(l), x, y);
	if (!cell)
		return false;
	if (shop_ == nullptr || deal.party == nullptr || deal.tables == nullptr)
		return true;
	const auto [cx, cy] = *cell;
	const PriceTerms terms = priceTerms(
		deal.party->members[static_cast<size_t>(deal.member)],
		deal.tongue,
		deal.reputation
	);
	Trade done;
	if (page_ == Page::Buy) {
		const Shelf shelved = shelfShown(deal);
		if (const Ware* w = wareAt(shelved.wares, cx, cy))
			done = buyWare(*deal.partyTables, *deal.tables, *shop_, *deal.party, deal.member, *w, terms);
	} else if (page_ == Page::Sell)
		done = sell(*deal.tables, *shop_, *deal.party, deal.member, cx, cy, terms);
	else if (page_ == Page::Identify)
		done = identifyFor(*deal.tables, *shop_, *deal.party, deal.member, cx, cy);
	else if (page_ == Page::Repair)
		done = repairFor(*deal.tables, *shop_, *deal.party, deal.member, cx, cy, terms);
	if (!done.message.empty())
		ui::message(done.message);
	return true;
}

namespace {

// The grid: the skin's grid picture, or lines when it has none (`setts` false).
void drawGrid(const ui::FieldGrid& g, bool setts) {
	if (setts)
		return;
	ui::fillRect(g.grid, ui::BLACK, ui::BLACK, 0.12f);
	for (int i = 1; i < g.cols; i++) {
		const float lx = g.grid.x + static_cast<float>(i) * g.cell;
		ui::line(lx, g.grid.y, lx, g.grid.y + g.grid.h, ui::palette().rule, 1.f, 1.f);
	}
	for (int i = 1; i < g.rows; i++) {
		const float ly = g.grid.y + static_cast<float>(i) * g.cell;
		ui::line(g.grid.x, ly, g.grid.x + g.grid.w, ly, ui::palette().rule, 1.f, 1.f);
	}
}

} // namespace

void ShopPage::draw(
	const ui::TalkLayout& l,
	int hoveredOption,
	float x,
	float y,
	const ShopDeal& deal,
	const ShopLook& look
) {
	const Character& c = deal.party->members[static_cast<size_t>(deal.member)];
	const NpcRow& keeper = *deal.keeper;
	const Tables& tables = *deal.tables;
	const bool understood = deal.tongue == Tongue::Shared;
	ui::ornamentBand(l.band);
	const ui::Rect label = titleLabel(*look.title, l.title, look.screenTitle);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	const ui::PersonCard& card = l.people[0];
	if (look.portrait != 0)
		ui::texturedRect(card.face, look.portrait, {1.f, 1.f, 1.f});
	else
		ui::field(card.face, 1.f);
	ui::strokeRect(card.face, ui::WOOD, 1.f, 1.5f);
	ui::field(card.label, 1.f);
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	const ui::FieldGrid g = grid(l);
	const bool setts = ui::gridPicture(g.grid);
	drawGrid(g, setts);
	// The items: the wares, or the pack's (dim: what this shop does not buy, or cannot identify).
	std::string heading;
	std::vector<std::pair<ui::Rect, std::string>> counts; // a ware's "x3"
	const PriceTerms terms = priceTerms(c, deal.tongue, deal.reputation);
	std::optional<Item> pointed; // its info box, drawn last
	const auto item = [&](const Item& it, const ItemRow& row, const ui::Rect& r, bool dim, const std::string& about) {
		const bool hovered = r.contains(x, y);
		if (hovered) {
			ui::hoverFill(r);
			heading = about;
			pointed = it;
		}
		icons_.draw(row, r, dim ? 0.55f : 1.f, it.broken ? ItemIcons::BROKEN_TINT : ItemIcons::WHOLE);
		if (hovered && setts)
			ui::strokeRect(r, ui::palette().ink, 0.6f, 1.5f);
		if (!it.identified)
			ItemIcons::unknownMark(r, *look.small);
	};
	if (page_ == Page::Buy) {
		const Shelf shelved = shelfShown(deal);
		for (const Ware& w : shelved.wares) {
			const ui::Rect r = ui::fieldCells(g, w.x, w.y, w.cells.w, w.cells.h);
			item(
				w.item,
				*w.row,
				r,
				false,
				std::format("{}: {} gold, {} left", itemName(tables, w.item), warePrice(tables, w, terms), w.left)
			);
			if (w.left > 1)
				counts.emplace_back(r, std::format("x{}", w.left));
		}
		if (heading.empty() && shelved.of > 1) // plan magic-expert-effects
			heading = std::format(
				"Shelf {} of {}: Buy shows the next{}",
				shelved.shown + 1,
				shelved.of,
				understood ? "" : std::format(" ({} % dearer)", FOREIGN_MARKUP)
			);
		if (heading.empty()) // no shared tongue (plan languages): the heading says why the prices are worse
			heading = understood
						  ? std::format("{}'s wares: a click buys one for {}", keeper.name, c.name)
						  : std::format("{}'s wares: {} % dearer, no shared tongue", keeper.name, FOREIGN_MARKUP);
	} else {
		for (const PlacedItem& placed : c.inventory.items()) {
			const ItemRow* row = tables.item(placed.item.id);
			if (row == nullptr)
				continue;
			const std::string name = itemName(tables, placed.item);
			const ui::Rect r = ui::fieldCells(g, placed.x, placed.y, placed.cells.w, placed.cells.h);
			if (page_ == Page::Sell) {
				const std::optional<int> price = salePrice(tables, *shop_, placed.item, terms);
				item(
					placed.item,
					*row,
					r,
					!price,
					price ? std::format("{}: sells for {} gold", name, *price)
						  : std::format("{}: {} does not buy it", name, keeper.name)
				);
			} else if (page_ == Page::Repair) { // plan repair-skill
				const bool can = placed.item.broken && mends(tables, *shop_, placed.item);
				const std::string about = !placed.item.broken ? name + ": not broken"
										  : can				  ? std::format(
														"{}: mended for {} gold",
														name,
														repairFee(tables, *shop_, placed.item, terms)
													)
												: std::format("{}: {} cannot mend it", name, keeper.name);
				item(placed.item, *row, r, !can, about);
			} else {
				const bool can = !placed.item.identified && identifies(tables, *shop_, placed.item);
				const std::string about = placed.item.identified ? name + ": known"
										  : can ? std::format("{}: identified for {} gold", name, shop_->identify)
												: std::format("{}: {} cannot tell what it is", name, keeper.name);
				item(placed.item, *row, r, !can, about);
			}
		}
		if (heading.empty())
			heading = std::format(
				"{}'s pack: a click {}",
				c.name,
				page_ == Page::Repair ? std::string("mends a broken item")
				: page_ != Page::Sell ? std::format("identifies one for {} gold", shop_->identify)
				: understood		  ? "sells an item"
									  : std::format("sells, {} % cheaper: no shared tongue", FOREIGN_MARKUP)
			);
	}
	ui::strokeRect(g.grid, ui::WOOD, 1.f, 1.5f);
	const std::vector<std::string> titles = options();
	std::vector<ui::Rect> tiles;
	tiles.reserve(titles.size());
	const auto shown = static_cast<int>(std::ranges::find(tiles_, page_) - tiles_.begin());
	for (size_t i = 0; i < titles.size(); i++)
		tiles.push_back(
			ui::tile(
				l.options[i],
				static_cast<int>(i) == shown ? ui::TileStyle::Red : ui::TileStyle::Linen,
				static_cast<int>(i) == hoveredOption,
				false
			)
		);
	ui::beginText();
	ui::textCenteredIn(*look.title, label, look.screenTitle.c_str(), ui::palette().ink);
	ui::textCenteredIn(*look.small, card.label, keeper.name.c_str(), ui::palette().ink);
	ui::text(*look.heading, g.heading.x, g.heading.y + 1.2f, heading.c_str(), ui::palette().inkDim);
	for (const auto& [r, n] : counts)
		ui::text(*look.small, r.x + 0.4f, r.y + 0.6f, n.c_str(), ui::palette().ink);
	for (size_t i = 0; i < tiles.size(); i++)
		ui::textCenteredIn(
			*look.small,
			tiles[i],
			titles[i].c_str(),
			static_cast<int>(i) == shown ? ui::ORNAMENT_WHITE : ui::palette().ink
		);
	ui::beginShapes();
	if (pointed)
		drawItemInfo(
			infoFonts_,
			icons_,
			cells_,
			tables,
			*pointed,
			itemInfoBox(tables, *deal.partyTables, *pointed, &c)
		);
}
