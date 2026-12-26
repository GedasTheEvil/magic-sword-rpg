// The talk's text in its field (plan house-text-overflow): only whole lines inside it, a paragraph's gap above all but
// the top one, the scroll clamped and its end showing the last line; in a building's text box and the walker's talk
// box.

#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include <vector>

namespace {

// `n` lines, every third one a new paragraph.
std::vector<bool> text(int n) {
	std::vector<bool> paragraph;
	for (int i = 0; i < n; i++)
		paragraph.push_back(i > 0 && i % 3 == 0);
	return paragraph;
}

// Every line shown lies in the field, under the name when there is one, the lines below each other.
void checkInside(const ui::Rect& field, bool heading, const ui::TalkTextView& v) {
	const float top = field.y + field.h - (heading ? ui::TALK_HEADED_Y : ui::TALK_HEADING_Y);
	float above = top + ui::TALK_TEXT_LINE;
	for (const float y : v.ys) {
		CHECK(y >= field.y + ui::TALK_TEXT_BOTTOM);
		CHECK(y <= top);
		CHECK(above - y >= doctest::Approx(ui::TALK_TEXT_LINE));
		above = y;
	}
}

// Both layouts, a building's with its text box at its largest.
std::vector<ui::TalkLayout> layouts() {
	const std::vector<ui::TalkTitle> titles(8, {5.f, 0.f}); // two rows of tiles: the talk box's field at its lowest
	ui::TalkLayout building = ui::buildingLayout(ui::screenArea(1920, 1080), 1, titles);
	building.text = ui::textBox(building, true, 200.f, text(40));
	return {building, ui::talkBoxLayout(titles)};
}

} // namespace

TEST_CASE("house-text-overflow: no line of the talk's text lies outside its field, in both layouts") {
	for (const ui::TalkLayout& l : layouts()) {
		for (const bool heading : {true, false}) {
			// The most lines that fit: the first count that leaves one out, less one.
			int fit = 0;
			while (!ui::talkTextView(l.text, heading, text(fit + 1), 0).below)
				fit++;
			REQUIRE(fit > 1);
			for (const int lines : {0, 1, 2, fit, fit + 1, 40}) {
				CAPTURE(lines);
				const ui::TalkTextView v = ui::talkTextView(l.text, heading, text(lines), 0);
				checkInside(l.text, heading, v);
				CHECK(v.first == 0);
				CHECK_FALSE(v.above);
				CHECK(v.below == (lines > fit));
				CHECK(static_cast<int>(v.ys.size()) == (lines > fit ? fit : lines));
				CHECK((v.lastFirst > 0) == (lines > fit));
			}
		}
	}
}

TEST_CASE("house-text-overflow: the scroll clamps at both ends, its last position shows the last line") {
	for (const ui::TalkLayout& l : layouts()) {
		const std::vector<bool> lines = text(40);
		const int end = ui::talkTextView(l.text, true, lines, 0).lastFirst;
		CHECK(ui::talkTextView(l.text, true, lines, -3).first == 0);
		for (int scroll = 0; scroll <= end; scroll++) {
			const ui::TalkTextView v = ui::talkTextView(l.text, true, lines, scroll);
			CAPTURE(scroll);
			checkInside(l.text, true, v);
			CHECK(v.first == scroll);
			CHECK(v.above == (scroll > 0));
			CHECK(v.below == (scroll < end));
		}
		const ui::TalkTextView last = ui::talkTextView(l.text, true, lines, 1000);
		CHECK(last.first == end);
		CHECK(static_cast<size_t>(last.first) + last.ys.size() == lines.size());
	}
}
