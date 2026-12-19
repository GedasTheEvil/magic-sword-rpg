#include "link_screens.h"

#include "../render/gl/gl_includes.h"
#include "../core/paths.h"
#include "../rules/knowledge.h"
#include "../rules/quests.h"
#include "../rules/shops.h"
#include <algorithm>
#include <format>
#include <string_view>

namespace {

using ui::Rect;

// The building's picture until it has its own (plan map-links: a stub): a house under the sky, drawn with the parts.
void housePicture(const Rect& r) {
	const ui::Color sky = {0.55f, 0.70f, 0.86f}, skyLow = {0.82f, 0.86f, 0.84f};
	const ui::Color grass = {0.36f, 0.50f, 0.22f}, grassLow = {0.26f, 0.38f, 0.16f};
	const ui::Color wall = {0.80f, 0.70f, 0.52f}, wallLow = {0.66f, 0.56f, 0.40f};
	const ui::Color roof = {0.45f, 0.20f, 0.14f};
	const float groundH = r.h * 0.3f;
	ui::fillRect({r.x, r.y + groundH, r.w, r.h - groundH}, sky, skyLow, 1.f);
	ui::fillRect({r.x, r.y, r.w, groundH}, grass, grassLow, 1.f);
	const Rect house = {r.cx() - r.w * 0.25f, r.y + groundH * 0.6f, r.w * 0.5f, r.h * 0.36f};
	ui::fillRect(house, wall, wallLow, 1.f);
	const float top = house.y + house.h;
	ui::triangle(
		house.x - r.w * 0.05f,
		top,
		house.x + house.w + r.w * 0.05f,
		top,
		house.cx(),
		top + r.h * 0.24f,
		roof,
		1.f
	);
	const Rect door = {house.cx() - house.w * 0.1f, house.y, house.w * 0.2f, house.h * 0.55f};
	ui::fillRect(door, ui::WOOD, ui::WOOD, 1.f);
	ui::fillRect(
		{house.x + house.w * 0.12f, house.y + house.h * 0.45f, house.w * 0.18f, house.h * 0.25f},
		ui::INK,
		ui::INK,
		0.8f
	);
	ui::fillRect(
		{house.x + house.w * 0.7f, house.y + house.h * 0.45f, house.w * 0.18f, house.h * 0.25f},
		ui::INK,
		ui::INK,
		0.8f
	);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

} // namespace

void LinkScreens::setPeople(const Tables* tables, const std::map<std::string, Talk>* talk) {
	tables_ = tables;
	talk_ = talk;
}

void LinkScreens::setParty(Party* party, const PartyTables* tables, const int* selected) {
	party_ = party;
	partyTables_ = tables;
	selected_ = selected;
}

const Talk* LinkScreens::talkOf(const NpcRow& person) const {
	if (talk_ == nullptr)
		return nullptr;
	const auto it = talk_->find(person.talk);
	return it == talk_->end() ? nullptr : &it->second;
}

void LinkScreens::openBuilding(const std::string& id) {
	kind_ = Kind::Building;
	const BuildingRow* row = tables_ != nullptr ? tables_->building(id) : nullptr;
	title_ = row != nullptr ? row->name : displayName(id);
	text_ = row != nullptr ? row->text : "Nobody answers the door.";
	people_ = tables_ != nullptr ? tables_->peopleIn(id) : std::vector<const NpcRow*>{};
	picked_ = -1;
	topic_ = -1;
	page_ = Page::Talk;
	shop_ = nullptr;
	if (people_.size() == 1) // one inside: they greet the party at once (MM's)
		pick(0);
	setOptions();
}

void LinkScreens::openTalk(const NpcRow& person) {
	kind_ = Kind::Talk;
	title_ = person.name;
	text_.clear();
	people_ = {&person};
	page_ = Page::Talk;
	pick(0);
	setOptions();
}

void LinkScreens::askTravel(const Trip& trip) {
	kind_ = Kind::Travel;
	trip_ = trip;
	title_ = "Travel";
	text_ =
		std::format("Travel to {}? It takes {} day{}.", displayName(trip.map), trip.days, trip.days == 1 ? "" : "s");
	people_.clear();
	picked_ = topic_ = -1;
	page_ = Page::Talk;
	shop_ = nullptr;
	options_ = {"Yes", "No"};
}

void LinkScreens::pick(int person) {
	picked_ = person;
	topic_ = -1;
	page_ = Page::Talk;
	// A shop on the building screen only: its page takes the full screen (plan village-shops).
	shop_ = partyTables_ != nullptr && kind_ == Kind::Building
				? shopOf(*partyTables_, people_[static_cast<size_t>(person)]->id)
				: nullptr;
	shopTiles_.clear();
	if (shop_ != nullptr) {
		if (!shop_->stock.empty())
			shopTiles_.push_back(Page::Buy);
		if (std::ranges::contains(shop_->buys, true))
			shopTiles_.push_back(Page::Sell);
		if (shop_->identify > 0)
			shopTiles_.push_back(Page::Identify);
	}
	quests_ = partyTables_ != nullptr ? questsOf(*partyTables_, people_[static_cast<size_t>(person)]->id)
									  : std::vector<const QuestRow*>{};
	const NpcRow& who = *people_[static_cast<size_t>(person)];
	understood_ = party_ == nullptr || understands(*party_, who); // plan languages
	// A guild's keeper turns away a party without one of its members (plan magic-guilds, play-test round 1).
	barred_ = shop_ != nullptr && party_ != nullptr && !admits(*shop_, *party_);
	if (!understood_ || barred_) {
		greeting_ = !understood_ && partyTables_ != nullptr ? notUnderstood(*partyTables_, who) : "Members only.";
		setOptions();
		return;
	}
	const Talk* talk = talkOf(*people_[static_cast<size_t>(person)]);
	greeting_ = talk != nullptr ? talk->greet(rng_.next()) : "...";
	if (talk != nullptr && partyTables_ != nullptr)
		for (const Teaching& t : talk->teaches)
			greeting_ += "\n" + learnOffer(*partyTables_, t.id);
	setOptions();
}

namespace {

const char* pageTitle(int page) {
	constexpr std::array<const char*, 4> TITLES = {"", "Buy", "Sell", "Identify"};
	return TITLES[static_cast<size_t>(page)];
}

} // namespace

void LinkScreens::setOptions() {
	options_.clear();
	if (page_ != Page::Talk) { // a shop's page: its tiles, then Back
		for (const Page p : shopTiles_)
			options_.emplace_back(pageTitle(static_cast<int>(p)));
		options_.emplace_back("Back");
		return;
	}
	if (picked_ >= 0 && !barred_)
		if (const Talk* talk = talkOf(*people_[static_cast<size_t>(picked_)])) {
			if (understood_) { // plan languages: no shared tongue, no talk; trade still
				for (const Topic& t : talk->topics)
					options_.push_back(t.title);
				for (const QuestRow* q : quests_)
					options_.push_back(q->title);
				if (partyTables_ != nullptr)
					for (const Teaching& t : talk->teaches)
						options_.push_back(learnTitle(*partyTables_, t.id));
			}
			if (shop_ != nullptr && !shopTiles_.empty())
				options_.emplace_back("Trade");
			if (shop_ != nullptr && shop_->meal > 0 && party_ != nullptr)
				options_.push_back(foodTitle(*shop_, *party_));
		}
	options_.emplace_back("Leave");
}

const char* LinkScreens::shown() const {
	switch (kind_) {
	case Kind::Building:
		return "building";
	case Kind::Talk:
		return "talk";
	case Kind::Travel:
		return "travel";
	case Kind::None:
		break;
	}
	return "";
}

const NpcRow* LinkScreens::person() const {
	return open() && picked_ >= 0 ? people_[static_cast<size_t>(picked_)] : nullptr;
}

std::string LinkScreens::topic() const {
	const NpcRow* p = person();
	const Talk* talk = p != nullptr ? talkOf(*p) : nullptr;
	if (page_ != Page::Talk) {
		const std::string title = pageTitle(static_cast<int>(page_));
		return {static_cast<char>(title[0] + ('a' - 'A')) + title.substr(1)}; // buy, sell, identify
	}
	if (talk == nullptr || topic_ < 0)
		return {};
	const auto topics = static_cast<int>(talk->topics.size());
	return topic_ < topics ? talk->topics[static_cast<size_t>(topic_)].id
						   : quests_[static_cast<size_t>(topic_ - topics)]->id;
}

ui::TalkLayout LinkScreens::talkLayout() const {
	const auto options = static_cast<int>(options_.size());
	if (page_ != Page::Talk)
		return ui::shopLayout(options);
	return kind_ == Kind::Talk ? ui::talkBoxLayout(options)
							   : ui::buildingLayout(static_cast<int>(people_.size()), options);
}

ui::DialogLayout LinkScreens::promptLayout() const {
	return ui::dialogLayout(false, static_cast<int>(options_.size()));
}

std::optional<Trip> LinkScreens::choose(int option) {
	if (kind_ == Kind::Travel) {
		kind_ = Kind::None;
		if (option == 0)
			return trip_;
		return std::nullopt;
	}
	const int last = static_cast<int>(options_.size()) - 1;
	if (page_ != Page::Talk) { // a shop's page: Back to the talk, else that page
		page_ = option >= last ? Page::Talk : shopTiles_[static_cast<size_t>(option)];
		setOptions();
		return std::nullopt;
	}
	if (option >= last) { // Leave
		kind_ = Kind::None;
		return std::nullopt;
	}
	const Talk* talk = person() != nullptr && !barred_ ? talkOf(*person()) : nullptr;
	if (talk == nullptr)
		return std::nullopt;
	// Not understood (plan languages): no topic, quest or Learn tile, the shop's tiles first.
	const auto topics = understood_ ? static_cast<int>(talk->topics.size()) : 0;
	const int quests = topics + (understood_ ? static_cast<int>(quests_.size()) : 0);
	const int learns = quests + (understood_ ? static_cast<int>(talk->teaches.size()) : 0);
	if (option >= learns && shop_ != nullptr && party_ != nullptr) { // Trade, Buy food (plan village-shops)
		if (option == learns && !shopTiles_.empty())
			page_ = shopTiles_.front();
		else
			ui::message(buyFood(*shop_, *party_).message);
		setOptions();
		return std::nullopt;
	}
	if (option < topics) {
		topic_ = option;
		said_ = talk->topics[static_cast<size_t>(option)].text;
	} else if (option < quests && party_ != nullptr && partyTables_ != nullptr && tables_ != nullptr) {
		const QuestTalk q = talkQuest(
			*tables_,
			*partyTables_,
			*party_,
			selected_ != nullptr ? *selected_ : 0,
			*quests_[static_cast<size_t>(option - topics)],
			[](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); }
		);
		topic_ = option; // plan village-quests
		said_ = q.said;
		if (!q.message.empty())
			ui::message(q.message);
	} else if (option >= quests && party_ != nullptr && partyTables_ != nullptr) { // a Learn tile
		const std::string& id = talk->teaches[static_cast<size_t>(option - quests)].id;
		const int learner = selected_ != nullptr ? *selected_ : 0; // the selected one (plan knowledge-per-person)
		const LearnCheck check = learn(*partyTables_, *party_, learner, id);
		ui::message(learnText(*partyTables_, *party_, learner, id, check));
	}
	return std::nullopt;
}

