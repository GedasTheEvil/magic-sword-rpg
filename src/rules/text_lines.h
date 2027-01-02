#ifndef TEXT_LINES_H
#define TEXT_LINES_H

// A panel of text lines that scrolls, GL-free: the Awards page's (plan awards-page) and the notes' (plan party-notes).
// A long text goes on in lines of its own, each a copy of its line; the lines that fit the panel from the scroll on get
// their rects. A line type has `text`, `more` (it goes on from the line above) and `rect`.

#include "../core/ui_layout.h"
#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

constexpr float TEXT_LINE_H = 3.15f, TEXT_PAD = 0.9f; // a line's height, the panel's edge to the lines
constexpr float TEXT_INDENT = 2.f, TEXT_MORE_INDENT = 2.f; // a text under its heading; what goes on, further in

// A text's parts no wider than a width (canvas units), a line each: the font's ui::wrap; none: never cut.
using TextSplit = std::function<std::vector<std::string>(const std::string&, float)>;

// The width a text has in `panel`; the right edge is the scroll marks'.
[[nodiscard]] inline float textWidth(const ui::Rect& panel) {
	return panel.w - 2 * TEXT_PAD - TEXT_INDENT - TEXT_MORE_INDENT - 3.f;
}

// Adds `line` saying `text`, with one more for each part that does not fit in `width`.
template <typename Line>
void addText(std::vector<Line>& all, Line line, const std::string& text, float width, const TextSplit& split) {
	std::vector<std::string> parts = split ? split(text, width) : std::vector{text};
	if (parts.empty())
		parts.push_back(text);
	for (std::string& part : parts) {
		line.text = std::move(part);
		all.push_back(line);
		line.more = true;
	}
}

// The lines of `all` shown in `panel`, top down, `scroll` lines down from the first: clamped to 0 .. maxScroll.
template <typename Line>
std::vector<Line> shownLines(const std::vector<Line>& all, const ui::Rect& panel, int& scroll, int& maxScroll) {
	const int fits = std::max(1, static_cast<int>((panel.h - 2 * TEXT_PAD) / TEXT_LINE_H));
	maxScroll = std::max(0, static_cast<int>(all.size()) - fits);
	scroll = std::clamp(scroll, 0, maxScroll);
	std::vector<Line> shown;
	float y = panel.y + panel.h - TEXT_PAD; // the next line's top
	for (size_t i = static_cast<size_t>(scroll); i < all.size() && shown.size() < static_cast<size_t>(fits); i++) {
		Line line = all[i];
		line.rect = {panel.x + TEXT_PAD, y - TEXT_LINE_H, panel.w - 2 * TEXT_PAD, TEXT_LINE_H};
		shown.push_back(std::move(line));
		y -= TEXT_LINE_H;
	}
	return shown;
}

#endif
