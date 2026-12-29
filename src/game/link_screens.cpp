#include "../rules/fort_page.h"
#include "../rules/reputation.h"
#include "../rules/quests.h"
#include "link_screens.h"

#include "../render/gl/gl_includes.h"
#include "../core/paths.h"
#include "../rules/hirelings.h"
#include "../rules/inventory.h"
#include "../rules/travel.h"
#include "../world/calendar.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>
#include <string_view>

using ui::Rect;

void LinkScreens::setPeople(const Tables* tables, const std::map<std::string, Talk>* talk) {
	tables_ = tables;
	talk_ = talk;
}

void LinkScreens::setParty(Party* party, const PartyTables* tables, const int* selected, Rng* rng) {
	party_ = party;
	partyTables_ = tables;
	selected_ = selected;
	rng_ = rng;
}

const Talk* LinkScreens::talkOf(const NpcRow& person) const {
	if (talk_ == nullptr)
		return nullptr;
	const auto it = talk_->find(person.talk);
	return it == talk_->end() ? nullptr : &it->second;
}

bool LinkScreens::ready() const { return party_ != nullptr && partyTables_ != nullptr && tables_ != nullptr; }

Talker LinkScreens::talker() const {
	const NpcRow* who = people_[static_cast<size_t>(picked_)];
	FortDesk fort = fortDesk_ ? fortDesk_() : FortDesk{};
	fort.plot = plot_;
	return {
		who,
		talkOf(*who),
		shop_.shop(),
		tables_ != nullptr ? servicesOf(*tables_, building_, *who) : nullptr,
		faction_ != nullptr ? std::string_view(*faction_) : std::string_view{},
		time_ != nullptr ? time_->minutes : 0.0,
		mapDir_ != nullptr ? mapName(*mapDir_) : std::string{},
		tax_ != nullptr ? *tax_ : 0,
		bountyPlace_,
		building_ != nullptr ? building_->id : std::string{},
		fort
	};
}

void LinkScreens::openBuilding(const std::string& id) {
	kind_ = Kind::Building;
	ui::message({}); // the door's "Space to enter": they are inside
	const BuildingRow* row = tables_ != nullptr ? tables_->building(id) : nullptr;
	building_ = row;
	title_ = tables_ != nullptr ? buildingName(*tables_, id) : displayName(id);
	people_ = tables_ == nullptr  ? std::vector<const NpcRow*>{}
			  : party_ != nullptr ? peopleAt(*tables_, *party_, id)
								  : tables_->peopleIn(id);
	if (const std::string keeper = craftsman_ ? craftsman_(id) : std::string{}; !keeper.empty()) {
		const NpcRow* who = tables_ != nullptr ? tables_->npc(keeper) : nullptr;
		people_ = who != nullptr ? std::vector{who} : std::vector<const NpcRow*>{};
	}
	// Behind a door keeper (plan kernave-duke): only those who let the party in.
	if (party_ != nullptr)
		std::erase_if(people_, [this](const NpcRow* who) { // nor those who left with the party (plan hirelings)
			return !admitted(talkOf(*who), *party_) || withParty(*party_, who->id) || party_->settled.contains(who->id);
		});
	picked_ = -1;
	page_ = 0;
	scroll_ = 0;
	menu_ = TalkMenu::Main;
	shown_.reset();
	shop_.setShop(nullptr);
	text_.clear(); // a stable with a ride today: its button says it
	if (row != nullptr && !row->text.empty())
		text_ = row->text;
	else if (row == nullptr || row->coaches.empty())
		text_ = "Nobody seems to be home.";
	else if (todaysCoach() == nullptr) // it says so, and no more (plan coach-schedules): not when, nor where to
		text_ = "No coach leaves today.";
	if (!people_.empty()) { // the first one; no greeting by itself, but a few (plan building-screen)
		pick(0);
		greeted_ = greetsFirst(talker(), *party_);
	}
	setOptions();
}

void LinkScreens::openTalk(const NpcRow& person) {
	kind_ = Kind::Talk;
	building_ = nullptr;
	title_ = person.name;
	text_.clear();
	people_ = {&person};
	pick(0);
	setOptions();
}

