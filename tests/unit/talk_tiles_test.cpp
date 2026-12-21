// Talk tiles that fit (plan talk-tiles-fit): a long title takes two slots, to the next row when its row has one left;
// at most two rows, else pages with More and Leave fixed at the end; the page kept in range.

#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include <vector>

namespace {

using ui::TalkSlot;

std::vector<ui::TalkTitle> shortTitles(int n) { return std::vector<ui::TalkTitle>(static_cast<size_t>(n), {5.f, 0.f}); }

} // namespace

TEST_CASE("talk-tiles-fit: a title wider than its slot takes two; its icon counts") {
	CHECK(ui::talkSpan({10.f, 0.f}, 21.f) == 1);
	CHECK(ui::talkSpan({18.f, 0.f}, 21.f) == 1); // with the padding: 21
	CHECK(ui::talkSpan({18.1f, 0.f}, 21.f) == 2);
	CHECK(ui::talkSpan({12.f, 7.f}, 21.f) == 2); // the icon's well
}

TEST_CASE("talk-tiles-fit: tiles that fit two rows stay on one page, in order, a wide one to the next row") {
	SUBCASE("one-slot tiles, four a row") {
		const auto pages = ui::talkPages({1, 1, 1, 1, 1, 1});
		REQUIRE(pages.size() == 1);
		REQUIRE(pages[0].size() == 6);
		CHECK(pages[0][3].row == 0);
		CHECK(pages[0][3].col == 3);
		CHECK(pages[0][4].row == 1);
		CHECK(pages[0][4].col == 0);
		for (size_t i = 0; i < pages[0].size(); i++)
			CHECK(pages[0][i].option == static_cast<int>(i));
	}
	SUBCASE("a wide tile in the row's last slot goes to the next row") {
		const auto pages = ui::talkPages({1, 1, 1, 2, 1});
		REQUIRE(pages.size() == 1);
		CHECK(pages[0][3].row == 1);
		CHECK(pages[0][3].col == 0);
		CHECK(pages[0][3].span == 2);
		CHECK(pages[0][4].row == 1);
		CHECK(pages[0][4].col == 2);
	}
	SUBCASE("eight slots exactly") {
		const auto pages = ui::talkPages({2, 2, 1, 1, 1, 1});
		REQUIRE(pages.size() == 1);
		CHECK(pages[0].back().row == 1);
		CHECK(pages[0].back().col == 3);
	}
}

TEST_CASE("talk-tiles-fit: more than two rows go on pages, More and Leave last on each") {
	// Nine options and Leave: six slots a page (row 1 keeps two for More and Leave).
	const std::vector<int> spans(10, 1);
	const auto pages = ui::talkPages(spans);
	REQUIRE(pages.size() == 2);
	for (const std::vector<TalkSlot>& page : pages) {
		REQUIRE(page.size() >= 2);
		const TalkSlot& more = page[page.size() - 2];
		const TalkSlot& leave = page.back();
		CHECK(more.option == ui::TALK_MORE);
		CHECK(more.row == 1);
		CHECK(more.col == 2);
		CHECK(leave.option == 9);
		CHECK(leave.row == 1);
		CHECK(leave.col == 3);
		for (const TalkSlot& s : page)
			CHECK(s.row < ui::TALK_ROWS);
	}
	CHECK(pages[0].size() == 8); // six options, More, Leave
	CHECK(pages[1].size() == 5); // three options, More, Leave
	CHECK(pages[1][0].option == 6); // the order kept across pages
	SUBCASE("a wide tile that would reach More's slot goes to the next page") {
		const auto wide = ui::talkPages({1, 1, 1, 1, 1, 2, 1, 1});
		REQUIRE(wide.size() == 2);
		CHECK(wide[0].size() == 7); // five options, More, Leave
		CHECK(wide[1][0].option == 5);
		CHECK(wide[1][0].span == 2);
	}
}

TEST_CASE("talk-tiles-fit: the building screen and the talk box lay out a page; the page clamped") {
	for (const bool box : {false, true}) {
		CAPTURE(box);
		const auto layout = [box](const std::vector<ui::TalkTitle>& t, int page) {
			return box ? ui::talkBoxLayout(t, page) : ui::buildingLayout(2, t, page);
		};
		SUBCASE("few short tiles: one page, as before") {
			const ui::TalkLayout l = layout(shortTitles(3), 0);
			CHECK(l.tilePages == 1);
			CHECK(l.options.size() == 3);
			CHECK(l.taken == std::vector<int>{0, 1, 2});
		}
		SUBCASE("a long title: two slots wide, its row's tiles apart") {
			std::vector<ui::TalkTitle> t = shortTitles(4);
			t[1].text = 30.f;
			const ui::TalkLayout l = layout(t, 0);
			REQUIRE(l.options.size() == 4);
			CHECK(l.options[1].w > 2 * l.options[0].w);
			CHECK_FALSE(l.options[1].overlaps(l.options[2]));
			CHECK(l.options[2].x > l.options[1].x + l.options[1].w);
		}
		SUBCASE("many tiles: pages of at most two rows, inside the tiles' area, under the text") {
			const ui::TalkLayout first = layout(shortTitles(14), 0);
			CHECK(first.tilePages == 3);
			CHECK(first.tilePage == 0);
			CHECK(first.taken.back() == 13); // Leave
			CHECK(first.taken[first.taken.size() - 2] == ui::TALK_MORE);
			for (const ui::Rect& r : first.options) {
				CHECK(r.within(first.tiles));
				CHECK(r.y + r.h <= first.text.y);
			}
			const ui::TalkLayout last = layout(shortTitles(14), 2);
			CHECK(last.tilePage == 2);
			CHECK(last.taken.front() == 12);
			CHECK(last.tiles.h == doctest::Approx(first.tiles.h)); // the text field keeps its place between pages
			CHECK(layout(shortTitles(14), 7).tilePage == 2); // a page gone: the last
			CHECK(layout(shortTitles(3), 2).tilePage == 0);
		}
	}
}
