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
	return {
		who,
		talkOf(*who),
		shop_.shop(),
		building_,
		faction_ != nullptr ? std::string_view(*faction_) : std::string_view{},
		time_ != nullptr ? time_->minutes : 0.0,
		mapDir_ != nullptr ? mapName(*mapDir_) : std::string_view{}
	};
}

void LinkScreens::openBuilding(const std::string& id) {
	kind_ = Kind::Building;
	const BuildingRow* row = tables_ != nullptr ? tables_->building(id) : nullptr;
	building_ = row;
	title_ = tables_ != nullptr ? buildingName(*tables_, id) : displayName(id);
	text_ = row != nullptr ? row->text : "Nobody answers the door.";
	people_ = tables_ != nullptr ? tables_->peopleIn(id) : std::vector<const NpcRow*>{};
	// Behind a door keeper (plan kernave-duke): only those who let the party in.
	if (party_ != nullptr)
		std::erase_if(people_, [this](const NpcRow* who) { // nor those who left with the party (plan hirelings)
			return !admitted(talkOf(*who), *party_) || withParty(*party_, who->id) || party_->settled.contains(who->id);
		});
	picked_ = -1;
	page_ = 0;
	scroll_ = 0;
	shown_.reset();
	shop_.setShop(nullptr);
	// A stable with no ride today says so, and no more (plan coach-schedules): not when, nor where to.
	if (row != nullptr && !row->coaches.empty() && todaysCoach() == nullptr)
		text_ = "No coach leaves today.";
	if (people_.size() == 1) // one inside: they greet the party at once (MM's)
		pick(0);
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
	scroll_ = 0; // and their greeting's top
	shown_.reset();
	// A shop on the building screen only: its page takes the full screen (plan village-shops).
	shop_.setShop(
		partyTables_ != nullptr && kind_ == Kind::Building
			? shopOf(*partyTables_, people_[static_cast<size_t>(person)]->id)
			: nullptr
	);
	// The greeting and its gates (plan talk-options): the tongue, a guild's door, the talk file's `needs`.
	if (!ready()) {
		greeting_ = "...";
		setOptions();
		return;
	}
	const Talker who = talker();
	// A pool's line is drawn only for a talk the party gets to hear (the sequence as before plan talk-options).
	const bool heard = who.talk != nullptr && talkAccess(who, *party_) == TalkAccess::Open;
	greeting_ = talkGreeting(who, *party_, *partyTables_, heard && rng_ != nullptr ? rng_->next() : 0);
	setOptions();
}