void LinkScreens::openQuest(const NpcRow& person, const std::string& quest) {
	openTalk(person);
	const auto tile = std::ranges::find_if(choices_, [&](const TalkOption& o) {
		return o.kind == TalkOption::Kind::Quest && o.id == quest;
	});
	if (tile != choices_.end())
		static_cast<void>(chooseTalk(static_cast<int>(tile - choices_.begin())));
}

void LinkScreens::askTravel(const Trip& trip, const std::string& place) {
	kind_ = Kind::Travel;
	answer_ = nullptr;
	trip_ = trip;
	title_ = "Travel";
	text_ = travelQuestion(party_ != nullptr ? *party_ : Party{}, place, trip.days);
	people_.clear();
	picked_ = -1;
	shown_.reset();
	shop_.setShop(nullptr);
	options_ = {"Yes", "No"};
}

void LinkScreens::ask(std::string title, std::string question, std::function<void()> yes) {
	askWhich(std::move(title), std::move(question), {"Yes"}, "No", [yes = std::move(yes)](int) { yes(); });
}

void LinkScreens::askWhich(
	std::string title,
	std::string question,
	std::vector<std::string> options,
	std::string none,
	std::function<void(int)> pick
) {
	askTravel({}, {});
	title_ = std::move(title);
	text_ = std::move(question);
	options_ = std::move(options);
	options_.push_back(std::move(none));
	answer_ = std::move(pick);
}

void LinkScreens::pick(int person) {
	picked_ = person;
	page_ = 0; // another person: their first page (plan talk-tiles-fit)
	menu_ = TalkMenu::Main;
	greeted_ = true;
	scroll_ = 0; // and their greeting's top
	shown_.reset();
	// A shop on the building screen only: its page takes the full screen (plan village-shops).
	shop_.setShop(
		partyTables_ != nullptr && kind_ == Kind::Building
			? shopOf(*partyTables_, people_[static_cast<size_t>(person)]->id)
			: nullptr
	);
	// The greeting and its gates (plan talk-options): the tongue, a guild's door, the talk file's `needs`.
	greeting_ = "...";
	if (!ready()) {
		setOptions();
		return;
	}
	const Talker who = talker();
	// A pool's line is drawn only for a talk the party gets to hear (the sequence as before plan talk-options).
	const bool heard = who.talk != nullptr && talkAccess(who, *party_) == TalkAccess::Open;
	greetingPick_ = heard && rng_ != nullptr ? rng_->next() : 0;
	setOptions();
}

void LinkScreens::setOptions() {
	if (shop_.isOpen()) { // a shop's page: its tiles, then Back
		options_ = shop_.options();
		return;
	}
	if (picked_ >= 0 && ready()) {
		const Talker who = talker();
		greeting_ = talkGreeting(who, *party_, *partyTables_, greetingPick_, member());
		if (who.talk != nullptr && !who.talk->bounty.region.empty() && time_ != nullptr) // plan monthly-bounties
			offerBounty(*partyTables_, *party_, who.talk->bounty.region, time_->day());
		choices_ = talkOptions(who, *party_, *tables_, *partyTables_, member(), menu_);
		menuText_ = isFortMenu(menu_) ? fortText(who, *party_, *tables_, *partyTables_, menu_) : std::string{};
	} else // nobody picked yet: Leave alone
		choices_.assign(1, TalkOption{TalkOption::Kind::Leave, {}, "Leave"});
	if (menu_ == TalkMenu::Main)
		addCoaches();
	options_.clear();
	for (const TalkOption& o : choices_)
		options_.push_back(o.title);
}

const CoachRoute* LinkScreens::todaysCoach() const {
	if (building_ == nullptr || party_ == nullptr || time_ == nullptr)
		return nullptr;
	const CoachRoute* c = coachOn(building_->coaches, weekdayOf(time_->day()));
	const auto done = [this](const std::string& quest) { return questDone(*party_, quest); };
	return c != nullptr && wayOpen(c->needs, done) ? c : nullptr;
}

void LinkScreens::addCoaches() {
	if (const CoachRoute* c = todaysCoach())
		addCoach(choices_, coachOption(*c, mapTitle(Paths::findDir(CONTENT_DIR "maps", c->region)), *party_));
}