Tongue LinkScreens::tongue() const { return understood_ ? Tongue::Shared : Tongue::Foreign; }

int LinkScreens::member() const { return selected_ != nullptr ? std::max(*selected_, 0) : 0; }

ui::FieldGrid LinkScreens::shopGrid(const ui::TalkLayout& l) const {
	return page_ == Page::Buy ? ui::fieldGrid(l.text, SHELF_WIDTH, SHELF_HEIGHT, SHELF_WIDTH)
							  : ui::fieldGrid(l.text, GRID_WIDTH, GRID_HEIGHT, SHELF_WIDTH);
}

std::vector<Ware> LinkScreens::wares() {
	return shelf(*tables_, *shop_, *party_, [this](const ItemRow& row) { return cells_.cells(row); });
}

void LinkScreens::trade(int x, int y) {
	if (shop_ == nullptr || party_ == nullptr || tables_ == nullptr)
		return;
	Trade done;
	if (page_ == Page::Buy) {
		const std::vector<Ware> shelved = wares();
		if (const Ware* w = wareAt(shelved, x, y))
			done = buy(*partyTables_, *shop_, *party_, member(), *w->row, w->cells, tongue());
	} else if (page_ == Page::Sell)
		done = sell(*tables_, *shop_, *party_, member(), x, y, tongue());
	else if (page_ == Page::Identify)
		done = identifyFor(*tables_, *shop_, *party_, member(), x, y);
	if (!done.message.empty())
		ui::message(done.message);
}

