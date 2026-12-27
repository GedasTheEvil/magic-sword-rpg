// The data tables' TSV format (plan data-tables): the header by name, comments, defaults, typed cells and their errors
// with file, line and column.
#include "../../external/doctest/doctest.h"
#include "../../src/world/tsv.h"
#include <array>
#include <string>
#include <vector>

namespace {

constexpr TsvColumn COLUMNS[] = {{"id", true}, {"n"}, {"x"}, {"d"}, {"f"}, {"r"}, {"p"}, {"c"}, {"w"}};

// A reader over `text` with one row selected.
struct OneRow {
	MapErrors errors{"t.tsv"};
	TsvText text;
	TsvReader reader;
	explicit OneRow(const std::string& source) : text(splitTsv(source, errors)), reader(text, COLUMNS, errors) {
		REQUIRE(text.rows.size() == 1);
		reader.select(text.rows[0]);
	}
};

} // namespace

TEST_CASE("TSV: the header, comments, empty lines and short rows") {
	MapErrors errors("t.tsv");
	const TsvText t = splitTsv(
		"# a comment\n\nid\tn\tx\n  # indented comment\na\t1\t2\nb\t3\n\t\t\nc\t1\t2\t3\n",
		errors
	);
	CHECK(t.headerLine == 3);
	CHECK(t.header == std::vector<std::string>{"id", "n", "x"});
	REQUIRE(t.rows.size() == 2);
	CHECK(t.rows[0].line == 5);
	CHECK(t.rows[1].cells == std::vector<std::string>{"b", "3", ""}); // a short row's missing cells are empty
	CHECK(errors.all() == std::vector<std::string>{"t.tsv:8: 4 cells, the header has 3"});
}

TEST_CASE("TSV (plan append-conflicts): the header row again, as two merged header edits leave it, is refused") {
	MapErrors errors("t.tsv");
	const TsvText t = splitTsv("id\tn\tx\nid\tn\na\t1\n", errors);
	CHECK(t.rows.size() == 1);
	CHECK(errors.all() == std::vector<std::string>{"t.tsv:2: the header row again"});
}

TEST_CASE("TSV: an unknown, repeated or missing column is a header error") {
	MapErrors errors("t.tsv");
	const TsvText t = splitTsv("n\tbogus\tn\n", errors);
	const TsvReader r(t, COLUMNS, errors);
	CHECK_FALSE(r.headerOk());
	REQUIRE(errors.all().size() == 3);
	CHECK(errors.all()[0].starts_with("t.tsv:1: unknown column 'bogus' (id, n, x,"));
	CHECK(errors.all()[1] == "t.tsv:1: column 'n' twice");
	CHECK(errors.all()[2] == "t.tsv:1: no column 'id'");

	MapErrors empty("t.tsv");
	const TsvText none = splitTsv("# only a comment\n", empty);
	CHECK_FALSE(TsvReader(none, COLUMNS, empty).headerOk());
	CHECK(empty.all() == std::vector<std::string>{"t.tsv: no header row"});
}

TEST_CASE("TSV: typed cells, defaults for empty ones and for columns left out") {
	OneRow t("x\tid\tn\td\tf\tr\tp\tc\tw\n 2.5 \trat_giant\t-7\t2d6+1\tyes\t2-4\t3 -2\tb\tbody feet\n");
	TsvReader& r = t.reader;
	CHECK(r.id("id") == "rat_giant");
	CHECK(r.integer("n", -10, 10, 0) == -7);
	CHECK(r.number("x", 0.f, 5.f, 0.f) == 2.5f); // trimmed
	CHECK(r.dice("d") == Dice{2, 6, 1});
	CHECK(r.flag("f"));
	CHECK(r.range("r", 1, 6, {1, 6}) == std::pair{2, 4});
	CHECK(r.pair("p", -10, 10) == std::pair{3, -2});
	constexpr std::array<const char*, 3> NAMES = {"a", "b", "c"};
	CHECK(r.choice("c", NAMES, -1) == 1);
	CHECK(r.ids("w") == std::vector<std::string>{"body", "feet"});
	CHECK(r.rowOk());
	CHECK(t.errors.empty());

	OneRow e("id\tn\nx\t\n");
	CHECK(e.reader.integer("n", 0, 9, 4) == 4); // empty cell
	CHECK(e.reader.integer("x", 0, 9, 5) == 5); // not in the header
	CHECK_FALSE(e.reader.flag("f"));
	CHECK(e.reader.text("d", "fallback") == "fallback");
	CHECK(e.reader.rowOk());
}

TEST_CASE("TSV: a bad cell names the file, the line and the column") {
	OneRow t("id\tn\tx\td\tf\tr\tp\tc\nBad Id\t11\tfoo\t3x4\tmaybe\t5-2\t1\tz\n");
	TsvReader& r = t.reader;
	CHECK(r.id("id").empty());
	CHECK(r.integer("n", 0, 10, 3) == 3);
	CHECK(r.number("x", 0.f, 1.f, 0.f) == 0.f);
	CHECK(r.dice("d") == Dice{});
	CHECK_FALSE(r.flag("f"));
	r.range("r", 1, 6, {1, 6});
	r.pair("p", 0, 9);
	constexpr std::array<const char*, 2> NAMES = {"a", "b"};
	CHECK(r.choice("c", NAMES, -1) == -1);
	CHECK_FALSE(r.rowOk());
	const std::vector<std::string> expected = {
		"t.tsv:2: id: 'Bad Id' is not an id (lower case letters, digits and _, a letter first)",
		"t.tsv:2: n: '11' is not 0 to 10",
		"t.tsv:2: x: 'foo' is not a number",
		"t.tsv:2: d: '3x4' is not dice (3d4, 2d6+1, or a number)",
		"t.tsv:2: f: 'maybe' is not yes or no",
		"t.tsv:2: r: '5-2' is not a range LO-HI in 1 to 6",
		"t.tsv:2: p: '1' is not two numbers X Y in 0 to 9",
		"t.tsv:2: c: 'z' is not one of a, b",
	};
	CHECK(t.errors.all() == expected);
}

TEST_CASE("TSV: a required column's empty cell is an error when the row is selected") {
	OneRow t("id\tn\n\t1\n");
	CHECK_FALSE(t.reader.rowOk());
	CHECK(t.errors.all() == std::vector<std::string>{"t.tsv:2: id: is empty"});
}

TEST_CASE("dice: MM's forms, a plain number, and what is not dice") {
	CHECK(parseDice("3d4") == Dice{3, 4, 0});
	CHECK(parseDice("1d8-1") == Dice{1, 8, -1});
	CHECK(parseDice("5") == Dice{0, 0, 5});
	CHECK(parseDice("-2") == Dice{0, 0, -2});
	for (const char* bad : {"", "3x4", "d6", "0d6", "3d0", "3d", "3d4+", "1d6+x", "+1d6", "3d4 "})
		CHECK_MESSAGE(!parseDice(bad).has_value(), bad);
	CHECK(parseDice("2d6+1")->min() == 3);
	CHECK(parseDice("2d6+1")->max() == 13);
	for (const char* text : {"3d4", "2d6+1", "1d8-1", "5", "0"})
		CHECK(diceText(*parseDice(text)) == text);
}

TEST_CASE("ids: lower_snake, a letter first") {
	CHECK(isId("rat_giant"));
	CHECK(isId("ring2"));
	CHECK_FALSE(isId(""));
	CHECK_FALSE(isId("2ring"));
	CHECK_FALSE(isId("_rat"));
	CHECK_FALSE(isId("Rat"));
	CHECK_FALSE(isId("rat-giant"));
}