const char* LinkScreens::shown() const {
	switch (kind_) {
	case Kind::Building:
		return "building";
	case Kind::Talk:
		return "talk";
	case Kind::Travel:
		return answer_ ? "ask" : "travel";
	case Kind::None:
		break;
	}
	return "";
}

const NpcRow* LinkScreens::person() const {
	return open() && picked_ >= 0 ? people_[static_cast<size_t>(picked_)] : nullptr;
}

std::string LinkScreens::topic() const {
	if (shop_.isOpen())
		return shop_.topic();
	return person() != nullptr && shown_ ? shown_->id : std::string{};
}

int LinkScreens::shownOption() const {
	if (!shown_)
		return -1;
	const auto it = std::ranges::find(choices_, *shown_);
	return it == choices_.end() ? -1 : static_cast<int>(it - choices_.begin());
}

int LinkScreens::talkPage() const { return open() && kind_ != Kind::Travel && !shop_.isOpen() ? page_ + 1 : 0; }

int LinkScreens::talkPages() const { return talkPage() > 0 ? pages_ : 0; }

int LinkScreens::talkScroll() const { return talkPage() > 0 ? scroll_ : 0; }

void LinkScreens::loadFonts() { ui::ensureScreenFonts(titleFont_, heading_, body_, small_, 8.f, fontGeneration_); }

ui::TalkLayout LinkScreens::talkLayout(int resX, int resY) {
	loadFonts(); // the titles measured in the tiles' font
	if (kind_ == Kind::Building)
		return buildingLayout(ui::screenArea(resX, resY));
	std::vector<ui::TalkTitle> titles;
	titles.reserve(options_.size());
	for (const TalkOption& o : choices_)
		titles.push_back(
			{small_.TextWidth(o.title.c_str()), o.icon != TalkOption::Icon::None ? ui::TALK_ICON_WELL : 0.f}
		);
	const ui::TalkLayout l = ui::talkBoxLayout(titles, page_);
	page_ = l.tilePage;
	pages_ = l.tilePages;
	return l;
}

std::string LinkScreens::tileTitle(const ui::TalkLayout& l, size_t tile) const {
	const int option = l.taken[tile];
	return option == ui::TALK_MORE ? std::format("More ({}/{})", l.tilePage + 1, l.tilePages)
								   : options_[static_cast<size_t>(option)];
}

const TalkOption* LinkScreens::tileOption(const ui::TalkLayout& l, size_t tile) const {
	const int option = l.taken[tile];
	return option == ui::TALK_MORE || shop_.isOpen() ? nullptr : &choices_[static_cast<size_t>(option)];
}

namespace {

// A talk option's names for a script (plan scenario-click-tile): its id, or for a service its kind, and with what it is
// before them (`topic:steam`, `service:steam`), where two have the same.
std::vector<std::string> tileNames(const TalkOption& option) {
	using Kind = TalkOption::Kind;
	const auto known = [&option](const char* kind) {
		return std::vector<std::string>{option.id, std::string(kind) + ":" + option.id};
	};
	const auto service = [](const char* name) {
		return std::vector<std::string>{name, std::string("service:") + name};
	};
	switch (option.kind) {
	case Kind::Topic:
		return known("topic");
	case Kind::Quest:
		return known("quest");
	case Kind::Bounty:
		return {"bounty", "bounty:" + option.id};
	case Kind::Learn:
		return known("learn");
	case Kind::Skill:
		return known("skill");
	case Kind::Rank:
		return known("rank");
	case Kind::Cure:
		return service("cure");
	case Kind::Heal:
		return service("heal");
	case Kind::Donate:
		return service("donate");
	case Kind::Steam:
		return service("steam");
	case Kind::Train:
		return service("train");
	case Kind::Hire:
		return service("hire");
	case Kind::Trade:
		return service("trade");
	case Kind::Food:
		return service("food");
	case Kind::Bed:
		return service("bed");
	case Kind::Coach:
		return service("coach");
	case Kind::Fort: // plan fort-buildings
		return service("buildings");
	case Kind::Plot:
		return known("plot");
	case Kind::Order:
		return known("order");
	case Kind::AskPullDown:
		return service("pull");
	case Kind::PullDown:
		return {"yes"};
	case Kind::Taxes:
		return service("taxes");
	case Kind::Storage:
		return service("storage");
	case Kind::Rest:
		return service("rest");
	case Kind::LearnMenu:
		return {"learn"};
	case Kind::Back:
		return {"back"};
	case Kind::Leave:
		return {"leave"};
	}
	return {};
}

} // namespace

