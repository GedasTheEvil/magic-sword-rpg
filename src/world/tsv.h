#ifndef TSV_H
#define TSV_H

#include "map_lines.h"
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The data tables' file format (plan data-tables, design.md Items): TSV, one row per line, cells apart by tabs. The
// first line that is not empty or a `#` comment is the header: it names the columns, matched by name in any order.
// An empty cell is the column's default. Cells are trimmed of spaces; no quoting. Opens in a spreadsheet for
// balancing; `tools/table.py show FILE` prints one aligned in a terminal.

struct TsvRow {
	int line = 0; // 1 is the file's first line
	std::vector<std::string> cells; // as many as the header (missing trailing cells are empty)
};

struct TsvText {
	std::vector<std::string> header;
	int headerLine = 0; // 0: no header (an empty file)
	std::vector<TsvRow> rows;
};

// The header and the rows of `text`. A row with more cells than the header is an error.
TsvText splitTsv(std::string_view text, MapErrors& errors);

// Dice as MM writes them: `3d4`, `2d6+1`, `1d8-1`, or a plain number (`5`: no dice, bonus 5).
struct Dice {
	int count = 0, sides = 0, bonus = 0;
	[[nodiscard]] int min() const { return count + bonus; }
	[[nodiscard]] int max() const { return count * sides + bonus; }
	[[nodiscard]] bool operator==(const Dice&) const = default;
};
std::optional<Dice> parseDice(std::string_view text);
std::string diceText(const Dice& dice);

// A readable id: lower case letters, digits and `_`, a letter first (`rat_giant`, `tree_oak`).
bool isId(std::string_view text);

// A table's column: its name in the header and whether every row must fill it (a required column also has to be in
// the header).
struct TsvColumn {
	const char* name;
	bool required = false;
};

// Reads one table's typed cells against its columns. The header is checked once (an unknown or repeated column, a
// required one missing); then select() a row and read its cells by column name. Each reader checks its cell and adds
// `file:line: column: message` on a bad one, returning the fallback; rowOk() says whether the row read cleanly. A
// column the header leaves out reads as empty.
class TsvReader {
  public:
	TsvReader(const TsvText& text, std::span<const TsvColumn> columns, MapErrors& errors);
	// False after a header error: the rows are not read.
	[[nodiscard]] bool headerOk() const { return goodHeader; }
	void select(const TsvRow& row);
	[[nodiscard]] int line() const { return current != nullptr ? current->line : 0; }
	[[nodiscard]] bool rowOk() const { return goodRow; }
	// The cell's text, trimmed; empty when the column is not in the header.
	[[nodiscard]] std::string_view cell(const char* column) const;
	[[nodiscard]] bool has(const char* column) const { return !cell(column).empty(); }

	std::string text(const char* column, std::string_view fallback = {});
	// An id (isId); empty: the fallback.
	std::string id(const char* column, std::string_view fallback = {});
	// Ids apart by spaces (`body feet`).
	std::vector<std::string> ids(const char* column);
	int integer(const char* column, int lo, int hi, int fallback);
	float number(const char* column, float lo, float hi, float fallback);
	Dice dice(const char* column, Dice fallback = {});
	// `yes` or `no`; empty: no.
	bool flag(const char* column);
	// `LO-HI` or one number, both in [lo, hi].
	std::pair<int, int> range(const char* column, int lo, int hi, std::pair<int, int> fallback);
	// Two numbers apart by a space (`3 -2`).
	std::pair<int, int> pair(const char* column, int lo, int hi);
	// One of `names` (its index); empty: the fallback (-1 for none). The error lists the names.
	int choice(const char* column, std::span<const char* const> names, int fallback);
	// An error about the row: `file:line: column: message` (or `file:line: message` without a column).
	void error(const char* column, const std::string& message);

  private:
	MapErrors& errors;
	std::span<const TsvColumn> columns;
	std::map<std::string, size_t, std::less<>> index; // column name -> cell index
	const TsvRow* current = nullptr;
	bool goodHeader = true;
	bool goodRow = true;
	[[nodiscard]] bool known(const char* column) const;
};

#endif