std::optional<Trip> LinkScreens::take(const SDL_Event& event, const ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		const auto leave = static_cast<int>(options_.size()) - 1; // Leave, No, a shop page's Back
		const SDL_Scancode key = event.key.scancode;
		if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4 && kind_ != Kind::Travel && select_) {
			select_(static_cast<int>(key - SDL_SCANCODE_1)); // who trades (plan village-shops)
			return std::nullopt;
		}
		switch (key) {
		case SDL_SCANCODE_ESCAPE:
		case SDL_SCANCODE_N:
			return choose(leave);
		case SDL_SCANCODE_RETURN:
		case SDL_SCANCODE_KP_ENTER:
		case SDL_SCANCODE_SPACE:
		case SDL_SCANCODE_F:
		case SDL_SCANCODE_Y:
			return choose(kind_ == Kind::Travel ? 0 : leave); // the use key again: done talking
		default:
			return std::nullopt;
		}
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT) {
		ui::holdInfo(); // a portrait's: who they are (plan right-click-info); a ware's, an item's
		return std::nullopt;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT) {
		ui::releaseInfo();
		return std::nullopt;
	}
	if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN || event.button.button != SDL_BUTTON_LEFT)
		return std::nullopt;
	ui::releaseInfo();
	if (kind_ != Kind::Travel && select_) { // the party bar's portraits pick who trades (plan village-shops)
		const ui::Point bar = c.barPoint(event.button.x, event.button.y);
		if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0) {
			select_(slot);
			return std::nullopt;
		}
	}
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	if (kind_ == Kind::Travel) {
		if (const int option = ui::dialogOptionAt(promptLayout(), p.x, p.y); option >= 0)
			return choose(option);
		return std::nullopt;
	}
	const ui::TalkLayout l = talkLayout();
	if (page_ != Page::Talk) {
		if (const auto cell = ui::fieldCellAt(shopGrid(l), p.x, p.y))
			trade(cell->first, cell->second);
		else if (const int option = ui::talkOptionAt(l, p.x, p.y); option >= 0)
			return choose(option);
		return std::nullopt;
	}
	if (const int person = ui::talkPersonAt(l, p.x, p.y); person >= 0 && kind_ == Kind::Building)
		pick(person);
	else if (const int option = ui::talkOptionAt(l, p.x, p.y); option >= 0)
		return choose(option);
	return std::nullopt;
}