std::vector<script::Tile> LinkScreens::tiles(int windowW, int windowH) {
	std::vector<script::Tile> out;
	if (!open())
		return out;
	const auto add = [&](std::string title, std::vector<std::string> names, const Rect& r) {
		out.push_back(screenTile(std::move(title), std::move(names), r, windowW, windowH));
	};
	if (kind_ == Kind::Travel) {
		const ui::DialogLayout l = promptLayout();
		for (size_t i = 0; i < options_.size(); i++)
			add(options_[i], {i + 1 == options_.size() ? "no" : "yes"}, l.options[i]);
		return out;
	}
	const ui::TalkLayout l = talkLayout(windowW, windowH);
	if (shop_.isOpen()) {
		for (size_t i = 0; i < options_.size(); i++)
			add(options_[i], {options_[i], "page:" + options_[i]}, l.options[i]);
		return out;
	}
	if (kind_ == Kind::Building)
		for (size_t i = 0; i < people_.size(); i++)
			add(people_[i]->name, {people_[i]->id, "person:" + people_[i]->id}, l.people[i].face);
	for (size_t tile = 0; tile < l.taken.size(); tile++) {
		const TalkOption* option = tileOption(l, tile);
		add(tileTitle(l, tile),
			option != nullptr ? tileNames(*option) : std::vector<std::string>{script::TILE_MORE},
			l.options[tile]);
	}
	for (size_t i = 0; i < choices_.size(); i++)
		if (!std::ranges::contains(l.taken, static_cast<int>(i)))
			out.push_back({choices_[i].title, tileNames(choices_[i]), false});
	if (menu_ == TalkMenu::Main && picked_ >= 0 && ready()) // the lessons behind "Learn skills"
		for (const TalkOption& o : talkOptions(talker(), *party_, *tables_, *partyTables_, member(), TalkMenu::Learn))
			if (o.kind != TalkOption::Kind::Back && o.kind != TalkOption::Kind::Leave)
				out.push_back({o.title, tileNames(o), false});
	return out;
}

ui::DialogLayout LinkScreens::promptLayout() const {
	return ui::dialogLayout(false, static_cast<int>(options_.size()));
}

std::optional<Trip> LinkScreens::choose(int option) {
	if (kind_ == Kind::Travel) {
		kind_ = Kind::None;
		if (const std::function<void(int)> answer = std::exchange(answer_, nullptr)) {
			if (option >= 0 && option < static_cast<int>(options_.size()) - 1)
				answer(option);
			return std::nullopt;
		}
		if (option == 0)
			return trip_;
		return std::nullopt;
	}
	if (shop_.isOpen()) { // a shop's page: Leave, Back to the talk, else that page
		if (option == static_cast<int>(options_.size()) - 1) {
			kind_ = Kind::None;
			return std::nullopt;
		}
		shop_.choose(option);
		setOptions();
		return std::nullopt;
	}
	return chooseTalk(option);
}

// A talk's tile: the rules take it (act, talk_options.h), this shows what they did.
std::optional<Trip> LinkScreens::chooseTalk(int option) {
	const int last = static_cast<int>(choices_.size()) - 1;
	const TalkOption picked = choices_[static_cast<size_t>(std::clamp(option, 0, last))];
	if (picked.kind == TalkOption::Kind::Coach) { // the fare is taken on arrival (makeJourney)
		const CoachRoute* ride = todaysCoach();
		if (!picked.enabled || ride == nullptr)
			return std::nullopt;
		kind_ = Kind::None;
		return coachTrip(*ride);
	}
	if (picked.kind == TalkOption::Kind::Leave || picked_ < 0 || !ready()) {
		kind_ = Kind::None;
		return std::nullopt;
	}
	// The selected one learns, trains (plan knowledge-per-person).
	const TalkAct done = act(picked, talker(), *party_, *tables_, *partyTables_, member(), [](const ItemRow& item) {
		return itemCellsOf(item, MEDIA_DIR);
	});
	if (!done.message.empty())
		ui::message(done.message);
	if (done.minutes > 0.0 && passTime_)
		passTime_(done.minutes);
	if (!done.built.empty() && built_)
		built_(done.built);
	return tookTile(picked, done);
}

