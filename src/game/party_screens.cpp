#include "party_screens.h"
#include "../rules/bounties.h"
#include "../rules/reputation.h"
#include "../rules/magic.h"
#include "../rules/spellbook_page.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include <format>
#include <algorithm>
#include <string>
#include <utility>

CharacterScreen::CharacterScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	const ActionSounds& sounds,
	std::function<void(int)> select,
	std::function<void(int, const ItemRow&)> read
)
	: tables_(tables), partyTables_(partyTables), game_(game), sounds_(sounds), select_(std::move(select)),
	  read_(std::move(read)) {}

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
		awardsScroll_ = awardsPage(
							layout_,
							partyTables_,
							game_.party,
							member_,
							awardsScroll_ - static_cast<int>(event.wheel.y),
							view_.awardSplit(),
							bountyLog(tables_, game_.party)
		)
							.scroll;
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && left)
		leftDown(event, c);
	else if (held_ && event.type == SDL_EVENT_MOUSE_BUTTON_UP && left)
		leftUp(event, c, *held_);
	else if (!held_ && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && right) {
		// A right-click on an item mends it when broken (plan repair-skill), else identifies it (plan
		// unidentified-items), then shows its info box while held (plan right-click-info).
		const ui::Point p = c.screenPoint(event.button.x, event.button.y);
		std::string text = repairAt(tables_, partyTables_, game_.party, member_, layout_, pictures_, p.x, p.y);
		if (text.empty())
			text = identifyAt(tables_, partyTables_, game_.party, member_, layout_, pictures_, p.x, p.y);
		if (!text.empty())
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
			take(p); // the doll's
	} else if (!held_)
		take(p);
}

void CharacterScreen::take(const ui::Point& p) {
	held_ = pickUp(tables_, game_.party, member_, layout_, pictures_, p.x, p.y);
	if (held_)
		sounds_.play({ActionEvent::Kind::PickUp});
}

// The item held dropped where the pointer is: the grid, the doll, a portrait.
void CharacterScreen::leftUp(const SDL_Event& event, const ScreenContext& c, const HeldItem& held) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	const int portrait = ui::portraitAt(c.barLayout(), bar.x, bar.y);
	const DropTarget target = dropTarget(
		layout_,
		tables_,
		game_.party.members[static_cast<size_t>(member_)],
		held,
		p.x,
		p.y,
		portrait,
		&pictures_
	);
	const Dropped dropped =
		drop(tables_, partyTables_, game_.party, member_, held, target, pictures_, game_.brewRng, game_.time.minutes);
	if (!dropped.text.empty())
		ui::message(dropped.text);
	sounds_.play(dropped.event);
	held_.reset();
	if (dropped.scroll != nullptr) { // plan spell-scrolls: cast, or aimed, in the view
		const int reader = member_;
		close();
		read_(reader, *dropped.scroll);
	}
}

void CharacterScreen::draw(const ScreenContext& c) {
	CharacterViewFrame frame{&tables_, &partyTables_, &game_.party, member_, page_, held_ ? &*held_ : nullptr};
	frame.awardsScroll = awardsScroll_;
	frame.pointer = c.pointerAt().has_value(); // also in free look: the screen has the pointer
	frame.pictures = &pictures_;
	frame.now = game_.time.minutes;
	frame.reputation = reputationText(tables_, game_.party, game_.faction); // plan reputation
	const ui::Point p = c.screenPoint(c.mouse.x, c.mouse.y);
	frame.x = p.x;
	frame.y = p.y;
	view_.draw(frame, c.resX, c.resY);
}

// --- The spellbook (plan magic-normal-spells) ---

SpellbookScreen::SpellbookScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	const ActionSounds& sounds,
	std::function<void(int)> select,
	std::function<void(const SpellRow&)> pick
)
	: tables_(tables), partyTables_(partyTables), game_(game), sounds_(sounds), select_(std::move(select)),
	  pick_(std::move(pick)) {}

Character* SpellbookScreen::shown() const {
	const int s = game_.selected;
	return s >= 0 && s < PARTY_SIZE ? &game_.party.members[static_cast<size_t>(s)] : nullptr;
}

int& SpellbookScreen::tab() { return tabs_[static_cast<size_t>(std::clamp(game_.selected, 0, PARTY_SIZE - 1))]; }

