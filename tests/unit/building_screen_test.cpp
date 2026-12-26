// The building screen's layout (plan building-screen): the picture and the action bar fill the window above the party
// bar at every window shape and UI scale; the bar's parts apart; Back and Leave fixed at the bottom; slimmer buttons,
// then pages; the text's box as large as its text; the trade field over the picture.

#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/ui_layout.h"
#include <algorithm>
#include <functional>
#include <vector>

namespace {

using Titles = std::vector<ui::TalkTitle>;

Titles titles(int n, int lines = 1) { return Titles(static_cast<size_t>(n), {5.f, 0.f, lines}); }

// `check` on the area of each window shape at each UI scale.
void everyWindow(const std::function<void(const ui::Rect& area)>& check) {
	for (const auto& [w, h] : {std::pair{1024, 768}, {1920, 1080}, {2560, 1080}})
		for (const int scale : {70, 100, 130}) {
			CAPTURE(w);
			CAPTURE(scale);
			ui::setScale(scale);
			check(ui::screenArea(w, h));
		}
	ui::setScale(100);
}

void checkApart(const std::vector<ui::Rect>& parts, const ui::Rect& in) {
	for (size_t a = 0; a < parts.size(); a++) {
		CAPTURE(a);
		CHECK(parts[a].within(in));
		for (size_t b = a + 1; b < parts.size(); b++)
			CHECK_FALSE(parts[a].overlaps(parts[b]));
	}
}

std::vector<bool> lines(int n) { return std::vector<bool>(static_cast<size_t>(n), false); }

} // namespace

TEST_CASE("building-screen: the picture and the action bar fill the screen above the party bar") {
	everyWindow([](const ui::Rect& area) {
		const ui::TalkLayout l = ui::buildingLayout(area, 1, titles(5));
		CHECK(l.picture.x == doctest::Approx(area.x));
		CHECK(l.picture.y == doctest::Approx(area.y));
		CHECK(l.picture.h == doctest::Approx(area.h));
		CHECK(l.picture.x + l.picture.w == doctest::Approx(l.bar.x));
		CHECK(l.bar.x + l.bar.w == doctest::Approx(area.x + area.w));
		CHECK(l.bar.w == doctest::Approx(ui::ACTION_BAR_W));
		CHECK(l.picture.w > l.bar.w);
	});
}

TEST_CASE("building-screen: name, portraits and buttons stay apart in the bar, however many") {
	everyWindow([](const ui::Rect& area) {
		for (int people = 0; people <= 4; people++)
			for (const int labelLines : {1, 2})
				for (const int n : {1, 2, 6, 9, 14, 24}) {
					CAPTURE(people);
					CAPTURE(labelLines);
					CAPTURE(n);
					const int fixed = std::min(n, 2);
					const ui::TalkLayout l = ui::buildingLayout(area, people, titles(n, 2), fixed, 0, labelLines);
					std::vector<ui::Rect> parts = {l.title, l.band};
					for (const ui::PersonCard& c : l.people) {
						parts.push_back(c.face);
						parts.push_back(c.label);
					}
					parts.insert(parts.end(), l.options.begin(), l.options.end());
					checkApart(parts, l.bar);
					REQUIRE(l.taken.size() == l.options.size());
					for (size_t i = 0; i < l.options.size(); i++) {
						CHECK(ui::talkOptionAt(l, l.options[i].cx(), l.options[i].cy()) == static_cast<int>(i));
						CHECK(l.options[i].h >= ui::BUTTON_MIN_H - 0.001f);
					}
					for (size_t i = 0; i < l.people.size(); i++)
						CHECK(ui::talkPersonAt(l, l.people[i].face.cx(), l.people[i].face.cy()) == static_cast<int>(i));
				}
	});
}

TEST_CASE("building-screen: every option on one page, in order; Back and Leave in one place on each") {
	const ui::Rect area = ui::screenArea(1920, 1080);
	const ui::Rect leave = ui::buildingLayout(area, 1, titles(1)).options.back();
	for (const int n : {4, 8, 14, 30}) {
		CAPTURE(n);
		std::vector<int> seen;
		const int pages = ui::buildingLayout(area, 2, titles(n), 2).tilePages;
		for (int page = 0; page < pages; page++) {
			const ui::TalkLayout l = ui::buildingLayout(area, 2, titles(n), 2, page);
			CHECK(l.tilePage == page);
			REQUIRE(l.taken.size() >= 3);
			CHECK(l.taken.back() == n - 1);
			CHECK(l.taken[l.taken.size() - 2] == n - 2);
			CHECK(l.options.back().y == doctest::Approx(leave.y));
			CHECK(l.options.back().x == doctest::Approx(leave.x));
			const ui::Rect& back = l.options[l.options.size() - 2];
			CHECK(back.y >= l.options.back().y + l.options.back().h); // Back above Leave
			CHECK(std::ranges::contains(l.taken, ui::TALK_MORE) == (pages > 1));
			for (size_t i = 0; i + 2 < l.taken.size(); i++) {
				CHECK(l.options[i].y >= back.y + back.h);
				if (l.taken[i] != ui::TALK_MORE)
					seen.push_back(l.taken[i]);
			}
		}
		CHECK(static_cast<int>(seen.size()) == n - 2);
		CHECK(std::ranges::is_sorted(seen));
		CHECK(ui::buildingLayout(area, 2, titles(n), 2, 99).tilePage == pages - 1); // a page gone: the last
	}
	CHECK(ui::buildingLayout(area, 2, titles(30), 2).tilePages > 1);
}