void LinkScreens::toMenu(TalkMenu menu) {
	menu_ = menu;
	shown_.reset();
	greeted_ = false;
	page_ = 0;
	scroll_ = 0;
}

std::optional<Trip> LinkScreens::tookTile(const TalkOption& picked, const TalkAct& done) {
	switch (done.then) {
	case TalkAct::Then::Show:
		shown_ = picked;
		said_ = done.said;
		scroll_ = 0;
		break;
	case TalkAct::Then::Trade:
		shop_.openFirst();
		break;
	case TalkAct::Then::Learn:
		toMenu(TalkMenu::Learn);
		break;
	case TalkAct::Then::Back:
		toMenu(menuBefore(menu_));
		break;
	case TalkAct::Then::Menu: // plan fort-buildings
		plot_ = done.plot;
		toMenu(done.menu);
		if (!done.said.empty()) { // what the steward says of the order
			shown_ = picked;
			said_ = done.said;
		}
		break;
	case TalkAct::Then::Storage:
		kind_ = Kind::None;
		if (storage_)
			storage_();
		return std::nullopt;
	case TalkAct::Then::Leave:
		kind_ = Kind::None;
		return std::nullopt;
	case TalkAct::Then::Stay:
		break;
	}
	setOptions();
	return std::nullopt;
}

bool LinkScreens::inSubmenu() const { return shop_.isOpen() || menu_ != TalkMenu::Main; }

int LinkScreens::member() const { return selected_ != nullptr ? std::max(*selected_, 0) : 0; }

ShopDeal LinkScreens::deal() const {
	const NpcRow* keeper = picked_ >= 0 ? people_[static_cast<size_t>(picked_)] : nullptr;
	const Tongue tongue = keeper != nullptr && ready() ? tongueOf(talkAccess(talker(), *party_)) : Tongue::Shared;
	const int reputation = party_ != nullptr && faction_ != nullptr ? reputationPrice(*party_, *faction_) : 0;
	return {tables_, partyTables_, party_, member(), keeper, tongue, reputation};
}

