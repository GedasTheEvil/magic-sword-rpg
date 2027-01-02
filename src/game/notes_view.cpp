#include "notes_view.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../rules/notes.h"
#include <SDL3/SDL_mouse.h>
#include <algorithm>
#include <ranges>
#include <string_view>
#include <utility>

NotesScreen::NotesScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::map<std::string, Talk>& talk,
	const GameState& game
)
	: tables_(tables), partyTables_(partyTables), talk_(talk), game_(game) {}

void NotesScreen::open() {
	scroll_ = 0;
	open_ = readsNotes(game_.party);
	if (!open_)
		ui::message(NOTES_UNREAD);
}

NotesLayout NotesScreen::layout() const {
	return notesLayout(
		notesLines(tables_, partyTables_, talk_, game_.party, tab_),
		scroll_,
		[this](const std::string& text, float width) { return ui::wrap(body_, text, width); }
	);
}

bool NotesScreen::handle(const SDL_Event& event, ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
		(event.key.scancode == SDL_SCANCODE_N || event.key.scancode == SDL_SCANCODE_ESCAPE))
		close();
	else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
		scroll_ -= static_cast<int>(event.wheel.y);
		scroll_ = layout().scroll;
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
		leftClick(c.screenPoint(event.button.x, event.button.y));
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT)
		ui::holdInfo();
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
		ui::releaseInfo();
	return true; // it takes every event while open
}

void NotesScreen::leftClick(const ui::Point& p) {
	ui::releaseInfo();
	const NotesLayout l = layout();
	if (l.close.contains(p.x, p.y))
		close();
	for (size_t i = 0; i < l.tabs.size(); i++)
		if (l.tabs[i].contains(p.x, p.y)) {
			tab_ = static_cast<NotesTab>(i);
			scroll_ = 0;
		}
}

void NotesScreen::draw(const ScreenContext& c) {
	if (!open_)
		return;
	ui::ensureScreenFonts(title_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const ui::Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY);
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::Point mouse{-1.f, -1.f};
	if (const std::optional<ui::Point> at = c.pointerAt())
		mouse = c.screenPoint(at->x, at->y);
	const ui::Palette& ink = ui::palette();
	const NotesLayout l = layout();
	for (const ui::Rect& r : {l.title, l.panel}) {
		ui::field(r, 1.f);
		ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
	}
	std::array<ui::Rect, NOTES_TAB_NAMES.size()> tabs{};
	for (size_t i = 0; i < tabs.size(); i++)
		tabs[i] = ui::tile(
			l.tabs[i],
			i == std::to_underlying(tab_) ? ui::TileStyle::Red : ui::TileStyle::Linen,
			l.tabs[i].contains(mouse.x, mouse.y),
			false
		);
	const ui::Rect close = ui::tile(l.close, ui::TileStyle::Linen, l.close.contains(mouse.x, mouse.y), false);
	const NotesLine* pointed = notesLineAt(l, mouse.x, mouse.y);
	for (const NotesLine& line : l.lines)
		if (line.heading) // a rule under each
			ui::line(line.rect.x, line.rect.y, line.rect.x + line.rect.w, line.rect.y, ink.rule, 1.f, 1.f);
		else if (pointed != nullptr && line.entry == pointed->entry)
			ui::hoverFill(line.rect);
	ui::beginText();
	ui::textCenteredIn(title_, l.title, "Notes", ink.ink);
	for (size_t i = 0; i < tabs.size(); i++)
		ui::textCenteredIn(
			body_,
			tabs[i],
			NOTES_TAB_NAMES[i],
			i == std::to_underlying(tab_) ? ui::ORNAMENT_WHITE : ink.ink
		);
	ui::textCenteredIn(body_, close, "Close", ink.ink);
	if (l.lines.empty())
		ui::textCenteredIn(heading_, l.panel, "Nothing noted yet", ink.inkDim);
	for (const NotesLine& line : l.lines)
		ui::textMiddle(
			body_,
			line.rect.x + (line.heading ? 0.f : TEXT_INDENT) + (line.more ? TEXT_MORE_INDENT : 0.f),
			line.rect.cy(),
			line.text.c_str(),
			line.heading ? ink.inkDim : ink.ink
		);
	ui::scrollMarks(body_, l.panel, l.scroll > 0, l.scroll < l.maxScroll);
	if (pointed != nullptr) { // the row, then its longer text wrapped to a readable width
		std::string text;
		for (const auto part : pointed->info | std::views::split('\n'))
			for (const std::string& line : ui::wrap(small_, std::string(std::string_view(part)), 60.f))
				text += (text.empty() ? "" : "\n") + line;
		ui::info(pointed->rect, text);
	}
	ui::drawInfo(small_, area);
	ui::endScreen();
}