TEST_CASE("building-screen: more buttons get slimmer before they go on pages") {
	const ui::Rect area = ui::screenArea(1920, 1080);
	CHECK(ui::buildingLayout(area, 1, titles(3)).options[0].h == doctest::Approx(ui::BUTTON_H));
	bool slim = false;
	float above = ui::BUTTON_H;
	for (int n = 1; n <= 20; n++) {
		const ui::TalkLayout l = ui::buildingLayout(area, 1, titles(n));
		if (l.tilePages > 1)
			break;
		CHECK(l.options[0].h <= above + 0.001f);
		above = l.options[0].h;
		slim = slim || above < ui::BUTTON_H - 0.5f;
	}
	CHECK(slim);
}

TEST_CASE("building-screen: the text's box is as large as its text, at most 60 x 50 % of the picture") {
	everyWindow([](const ui::Rect& area) {
		const ui::TalkLayout l = ui::buildingLayout(area, 1, titles(4));
		const ui::Rect small = ui::textBox(l, true, 20.f, lines(1)), large = ui::textBox(l, true, 500.f, lines(60));
		CHECK(small.w < large.w);
		CHECK(small.h < large.h);
		CHECK(large.w <= l.picture.w * ui::TEXT_BOX_W + 0.001f);
		CHECK(large.h <= l.picture.h * ui::TEXT_BOX_H + 0.001f);
		for (const ui::Rect& box : {small, large})
			CHECK(box.within(l.picture));
		CHECK_FALSE(ui::talkTextView(small, true, lines(1), 0).below); // all of it shows
		CHECK(ui::talkTextView(small, true, lines(1), 0).ys.size() == 1);
		CHECK(ui::talkTextView(large, true, lines(60), 0).below); // it scrolls
		CHECK(ui::textBox(l, true, 20.f, {}).w == doctest::Approx(0.f)); // no text, no box
		for (int n = 1; n <= 6; n++) { // a few lines never scroll at the usual scale
			const ui::Rect box = ui::textBox(l, true, 30.f, lines(n));
			CHECK((box.h >= l.picture.h * ui::TEXT_BOX_H - 0.001f || !ui::talkTextView(box, true, lines(n), 0).below));
		}
	});
}

TEST_CASE("building-screen: the trade field lies over the picture; the shelf and a pack share a cell size") {
	everyWindow([](const ui::Rect& area) {
		const ui::TalkLayout l = ui::shopLayout(area, titles(5));
		REQUIRE(l.people.size() == 1);
		CHECK(l.text.within(l.picture));
		CHECK_FALSE(l.text.overlaps(l.bar));
		const ui::FieldGrid shelf = ui::fieldGrid(l.text, 16, 9, 16), pack = ui::fieldGrid(l.text, 14, 9, 16);
		CHECK(shelf.cell == doctest::Approx(pack.cell));
		CHECK(shelf.cell > 3.5f);
		for (const ui::FieldGrid& g : {shelf, pack}) {
			CHECK(g.grid.within(l.text));
			CHECK(g.heading.within(l.text));
			CHECK_FALSE(g.grid.overlaps(g.heading));
			const ui::Rect corner = ui::fieldCells(g, g.cols - 1, g.rows - 1, 1, 1); // the bottom right cell
			CHECK(ui::fieldCellAt(g, corner.cx(), corner.cy()) == std::pair{g.cols - 1, g.rows - 1});
			const ui::Rect first = ui::fieldCells(g, 0, 0, 2, 3); // a 2 x 3 item at the top left
			CHECK(first.y + first.h == doctest::Approx(g.grid.y + g.grid.h));
			CHECK(ui::fieldCellAt(g, first.x + 0.1f, first.y + 0.1f) == std::pair{0, 2});
			CHECK_FALSE(ui::fieldCellAt(g, g.heading.cx(), g.heading.cy()));
		}
	});
}