std::optional<Trip> LinkScreens::take(const SDL_Event& event, const ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		// Leave, No; in a submenu the Back before it (plan building-screen)
		const auto leave = static_cast<int>(options_.size()) - (inSubmenu() ? 2 : 1);
		const SDL_Scancode key = event.key.scancode;
		if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4 && kind_ != Kind::Travel && select_) {
			select_(static_cast<int>(key - SDL_SCANCODE_1)); // who trades (plan village-shops)
			setOptions(); // or learns: their class's skills, their price (plan skill-teachers)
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
	if (event.type == SDL_EVENT_MOUSE_WHEEL && shop_.isOpen()) { // plan magic-expert-effects: the next shelf
		const ui::Point p = c.screenPoint(event.wheel.mouse_x, event.wheel.mouse_y);
		static_cast<void>(shop_.wheel(talkLayout(c.resX, c.resY), p.x, p.y, event.wheel.y, deal()));
		return std::nullopt;
	}
	if (event.type == SDL_EVENT_MOUSE_WHEEL && kind_ != Kind::Travel) {
		const ui::TalkLayout l = talkLayout(c.resX, c.resY);
		const ui::Point p = c.screenPoint(event.wheel.mouse_x, event.wheel.mouse_y);
		if (event.wheel.y == 0.f)
			return std::nullopt;
		if (l.tilePages > 1 && l.tiles.contains(p.x, p.y)) // down: the next page (plan talk-tiles-fit)
			page_ = (l.tilePage + (event.wheel.y < 0.f ? 1 : l.tilePages - 1)) % l.tilePages;
		else if (l.text.contains(p.x, p.y))
			scrollText(l, event.wheel.y);
		return std::nullopt;
	}
	if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN || event.button.button != SDL_BUTTON_LEFT)
		return std::nullopt;
	ui::releaseInfo();
	if (kind_ != Kind::Travel && select_) { // the party bar's portraits pick who trades (plan village-shops)
		const ui::Point bar = c.barPoint(event.button.x, event.button.y);
		if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0) {
			select_(slot);
			setOptions();
			return std::nullopt;
		}
	}
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	if (kind_ == Kind::Travel) {
		if (const int option = ui::dialogOptionAt(promptLayout(), p.x, p.y); option >= 0)
			return choose(option);
		return std::nullopt;
	}
	const ui::TalkLayout l = talkLayout(c.resX, c.resY);
	if (const int tile = ui::talkOptionAt(l, p.x, p.y);
		tile >= 0 && l.taken[static_cast<size_t>(tile)] == ui::TALK_MORE) {
		page_ = (l.tilePage + 1) % l.tilePages; // the next page, the last back to the first (plan talk-tiles-fit)
		return std::nullopt;
	}
	if (shop_.isOpen()) {
		if (shop_.click(l, p.x, p.y, deal()))
			return std::nullopt;
		if (const int option = ui::talkOptionAt(l, p.x, p.y); option >= 0)
			return choose(option);
		return std::nullopt;
	}
	const int tile = ui::talkOptionAt(l, p.x, p.y);
	if (const int person = ui::talkPersonAt(l, p.x, p.y); person >= 0 && kind_ == Kind::Building)
		pick(person);
	else if (tile >= 0)
		return choose(l.taken[static_cast<size_t>(tile)]);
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

const std::string& LinkScreens::shownText() const {
	static const std::string NO_TEXT, NOTHING_LEFT = NOTHING_TO_TEACH;
	if (person() == nullptr)
		return text_;
	if (shown_)
		return said_;
	if (isFortMenu(menu_)) // plan fort-buildings
		return menuText_;
	if (menu_ == TalkMenu::Learn) // Back and Leave alone: every lesson learned, or not for their class
		return choices_.size() <= 2 ? NOTHING_LEFT : NO_TEXT;
	return greeted_ ? greeting_ : NO_TEXT;
}

LinkScreens::TextLines LinkScreens::textLines(float width) const {
	const std::string& text = shownText();
	TextLines out;
	if (text.empty())
		return out;
	bool paragraph = false;
	size_t at = 0;
	while (at <= text.size()) { // a paragraph a '\n'
		const size_t end = std::min(text.find('\n', at), text.size());
		for (std::string& line : ui::wrap(small_, text.substr(at, end - at), width)) {
			out.lines.push_back(std::move(line));
			out.paragraph.push_back(paragraph);
			paragraph = false;
		}
		paragraph = true;
		at = end + 1;
	}
	return out;
}

float LinkScreens::textWidth(const ui::TalkLayout& l) const {
	return kind_ == Kind::Building ? ui::textBoxWrap(l.picture)
								   : l.text.w - 2 * ui::TALK_TEXT_PAD - ui::TALK_TEXT_MARK_W;
}

std::string LinkScreens::textHeading() const {
	const NpcRow* p = person();
	return p != nullptr ? p->name + ", " + p->role : std::string{};
}

ui::TalkTextView LinkScreens::textView(const Rect& field, const TextLines& text) const {
	return ui::talkTextView(field, person() != nullptr, text.paragraph, scroll_);
}

// A line a turn of the wheel, down below 0, clamped at both ends.
void LinkScreens::scrollText(const ui::TalkLayout& l, float wheel) {
	const ui::TalkTextView view = textView(l.text, textLines(textWidth(l)));
	scroll_ = std::clamp(view.first + (wheel < 0.f ? 1 : -1), 0, view.lastFirst);
}

