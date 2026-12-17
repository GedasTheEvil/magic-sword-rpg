#include "link_screens.h"

#include "../render/gl/gl_includes.h"
#include "../core/paths.h"
#include "../rules/knowledge.h"
#include "../rules/quests.h"
#include <algorithm>
#include <format>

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
	if (people_.size() == 1) // one inside: they greet the party at once (MM's)
		pick(0);
	setOptions();
}

void LinkScreens::openTalk(const NpcRow& person) {
	kind_ = Kind::Talk;
	title_ = person.name;
	text_.clear();
	people_ = {&person};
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
	options_ = {"Yes", "No"};
}

void LinkScreens::pick(int person) {
	picked_ = person;
	topic_ = -1;
	quests_ = partyTables_ != nullptr ? questsOf(*partyTables_, people_[static_cast<size_t>(person)]->id)
									  : std::vector<const QuestRow*>{};
	const Talk* talk = talkOf(*people_[static_cast<size_t>(person)]);
	greeting_ = talk != nullptr ? talk->greet(rng_.next()) : "...";
	if (talk != nullptr && partyTables_ != nullptr)
		for (const Teaching& t : talk->teaches)
			greeting_ += "\n" + learnOffer(*partyTables_, t.id);
	setOptions();
}

void LinkScreens::setOptions() {
	options_.clear();
	if (picked_ >= 0)
		if (const Talk* talk = talkOf(*people_[static_cast<size_t>(picked_)])) {
			for (const Topic& t : talk->topics)
				options_.push_back(t.title);
			for (const QuestRow* q : quests_)
				options_.push_back(q->title);
			if (partyTables_ != nullptr)
				for (const Teaching& t : talk->teaches)
					options_.push_back(learnTitle(*partyTables_, t.id));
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
	if (talk == nullptr || topic_ < 0)
		return {};
	const auto topics = static_cast<int>(talk->topics.size());
	return topic_ < topics ? talk->topics[static_cast<size_t>(topic_)].id
						   : quests_[static_cast<size_t>(topic_ - topics)]->id;
}

ui::TalkLayout LinkScreens::talkLayout() const {
	const auto options = static_cast<int>(options_.size());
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
	if (option >= static_cast<int>(options_.size()) - 1) { // Leave
		kind_ = Kind::None;
		return std::nullopt;
	}
	const Talk* talk = person() != nullptr ? talkOf(*person()) : nullptr;
	if (talk == nullptr)
		return std::nullopt;
	const auto topics = static_cast<int>(talk->topics.size());
	const int quests = topics + static_cast<int>(quests_.size());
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

std::optional<Trip> LinkScreens::handle(const SDL_Event& event, int windowW, int windowH) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		const auto leave = static_cast<int>(options_.size()) - 1; // Leave, No
		switch (event.key.scancode) {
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
		ui::holdInfo(); // a portrait's: who they are (plan right-click-info)
		return std::nullopt;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT) {
		ui::releaseInfo();
		return std::nullopt;
	}
	if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN || event.button.button != SDL_BUTTON_LEFT)
		return std::nullopt;
	ui::releaseInfo();
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
	float x = 0.f, y = 0.f;
	ui::toCanvas(area, windowW, windowH, static_cast<int>(event.button.x), static_cast<int>(event.button.y), x, y);
	if (kind_ == Kind::Travel) {
		if (const int option = ui::dialogOptionAt(promptLayout(), x, y); option >= 0)
			return choose(option);
		return std::nullopt;
	}
	const ui::TalkLayout l = talkLayout();
	if (const int person = ui::talkPersonAt(l, x, y); person >= 0 && kind_ == Kind::Building)
		pick(person);
	else if (const int option = ui::talkOptionAt(l, x, y); option >= 0)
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

void LinkScreens::draw(int resX, int resY, std::optional<ui::Point> mouse, int windowW, int windowH) {
	if (!open())
		return;
	ui::ensureScreenFonts(titleFont_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	float x = -1.f, y = -1.f;
	if (mouse) {
		const Rect pointArea = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
		ui::toCanvas(pointArea, windowW, windowH, static_cast<int>(mouse->x), static_cast<int>(mouse->y), x, y);
	}
	ui::beginCanvas(area);
	ui::beginShapes();
	if (kind_ == Kind::Travel)
		drawPrompt(promptLayout(), ui::dialogOptionAt(promptLayout(), x, y));
	else {
		const ui::TalkLayout l = talkLayout();
		drawPeople(l, ui::talkPersonAt(l, x, y), ui::talkOptionAt(l, x, y));
	}
	ui::beginShapes();
	ui::drawInfo(small_);
	ui::endScreen();
}

bool LinkScreens::handle(const SDL_Event& event, ScreenContext& c) {
	if (std::optional<Trip> chosen = handle(event, c.windowW, c.windowH))
		c.trip = chosen;
	return true;
}