int LinkScreens::portrait(const std::string& id) {
	if (const auto it = portraits_.find(id); it != portraits_.end())
		return it->second.ID();
	Texture& t = portraits_[id];
	const std::string path = Paths::find(MEDIA_DIR "textures/npcs", id + ".png");
	if (t.LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
		t.ClampToEdge();
	return t.ID();
}

namespace {

// The title on a field label of its own: dark text reads on any skin's panel.
Rect titleLabel(const Font& font, const Rect& strip, const std::string& title) {
	const float w = font.TextWidth(title.c_str()) + 8.f;
	return {strip.cx() - w / 2, strip.y, w, strip.h};
}

// The text's lines from the field's top: a paragraph a '\n', a blank line between them.
void textLines(Font& font, const Rect& field, const std::string& text, float& y) {
	size_t at = 0;
	while (at <= text.size()) {
		const size_t end = std::min(text.find('\n', at), text.size());
		for (const std::string& line : ui::wrap(font, text.substr(at, end - at), field.w - 6.f)) {
			ui::text(font, field.x + 3.f, y, line.c_str(), ui::palette().ink);
			y -= 4.6f;
		}
		y -= 2.f;
		at = end + 1;
	}
}

} // namespace

void LinkScreens::drawPrompt(const ui::DialogLayout& l, int hovered) {
	const Rect area = {0.f, 0.f, ui::CANVAS_W, ui::CANVAS_H};
	ui::fillRect(area, ui::BLACK, ui::BLACK, 0.45f);
	ui::fillRect({l.page.x + 1.f, l.page.y - 1.2f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.4f);
	ui::panel(l.page, 1.f);
	ui::ornamentBand(l.band);
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	const Rect label = titleLabel(titleFont_, l.title, title_);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	std::vector<Rect> tiles;
	tiles.reserve(l.options.size());
	for (size_t i = 0; i < l.options.size(); i++)
		tiles.push_back(
			ui::tile(
				l.options[i],
				i == 0 ? ui::TileStyle::Red : ui::TileStyle::Linen,
				static_cast<int>(i) == hovered,
				false
			)
		);
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	float y = l.text.y + l.text.h - 7.f;
	for (const std::string& line : ui::wrap(body_, text_, l.text.w - 6.f)) {
		ui::textCentered(body_, l.text.cx(), y, line.c_str(), ui::palette().ink);
		y -= 5.f;
	}
	for (size_t i = 0; i < tiles.size(); i++)
		ui::textCenteredIn(body_, tiles[i], options_[i].c_str(), i == 0 ? ui::ORNAMENT_WHITE : ui::palette().ink);
}

void LinkScreens::drawPeople(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption) {
	if (kind_ == Kind::Talk) { // a box over the view
		const Rect area = {0.f, 0.f, ui::CANVAS_W, ui::CANVAS_H};
		ui::fillRect(area, ui::BLACK, ui::BLACK, 0.3f);
		ui::fillRect({l.page.x + 1.f, l.page.y - 1.2f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.4f);
		ui::panel(l.page, 1.f);
	}
	ui::ornamentBand(l.band);
	const Rect label = titleLabel(titleFont_, l.title, title_);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	if (people_.empty()) // nobody inside: the building's picture where the people would stand
		housePicture({l.page.x + 6.f, l.text.y + l.text.h - 40.f, 54.f, 40.f});
	for (size_t i = 0; i < l.people.size(); i++) {
		const ui::PersonCard& card = l.people[i];
		const NpcRow& p = *people_[i];
		if (const int id = portrait(p.portrait); id != 0)
			ui::texturedRect(card.face, id, {1.f, 1.f, 1.f});
		else
			ui::field(card.face, 1.f);
		const bool picked = static_cast<int>(i) == picked_ && kind_ == Kind::Building;
		ui::strokeRect(card.face, picked ? ui::ORNAMENT_RED : ui::WOOD, 1.f, picked ? 2.f : 1.5f);
		ui::field(card.label, 1.f);
		if (static_cast<int>(i) == hoveredPerson) {
			ui::hoverFill(card.label);
			ui::info(card.face, p.info);
		}
	}
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	std::vector<Rect> tiles;
	tiles.reserve(options_.size());
	const auto leave = static_cast<int>(options_.size()) - 1;
	for (int i = 0; i <= leave; i++)
		tiles.push_back(
			ui::tile(
				l.options[static_cast<size_t>(i)],
				i == topic_ ? ui::TileStyle::Red : ui::TileStyle::Linen,
				i == hoveredOption,
				false
			)
		);
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	for (size_t i = 0; i < l.people.size(); i++)
		ui::textCenteredIn(small_, l.people[i].label, people_[i]->name.c_str(), ui::palette().ink);
	float y = l.text.y + l.text.h - 6.f;
	if (const NpcRow* p = person()) {
		const std::string heading = p->name + ", " + p->role;
		ui::text(heading_, l.text.x + 3.f, y, heading.c_str(), ui::palette().inkDim);
		y -= 6.5f;
		textLines(body_, l.text, topic_ >= 0 ? said_ : greeting_, y);
	} else
		textLines(body_, l.text, text_, y);
	for (int i = 0; i <= leave; i++)
		ui::textCenteredIn(
			small_,
			tiles[static_cast<size_t>(i)],
			options_[static_cast<size_t>(i)].c_str(),
			i == topic_ ? ui::ORNAMENT_WHITE : ui::palette().ink
		);
}

void LinkScreens::drawShop(const ui::TalkLayout& l, int hoveredOption, float x, float y) {
	const Character& c = party_->members[static_cast<size_t>(member())];
	const NpcRow& keeper = *people_[static_cast<size_t>(picked_)];
	ui::ornamentBand(l.band);
	const Rect label = titleLabel(titleFont_, l.title, title_);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	const ui::PersonCard& card = l.people[0];
	if (const int id = portrait(keeper.portrait); id != 0)
		ui::texturedRect(card.face, id, {1.f, 1.f, 1.f});
	else
		ui::field(card.face, 1.f);
	ui::strokeRect(card.face, ui::WOOD, 1.f, 1.5f);
	ui::field(card.label, 1.f);
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	// The grid: the shelf's or the pack's, the skin's grid picture or lines.
	const ui::FieldGrid g = shopGrid(l);
	const bool setts = ui::gridPicture(g.grid);
	if (!setts) {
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
	// The items: the wares, or the pack's (dim: what this shop does not buy, or cannot identify).
	std::string heading;
	std::vector<std::pair<Rect, std::string>> counts; // a ware's "x3"
	const int haggled = haggle(c);
	const auto item = [&](const Item& it, const ItemRow& row, const Rect& r, bool dim, const std::string& about) {
		const bool hovered = r.contains(x, y);
		if (hovered) {
			ui::hoverFill(r);
			heading = about;
			ui::info(r, itemText(*tables_, *partyTables_, it));
		}
		icons_.draw(row, r, dim ? 0.55f : 1.f);
		if (hovered && setts)
			ui::strokeRect(r, ui::palette().ink, 0.6f, 1.5f);
		if (!it.identified)
			ItemIcons::unknownMark(r, small_);
	};
	if (page_ == Page::Buy) {
		for (const Ware& w : wares()) {
			const Rect r = ui::fieldCells(g, w.x, w.y, w.cells.w, w.cells.h);
			item(
				Item{w.row->id},
				*w.row,
				r,
				false,
				std::format("{}: {} gold, {} left", w.row->name, buyPrice(*w.row, haggled, tongue()), w.left)
			);
			if (w.left > 1)
				counts.emplace_back(r, std::format("x{}", w.left));
		}
		if (heading.empty()) // no shared tongue (plan languages): the heading says why the prices are worse
			heading = understood_
						  ? std::format("{}'s wares: a click buys one for {}", keeper.name, c.name)
						  : std::format("{}'s wares: {} % dearer, no shared tongue", keeper.name, FOREIGN_MARKUP);
	} else {
		for (const PlacedItem& placed : c.inventory.items()) {
			const ItemRow* row = tables_->item(placed.item.id);
			if (row == nullptr)
				continue;
			const std::string name = itemName(*tables_, placed.item);
			const Rect r = ui::fieldCells(g, placed.x, placed.y, placed.cells.w, placed.cells.h);
			if (page_ == Page::Sell) {
				const std::optional<int> price = salePrice(*tables_, *shop_, placed.item, haggled, tongue());
				item(
					placed.item,
					*row,
					r,
					!price,
					price ? std::format("{}: sells for {} gold", name, *price)
						  : std::format("{}: {} does not buy it", name, keeper.name)
				);
			} else {
				const bool can = !placed.item.identified && identifies(*tables_, *shop_, placed.item);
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
				page_ != Page::Sell ? std::format("identifies one for {} gold", shop_->identify)
				: understood_		? "sells an item"
									: std::format("sells, {} % cheaper: no shared tongue", FOREIGN_MARKUP)
			);
	}
	ui::strokeRect(g.grid, ui::WOOD, 1.f, 1.5f);
	std::vector<Rect> tiles;
	tiles.reserve(options_.size());
	const auto shown = static_cast<int>(std::ranges::find(shopTiles_, page_) - shopTiles_.begin());
	for (size_t i = 0; i < options_.size(); i++)
		tiles.push_back(
			ui::tile(
				l.options[i],
				static_cast<int>(i) == shown ? ui::TileStyle::Red : ui::TileStyle::Linen,
				static_cast<int>(i) == hoveredOption,
				false
			)
		);
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	ui::textCenteredIn(small_, card.label, keeper.name.c_str(), ui::palette().ink);
	ui::text(heading_, g.heading.x, g.heading.y + 1.2f, heading.c_str(), ui::palette().inkDim);
	for (const auto& [r, n] : counts)
		ui::text(small_, r.x + 0.4f, r.y + 0.6f, n.c_str(), ui::palette().ink);
	for (size_t i = 0; i < tiles.size(); i++)
		ui::textCenteredIn(
			small_,
			tiles[i],
			options_[i].c_str(),
			static_cast<int>(i) == shown ? ui::ORNAMENT_WHITE : ui::palette().ink
		);
}

void LinkScreens::draw(const ScreenContext& c) {
	if (!open())
		return;
	ui::ensureScreenFonts(titleFont_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	float x = -1.f, y = -1.f;
	if (const std::optional<ui::Point> mouse = c.pointerAt()) {
		const ui::Point p = c.screenPoint(mouse->x, mouse->y);
		x = p.x;
		y = p.y;
	}
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	if (kind_ == Kind::Travel)
		drawPrompt(promptLayout(), ui::dialogOptionAt(promptLayout(), x, y));
	else if (const ui::TalkLayout l = talkLayout(); page_ != Page::Talk && shop_ != nullptr && party_ != nullptr)
		drawShop(l, ui::talkOptionAt(l, x, y), x, y);
	else
		drawPeople(l, ui::talkPersonAt(l, x, y), ui::talkOptionAt(l, x, y));
	ui::beginShapes();
	ui::drawInfo(small_);
	ui::endScreen();
}

bool LinkScreens::handle(const SDL_Event& event, ScreenContext& c) {
	if (std::optional<Trip> chosen = take(event, c))
		c.trip = chosen;
	return true;
}