void LinkScreens::drawText(const ui::TalkLayout& l) {
	const Rect& field = l.text;
	const ui::Color ink = ui::palette().ink, dim = ui::palette().inkDim;
	const float x = field.x + ui::TALK_TEXT_PAD;
	if (const std::string heading = textHeading(); !heading.empty()) { // the name does not scroll
		ui::text(heading_, x, field.y + field.h - ui::TALK_HEADING_Y, heading.c_str(), dim);
	}
	const TextLines text = textLines(textWidth(l));
	const ui::TalkTextView view = textView(field, text);
	scroll_ = view.first; // the field grew or the text shrank: not past its end
	for (size_t i = 0; i < view.ys.size(); i++)
		ui::text(small_, x, view.ys[i], text.lines[static_cast<size_t>(view.first) + i].c_str(), ink);
	// More lines above or below: a mark at the field's right edge (as the Awards page's).
	const float markX = field.x + field.w - ui::TALK_TEXT_PAD;
	if (view.above)
		ui::text(small_, markX, view.ys.front(), "^", dim);
	if (view.below)
		ui::text(small_, markX, view.ys.back(), "v", dim);
}

void LinkScreens::drawPrompt(const ui::DialogLayout& l, int hovered) {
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
	const std::vector<std::string> lines = ui::wrap(body_, text_, l.text.w - 6.f);
	// One line as it stood; a second (short of food: plan coach) moves both up into the field.
	float y = l.text.y + l.text.h - 7.f + 2.2f * static_cast<float>(lines.size() - 1);
	for (const std::string& line : lines) {
		ui::textCentered(body_, l.text.cx(), y, line.c_str(), ui::palette().ink);
		y -= 5.f;
	}
	for (size_t i = 0; i < tiles.size(); i++)
		ui::textCenteredIn(body_, tiles[i], options_[i].c_str(), i == 0 ? ui::ORNAMENT_WHITE : ui::palette().ink);
}

void LinkScreens::drawTileIcon(const Rect& tile, const TalkOption& option) {
	if (option.icon == TalkOption::Icon::None)
		return;
	const char* name = option.icon == TalkOption::Icon::Quest ? "quest" : "coin";
	if (const int id = icons_.texture(name, !option.enabled); id != 0)
		ui::texturedRect( // as large in a slimmer button
			{tile.x + ui::TALK_ICON_INSET, tile.cy() - ui::TALK_ICON / 2, ui::TALK_ICON, ui::TALK_ICON},
			id,
			{1.f, 1.f, 1.f}
		);
}

// Centred beside the icon, on a building's button in two lines when it is long; what a purse too short cannot pay in
// red (TalkOption::redFrom).
void LinkScreens::drawTileTitle(const Rect& tile, const std::string& title, const TalkOption* option, bool shown) {
	const ui::Palette& palette = ui::palette();
	const bool enabled = option == nullptr || option->enabled;
	const ui::Color ink = shown ? ui::ORNAMENT_WHITE : enabled ? palette.ink : palette.inkDim;
	const float well = option != nullptr && option->icon != TalkOption::Icon::None ? ui::TALK_ICON_WELL : 0.f;
	const Rect rest = {tile.x + well, tile.y, tile.w - well, tile.h};
	const size_t red = option != nullptr ? std::min(option->redFrom, title.size()) : title.size();
	const std::vector<std::string> lines = kind_ == Kind::Building
											   ? ui::wrap(small_, title, rest.w - 2 * ui::TALK_TILE_PAD)
											   : std::vector<std::string>{title};
	float y = rest.cy() + ui::BUTTON_LINE * static_cast<float>(lines.size() - 1) / 2;
	size_t from = 0; // the line's first letter in the title
	for (const std::string& line : lines) {
		from = std::min(title.find(line, from), title.size());
		const size_t split = std::clamp(red, from, from + line.size()) - from;
		const std::string plain = line.substr(0, split);
		const float x = rest.cx() - small_.TextWidth(line.c_str()) / 2;
		ui::textMiddle(small_, x, y, plain.c_str(), ink);
		if (split < line.size())
			ui::textMiddle(small_, x + small_.TextWidth(plain.c_str()), y, line.substr(split).c_str(), palette.inkRed);
		from += line.size();
		y -= ui::BUTTON_LINE;
	}
}