namespace {

std::vector<Skill> schoolsOf(const PartyTables& partyTables, const Character* c) {
	return c != nullptr ? knownSchools(partyTables, *c) : std::vector<Skill>{};
}

} // namespace

const SpellRow* SpellbookScreen::spellAt(int slot) {
	Character* ch = shown();
	const std::vector<Skill> schools = schoolsOf(partyTables_, ch);
	if (schools.empty() || slot < 0)
		return nullptr;
	const int shownTab = std::clamp(tab(), 0, static_cast<int>(schools.size()) - 1);
	const std::vector<const SpellRow*> spells = schoolSpells(tables_, schools[static_cast<size_t>(shownTab)]);
	if (slot >= static_cast<int>(spells.size()) || !knowsSpell(*ch, spells[static_cast<size_t>(slot)]->id))
		return nullptr;
	return spells[static_cast<size_t>(slot)];
}

void SpellbookScreen::setQuick(const SpellRow& spell) {
	Character* ch = shown();
	ch->quickSpell = ch->quickSpell == spell.id ? std::string{} : spell.id;
	ui::message(
		ch->quickSpell.empty() ? std::format("{} has no quick spell", ch->name)
							   : std::format("{}'s quick spell: {} (Z)", ch->name, spell.name)
	);
}

SpellbookHit SpellbookScreen::hitAt(const ScreenContext& c, float x, float y) {
	const ui::Point p = c.screenPoint(x, y);
	const auto tabs = static_cast<int>(schoolsOf(partyTables_, shown()).size());
	return spellbookAt(spellbookLayout(tabs), p.x, p.y);
}

bool SpellbookScreen::handle(const SDL_Event& event, ScreenContext& c) {
	const bool keyDown = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	const SDL_Scancode key = keyDown ? event.key.scancode : SDL_SCANCODE_UNKNOWN;
	const bool button = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
	if (key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_C)
		close();
	else if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
		select_(static_cast<int>(key - SDL_SCANCODE_1));
	else if (key == SDL_SCANCODE_Z) { // the hovered spell becomes the quick spell
		if (const std::optional<ui::Point> at = c.pointerAt()) {
			const SpellbookHit hit = hitAt(c, at->x, at->y);
			if (const SpellRow* s = hit.kind == SpellbookHit::Kind::Spell ? spellAt(hit.index) : nullptr)
				setQuick(*s);
		}
	} else if (button && event.button.button == SDL_BUTTON_LEFT)
		click(c, event.button.x, event.button.y);
	else if (button && event.button.button == SDL_BUTTON_RIGHT)
		ui::holdInfo(); // the info box of what is under the pointer, while held
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
		ui::releaseInfo();
	else
		return false;
	return true;
}

void SpellbookScreen::click(const ScreenContext& c, float x, float y) {
	const ui::Point bar = c.barPoint(x, y);
	if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0) {
		select_(slot); // another's book
		return;
	}
	if (shown() == nullptr)
		return;
	const SpellbookHit hit = hitAt(c, x, y);
	switch (hit.kind) {
	case SpellbookHit::Kind::None:
	case SpellbookHit::Kind::School:
		break;
	case SpellbookHit::Kind::Tab:
		tab() = hit.index;
		break;
	case SpellbookHit::Kind::Quick:
		setting_ = !setting_;
		break;
	case SpellbookHit::Kind::Close:
		close();
		break;
	case SpellbookHit::Kind::Spell:
		if (const SpellRow* s = spellAt(hit.index)) {
			if (setting_) {
				setting_ = false;
				setQuick(*s);
			} else {
				close();
				pick_(*s);
			}
		}
		break;
	}
}

void SpellbookScreen::draw(const ScreenContext& c) {
	SpellbookViewFrame frame{&tables_, &partyTables_, shown(), 0, setting_};
	if (frame.character != nullptr) {
		const auto schools = static_cast<int>(knownSchools(partyTables_, *frame.character).size());
		frame.tab = std::clamp(tab(), 0, std::max(0, schools - 1));
	}
	if (const std::optional<ui::Point> at = c.pointerAt()) {
		const ui::Point p = c.screenPoint(at->x, at->y);
		frame.pointer = true;
		frame.x = p.x;
		frame.y = p.y;
	}
	view_.draw(frame, c.resX, c.resY);
}
