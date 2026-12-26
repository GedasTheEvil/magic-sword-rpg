#include "screen.h"
#include <algorithm>
#include <ranges>

ui::Point ScreenContext::barPoint(float mx, float my) const {
	const float unit = ui::hudCanvasH() / static_cast<float>(std::max(windowH, 1)); // a window point in canvas units
	return {mx * unit, ui::hudCanvasH() - my * unit};
}

ui::Point ScreenContext::screenPoint(float mx, float my) const {
	const ui::Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
	ui::Point p{0.f, 0.f};
	ui::toCanvas(area, windowW, windowH, static_cast<int>(mx), static_cast<int>(my), p.x, p.y);
	return p;
}

ui::PartyBarLayout ScreenContext::barLayout() const { return ui::partyBar(ui::hudCanvasW(resX, resY)); }

Screen* ScreenStack::top() const {
	const auto it = std::ranges::find_if(screens_, [](const Screen* s) { return s->isOpen(); });
	return it != screens_.end() ? *it : nullptr;
}

bool ScreenStack::holdsWorld() const {
	return std::ranges::any_of(screens_, [](const Screen* s) { return s->isOpen() && s->holdsWorld(); });
}

bool ScreenStack::fullScreen() const {
	return std::ranges::any_of(screens_, [](const Screen* s) { return s->isOpen() && s->fullScreen(); });
}

bool ScreenStack::needsPointer() const {
	return std::ranges::any_of(screens_, [](const Screen* s) { return s->isOpen() && s->needsPointer(); });
}

bool ScreenStack::ownsInfo() const {
	return std::ranges::any_of(screens_, [](const Screen* s) { return s->isOpen() && s->ownsInfo(); });
}

void ScreenStack::update(float seconds) const {
	for (Screen* s : screens_)
		if (s->isOpen())
			s->update(seconds);
}

void ScreenStack::drawGround(const ScreenContext& c) const {
	const auto it = std::ranges::find_if(screens_, [](const Screen* s) { return s->isOpen() && s->fullScreen(); });
	if (it != screens_.end())
		(*it)->drawGround(c);
}

void ScreenStack::draw(const ScreenContext& c) const {
	for (Screen* s : std::views::reverse(screens_))
		if (s->isOpen())
			s->draw(c);
}
