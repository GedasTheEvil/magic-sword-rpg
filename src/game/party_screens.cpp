#include "party_screens.h"
#include <algorithm>
#include <string>
#include <utility>

CharacterScreen::CharacterScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	std::function<void(int)> select
)
	: tables_(tables), partyTables_(partyTables), game_(game), select_(std::move(select)) {}

void CharacterScreen::close() {
	if (held_)
		putBack(game_.party, *held_);
	held_.reset();
	member_ = -1;
}

void CharacterScreen::show(CharacterPage page) {
	page_ = page;
	awardsScroll_ = 0;
	layout_ = characterScreen(page_);
}

bool CharacterScreen::handle(const SDL_Event& event, ScreenContext& c) {
	const bool keyDown = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	const SDL_Scancode key = keyDown ? event.key.scancode : SDL_SCANCODE_UNKNOWN;
	const bool button = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP;
	const bool left = button && event.button.button == SDL_BUTTON_LEFT;
	const bool right = button && event.button.button == SDL_BUTTON_RIGHT;
	if (keyDown && (key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_I))
		close();
	else if (keyDown && key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4) {
		select_(static_cast<int>(key - SDL_SCANCODE_1));
		if (!held_)
			member_ = static_cast<int>(key - SDL_SCANCODE_1);
	} else if (keyDown && key == SDL_SCANCODE_A)
		show(CharacterPage::Awards); // plan awards-page: A while the screen is open
	else if (page_ == CharacterPage::Awards && event.type == SDL_EVENT_MOUSE_WHEEL)
		awardsScroll_ =
			awardsPage(layout_, partyTables_, game_.party, member_, awardsScroll_ - static_cast<int>(event.wheel.y))
				.scroll;
	else if (!c.freeLook && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && left)
		leftDown(event, c);
	else if (held_ && event.type == SDL_EVENT_MOUSE_BUTTON_UP && left)
		leftUp(event, c, *held_);
	else if (!c.freeLook && !held_ && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && right) {
		// A right-click on an item identifies it (plan unidentified-items), then shows its info box while held (plan
		// right-click-info).
		const ui::Point p = c.screenPoint(event.button.x, event.button.y);
		if (const std::string text =
				identifyAt(tables_, partyTables_, game_.party, member_, layout_, pictures_, p.x, p.y);
			!text.empty())
			ui::message(text);
		ui::holdInfo();
	} else
		return false;
	return true;
}

// A portrait shows that character, a button its page, an item is taken up, a skill's row raised.
void CharacterScreen::leftDown(const SDL_Event& event, const ScreenContext& c) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	ui::releaseInfo();
	if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0) {
		select_(slot);
		member_ = slot;
	} else if (const std::optional<ScreenButton> button = buttonAt(layout_, p.x, p.y); button && !held_) {
		// MM7's buttons: Exit closes, the others show their page (plans character-stats-page, character-skills-page,
		// awards-page).
		if (*button == ScreenButton::Exit)
			close();
		else
			show(buttonPage(*button).value_or(CharacterPage::Inventory));
	} else if (page_ == CharacterPage::Skills && !held_) {
		// A skill's row: raised by a level if the points allow it, else the message line says why.
		Character& ch = game_.party.members[static_cast<size_t>(member_)];
		if (const std::optional<Skill> skill = skillRowAt(skillsPage(layout_, partyTables_, ch), p.x, p.y)) {
			if (const std::string why = clickSkill(ch, *skill); !why.empty())
				ui::message(why);
		} else
			held_ = pickUp(tables_, game_.party, member_, layout_, pictures_, p.x, p.y); // the doll's
	} else if (!held_)
		held_ = pickUp(tables_, game_.party, member_, layout_, pictures_, p.x, p.y);
}

// The item held dropped where the pointer is: the grid, the doll, a portrait.
void CharacterScreen::leftUp(const SDL_Event& event, const ScreenContext& c, const HeldItem& held) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	const int portrait = ui::portraitAt(c.barLayout(), bar.x, bar.y);
	const DropTarget target =
		dropTarget(layout_, tables_, game_.party.members[static_cast<size_t>(member_)], held, p.x, p.y, portrait);
	if (const std::string why = drop(tables_, partyTables_, game_.party, member_, held, target, pictures_);
		!why.empty())
		ui::message(why);
	held_.reset();
}

void CharacterScreen::draw(const ScreenContext& c) {
	CharacterViewFrame frame{&tables_, &partyTables_, &game_.party, member_, page_, held_ ? &*held_ : nullptr};
	frame.awardsScroll = awardsScroll_;
	frame.pointer = c.pointer;
	frame.pictures = &pictures_;
	const ui::Point p = c.screenPoint(c.mouse.x, c.mouse.y);
	frame.x = p.x;
	frame.y = p.y;
	view_.draw(frame, c.resX, c.resY);
}

bool SpellbookScreen::handle(const SDL_Event& event, ScreenContext& /*c*/) {
	if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat || event.key.scancode != SDL_SCANCODE_ESCAPE)
		return false;
	open_ = false;
	return true;
}