void LinkScreens::setOptions() {
	if (shop_.isOpen()) { // a shop's page: its tiles, then Back
		options_ = shop_.options();
		return;
	}
	if (picked_ >= 0 && ready())
		choices_ = talkOptions(talker(), *party_, *tables_, *partyTables_, member());
	else // nobody picked yet: Leave alone
		choices_.assign(1, TalkOption{TalkOption::Kind::Leave, {}, "Leave"});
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
		addCoach(choices_, coachOption(*c, mapTitle(Paths::findDir(CONTENT_DIR "maps", c->region)), *party_), *party_);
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

ui::TalkLayout LinkScreens::talkLayout() {
	if (shop_.isOpen())
		return ui::shopLayout(static_cast<int>(options_.size()));
	loadFonts(); // the titles measured in the tiles' font
	std::vector<ui::TalkTitle> titles;
	titles.reserve(options_.size());
	for (const TalkOption& o : choices_)
		titles.push_back(
			{small_.TextWidth(o.title.c_str()), o.icon != TalkOption::Icon::None ? ui::TALK_ICON_WELL : 0.f}
		);
	const ui::TalkLayout l = kind_ == Kind::Talk ? ui::talkBoxLayout(titles, page_)
												 : ui::buildingLayout(static_cast<int>(people_.size()), titles, page_);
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
	return option == ui::TALK_MORE ? nullptr : &choices_[static_cast<size_t>(option)];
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
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
	const auto add = [&](std::string title, std::vector<std::string> names, const Rect& r) { // its place in percent
		out.push_back(
			{std::move(title),
			 std::move(names),
			 true,
			 (r.cx() - area.x) / area.w * 100.f,
			 (area.y + area.h - r.y - r.h / 2) / area.h * 100.f,
			 r.w / area.w * 100.f,
			 r.h / area.h * 100.f}
		);
	};
	if (kind_ == Kind::Travel) {
		const ui::DialogLayout l = promptLayout();
		for (size_t i = 0; i < options_.size(); i++)
			add(options_[i], {i + 1 == options_.size() ? "no" : "yes"}, l.options[i]);
		return out;
	}
	const ui::TalkLayout l = talkLayout();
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
	if (shop_.isOpen()) { // a shop's page: Back to the talk, else that page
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
	switch (done.then) {
	case TalkAct::Then::Show:
		shown_ = picked;
		said_ = done.said;
		scroll_ = 0;
		break;
	case TalkAct::Then::Trade:
		shop_.openFirst();
		break;
	case TalkAct::Then::Leave:
		kind_ = Kind::None;
		return std::nullopt;
	case TalkAct::Then::Stay:
		break;
	}
	setOptions();
	return std::nullopt;
}

int LinkScreens::member() const { return selected_ != nullptr ? std::max(*selected_, 0) : 0; }

ShopDeal LinkScreens::deal() const {
	const NpcRow* keeper = picked_ >= 0 ? people_[static_cast<size_t>(picked_)] : nullptr;
	const Tongue tongue = keeper != nullptr && ready() ? tongueOf(talkAccess(talker(), *party_)) : Tongue::Shared;
	const int reputation = party_ != nullptr && faction_ != nullptr ? reputationPrice(*party_, *faction_) : 0;
	return {tables_, partyTables_, party_, member(), keeper, tongue, reputation};
}

std::optional<Trip> LinkScreens::take(const SDL_Event& event, const ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		const auto leave = static_cast<int>(options_.size()) - 1; // Leave, No, a shop page's Back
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
		static_cast<void>(shop_.wheel(talkLayout(), p.x, p.y, event.wheel.y, deal()));
		return std::nullopt;
	}
	if (event.type == SDL_EVENT_MOUSE_WHEEL && kind_ != Kind::Travel) {
		const ui::TalkLayout l = talkLayout();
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
	const ui::TalkLayout l = talkLayout();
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

LinkScreens::TextLines LinkScreens::textLines(const Rect& field) const {
	const std::string& text = person() == nullptr ? text_ : shown_ ? said_ : greeting_;
	const float width = field.w - 2 * ui::TALK_TEXT_PAD - ui::TALK_TEXT_MARK_W;
	TextLines out;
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

ui::TalkTextView LinkScreens::textView(const Rect& field, const TextLines& text) const {
	return ui::talkTextView(field, person() != nullptr, text.paragraph, scroll_);
}

// A line a turn of the wheel, down below 0, clamped at both ends.
void LinkScreens::scrollText(const ui::TalkLayout& l, float wheel) {
	const ui::TalkTextView view = textView(l.text, textLines(l.text));
	scroll_ = std::clamp(view.first + (wheel < 0.f ? 1 : -1), 0, view.lastFirst);
}

void LinkScreens::drawText(const Rect& field) {
	const ui::Color ink = ui::palette().ink, dim = ui::palette().inkDim;
	const float x = field.x + ui::TALK_TEXT_PAD;
	if (const NpcRow* p = person()) { // the name does not scroll
		const std::string heading = p->name + ", " + p->role;
		ui::text(heading_, x, field.y + field.h - ui::TALK_HEADING_Y, heading.c_str(), dim);
	}
	const TextLines text = textLines(field);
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
		ui::texturedRect(ui::iconWell(tile, ui::TALK_ICON_INSET), id, {1.f, 1.f, 1.f});
}

// Centred beside the icon; what a purse too short cannot pay in red (TalkOption::redFrom).
void LinkScreens::drawTileTitle(const Rect& tile, const std::string& title, const TalkOption* option, bool shown) {
	const ui::Palette& palette = ui::palette();
	const bool enabled = option == nullptr || option->enabled;
	const ui::Color ink = shown ? ui::ORNAMENT_WHITE : enabled ? palette.ink : palette.inkDim;
	const float well = option != nullptr && option->icon != TalkOption::Icon::None ? ui::TALK_ICON_WELL : 0.f;
	const Rect rest = {tile.x + well, tile.y, tile.w - well, tile.h};
	const size_t red = option != nullptr ? std::min(option->redFrom, title.size()) : title.size();
	const std::string plain = title.substr(0, red);
	const float x = rest.cx() - small_.TextWidth(title.c_str()) / 2;
	ui::textMiddle(small_, x, rest.cy(), plain.c_str(), ink);
	if (red < title.size())
		ui::textMiddle(
			small_,
			x + small_.TextWidth(plain.c_str()),
			rest.cy(),
			title.substr(red).c_str(),
			palette.inkRed
		);
}

void LinkScreens::drawPeople(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption) {
	if (kind_ == Kind::Talk) { // a box over the view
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
	tiles.reserve(l.options.size());
	const int shown = shownOption();
	for (size_t i = 0; i < l.options.size(); i++) {
		const TalkOption* option = tileOption(l, i);
		const ui::TileStyle style = option != nullptr && !option->enabled ? ui::TileStyle::Disabled
									: shown >= 0 && l.taken[i] == shown	  ? ui::TileStyle::Red
																		  : ui::TileStyle::Linen;
		tiles.push_back(ui::tile(l.options[i], style, static_cast<int>(i) == hoveredOption, false));
		if (option != nullptr)
			drawTileIcon(tiles.back(), *option);
		if (option != nullptr && static_cast<int>(i) == hoveredOption && party_ != nullptr)
			if (const std::string info =
					lessonInfo(*partyTables_, party_->members[static_cast<size_t>(member())], *option);
				!info.empty())
				ui::info(l.options[i], info);
	}
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	for (size_t i = 0; i < l.people.size(); i++)
		ui::textCenteredIn(small_, l.people[i].label, people_[i]->name.c_str(), ui::palette().ink);
	drawText(l.text);
	for (size_t i = 0; i < tiles.size(); i++)
		drawTileTitle(tiles[i], tileTitle(l, i), tileOption(l, i), shown >= 0 && l.taken[i] == shown);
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
	else if (const ui::TalkLayout l = talkLayout(); shop_.isOpen() && party_ != nullptr && picked_ >= 0)
		shop_.draw(
			l,
			ui::talkOptionAt(l, x, y),
			x,
			y,
			deal(),
			{&titleFont_, &heading_, &body_, &small_, title_, portrait(people_[static_cast<size_t>(picked_)]->portrait)}
		);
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