void LinkScreens::drawFaces(const ui::TalkLayout& l, int hoveredPerson) {
	for (size_t i = 0; i < l.people.size(); i++) {
		const ui::PersonCard& card = l.people[i];
		const NpcRow& p = cardPerson(i);
		if (const int id = portrait(p.portrait); id != 0)
			ui::texturedRect(card.face, id, {1.f, 1.f, 1.f});
		else
			ui::field(card.face, 1.f);
		const bool picked = &p == person() && kind_ == Kind::Building;
		ui::strokeRect(card.face, picked ? ui::ORNAMENT_RED : ui::WOOD, 1.f, picked ? 2.f : 1.5f);
		ui::field(card.label, 1.f);
		if (static_cast<int>(i) == hoveredPerson) {
			ui::hoverFill(card.label);
			ui::info(card.face, p.info);
		}
	}
}

void LinkScreens::drawTiles(const ui::TalkLayout& l, int hoveredOption) {
	const int shown = shop_.isOpen() ? shop_.shownOption() : shownOption();
	std::vector<Rect> tiles;
	tiles.reserve(l.options.size());
	for (size_t i = 0; i < l.options.size(); i++) {
		const TalkOption* option = tileOption(l, i);
		const ui::TileStyle style = option != nullptr && !option->enabled ? ui::TileStyle::Disabled
									: shown >= 0 && l.taken[i] == shown	  ? ui::TileStyle::Red
																		  : ui::TileStyle::Linen;
		tiles.push_back(ui::tile(l.options[i], style, static_cast<int>(i) == hoveredOption, false));
		if (option == nullptr)
			continue;
		drawTileIcon(tiles.back(), *option);
		if (static_cast<int>(i) == hoveredOption && party_ != nullptr)
			if (const std::string info =
					lessonInfo(*partyTables_, party_->members[static_cast<size_t>(member())], *option);
				!info.empty())
				ui::info(l.options[i], info);
	}
	ui::beginText();
	for (size_t i = 0; i < tiles.size(); i++)
		drawTileTitle(tiles[i], tileTitle(l, i), tileOption(l, i), shown >= 0 && l.taken[i] == shown);
	ui::beginShapes();
}

// The walker's talk box: over the view.
void LinkScreens::drawTalkBox(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption) {
	ui::fillRect({l.page.x + 1.f, l.page.y - 1.2f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.4f);
	ui::panel(l.page, 1.f);
	ui::ornamentBand(l.band);
	const Rect label = titleLabel(titleFont_, l.title, title_);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	drawFaces(l, hoveredPerson);
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	for (size_t i = 0; i < l.people.size(); i++)
		ui::textCenteredIn(small_, l.people[i].label, people_[i]->name.c_str(), ui::palette().ink);
	drawText(l);
	ui::beginShapes();
	drawTiles(l, hoveredOption);
}

void LinkScreens::draw(const ScreenContext& c) {
	if (!open())
		return;
	loadFonts();
	glDisable(GL_DEPTH_TEST);
	float x = -1.f, y = -1.f;
	if (const std::optional<ui::Point> mouse = c.pointerAt()) {
		const ui::Point p = c.screenPoint(mouse->x, mouse->y);
		x = p.x;
		y = p.y;
	}
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	if (kind_ == Kind::Travel || kind_ == Kind::Talk) // a box over the view: the view darkened, not the bar
		ui::fillRect(ui::screenArea(c.resX, c.resY), ui::BLACK, ui::BLACK, kind_ == Kind::Travel ? 0.45f : 0.3f);
	if (kind_ == Kind::Travel)
		drawPrompt(promptLayout(), ui::dialogOptionAt(promptLayout(), x, y));
	else {
		const ui::TalkLayout l = talkLayout(c.resX, c.resY);
		const int hoveredPerson = ui::talkPersonAt(l, x, y), hoveredOption = ui::talkOptionAt(l, x, y);
		if (kind_ == Kind::Talk)
			drawTalkBox(l, hoveredPerson, hoveredOption);
		else
			drawBuilding(l, hoveredPerson, hoveredOption, {x, y});
	}
	ui::beginShapes();
	ui::drawInfo(small_);
	ui::endScreen();
}

bool LinkScreens::handle(const SDL_Event& event, ScreenContext& c) {
	if (std::optional<Trip> chosen = take(event, c))
		c.trip = chosen;
	return true;
}
