#include "tsv.h"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstdio>

namespace {

std::string_view trim(std::string_view s) {
	const size_t first = s.find_first_not_of(" \r");
	if (first == std::string_view::npos)
		return {};
	return s.substr(first, s.find_last_not_of(" \r") - first + 1);
}

std::vector<std::string> splitCells(std::string_view row) {
	std::vector<std::string> cells;
	while (true) {
		const size_t tab = row.find('\t');
		cells.emplace_back(trim(row.substr(0, tab)));
		if (tab == std::string_view::npos)
			return cells;
		row = row.substr(tab + 1);
	}
}

// A whole-cell integer; none on anything else (a sign, then digits only).
std::optional<int> parseInt(std::string_view s) {
	if (!s.empty() && s.front() == '+')
		s.remove_prefix(1);
	int value = 0;
	const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
	if (s.empty() || ec != std::errc{} || end != s.data() + s.size())
		return std::nullopt;
	return value;
}

std::optional<float> parseFloat(std::string_view s) {
	float value = 0.f;
	const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
	if (s.empty() || ec != std::errc{} || end != s.data() + s.size() || !std::isfinite(value))
		return std::nullopt;
	return value;
}

std::string quoted(std::string_view s) { return "'" + std::string(s) + "'"; }

} // namespace

TsvText splitTsv(std::string_view text, MapErrors& errors) {
	TsvText out;
	int number = 0;
	while (!text.empty()) {
		number++;
		const size_t end = text.find('\n');
		const std::string_view row = text.substr(0, end);
		text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
		const std::string_view bare = trim(row);
		if (bare.empty() || bare.front() == '#' || bare.find_first_not_of('\t') == std::string_view::npos)
			continue;
		std::vector<std::string> cells = splitCells(row);
		if (out.headerLine == 0) {
			out.header = std::move(cells);
			out.headerLine = number;
			continue;
		}
		if (cells.size() > out.header.size()) {
			errors.add(
				number,
				std::to_string(cells.size()) + " cells, the header has " + std::to_string(out.header.size())
			);
			continue;
		}
		cells.resize(out.header.size());
		// A union merge of two header edits leaves the old header as a row (plan append-conflicts).
		if (cells.size() > 1 && cells[0] == out.header[0] && cells[1] == out.header[1]) {
			errors.add(number, "the header row again");
			continue;
		}
		out.rows.push_back({number, std::move(cells)});
	}
	return out;
}

std::optional<Dice> parseDice(std::string_view text) {
	const size_t d = text.find('d');
	if (d == std::string_view::npos) {
		const std::optional<int> bonus = parseInt(text);
		if (!bonus)
			return std::nullopt;
		return Dice{0, 0, *bonus};
	}
	const size_t sign = text.find_first_of("+-", d);
	const std::optional<int> count = parseInt(text.substr(0, d));
	const std::optional<int> sides = parseInt(text.substr(d + 1, sign == std::string_view::npos ? sign : sign - d - 1));
	std::optional<int> bonus = 0;
	if (sign != std::string_view::npos)
		bonus = parseInt(text.substr(sign + (text[sign] == '+' ? 1 : 0)));
	if (!count || !sides || !bonus || *count < 1 || *sides < 1 || text.substr(0, d).starts_with('+'))
		return std::nullopt;
	return Dice{*count, *sides, *bonus};
}

std::string diceText(const Dice& dice) {
	if (dice.count == 0)
		return std::to_string(dice.bonus);
	std::string text = std::to_string(dice.count) + "d" + std::to_string(dice.sides);
	if (dice.bonus != 0)
		text += (dice.bonus > 0 ? "+" : "") + std::to_string(dice.bonus);
	return text;
}

bool isId(std::string_view text) {
	return !text.empty() && text.front() >= 'a' && text.front() <= 'z' && std::ranges::all_of(text, [](char c) {
		return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
	});
}

TsvReader::TsvReader(const TsvText& text, std::span<const TsvColumn> columns, MapErrors& errors)
	: errors(errors), columns(columns) {
	if (text.headerLine == 0) {
		errors.addFile("no header row");
		goodHeader = false;
		return;
	}
	for (size_t i = 0; i < text.header.size(); i++) {
		const std::string& name = text.header[i];
		if (!known(name.c_str())) {
			std::string list;
			for (const TsvColumn& c : columns)
				list += (list.empty() ? "" : ", ") + std::string(c.name);
			errors.add(text.headerLine, "unknown column " + quoted(name) + " (" + list + ")");
			goodHeader = false;
		} else if (!index.emplace(name, i).second) {
			errors.add(text.headerLine, "column " + quoted(name) + " twice");
			goodHeader = false;
		}
	}
	for (const TsvColumn& c : columns)
		if (c.required && !index.contains(c.name)) {
			errors.add(text.headerLine, "no column " + quoted(c.name));
			goodHeader = false;
		}
}

bool TsvReader::known(const char* column) const {
	return std::ranges::any_of(columns, [column](const TsvColumn& c) { return std::string_view(c.name) == column; });
}

void TsvReader::select(const TsvRow& row) {
	current = &row;
	goodRow = true;
	for (const TsvColumn& c : columns)
		if (c.required && !has(c.name))
			error(c.name, "is empty");
}

std::string_view TsvReader::cell(const char* column) const {
	assert(known(column) && "a column the table does not declare");
	const auto it = index.find(column);
	if (current == nullptr || it == index.end())
		return {};
	return current->cells[it->second];
}

void TsvReader::error(const char* column, const std::string& message) {
	goodRow = false;
	errors.add(line(), column != nullptr ? std::string(column) + ": " + message : message);
}

std::string TsvReader::text(const char* column, std::string_view fallback) {
	const std::string_view c = cell(column);
	return std::string(c.empty() ? fallback : c);
}

std::string TsvReader::id(const char* column, std::string_view fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return std::string(fallback);
	if (!isId(c)) {
		error(column, quoted(c) + " is not an id (lower case letters, digits and _, a letter first)");
		return std::string(fallback);
	}
	return std::string(c);
}

std::vector<std::string> TsvReader::ids(const char* column) {
	std::vector<std::string> out;
	const std::vector<MapLine> words = splitMapLines(cell(column));
	if (words.empty())
		return out;
	for (const std::string& w : words.front().words) {
		if (!isId(w)) {
			error(column, quoted(w) + " is not an id");
			return {};
		}
		out.push_back(w);
	}
	return out;
}

int TsvReader::integer(const char* column, int lo, int hi, int fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return fallback;
	const std::optional<int> value = parseInt(c);
	if (!value) {
		error(column, quoted(c) + " is not a whole number");
		return fallback;
	}
	if (*value < lo || *value > hi) {
		error(column, quoted(c) + " is not " + std::to_string(lo) + " to " + std::to_string(hi));
		return fallback;
	}
	return *value;
}

float TsvReader::number(const char* column, float lo, float hi, float fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return fallback;
	const std::optional<float> value = parseFloat(c);
	if (!value) {
		error(column, quoted(c) + " is not a number");
		return fallback;
	}
	if (*value < lo || *value > hi) {
		char bounds[64];
		std::snprintf(bounds, sizeof bounds, "%g to %g", static_cast<double>(lo), static_cast<double>(hi));
		error(column, quoted(c) + " is not " + bounds);
		return fallback;
	}
	return *value;
}

Dice TsvReader::dice(const char* column, Dice fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return fallback;
	const std::optional<Dice> value = parseDice(c);
	if (!value) {
		error(column, quoted(c) + " is not dice (3d4, 2d6+1, or a number)");
		return fallback;
	}
	return *value;
}

bool TsvReader::flag(const char* column) {
	const std::string_view c = cell(column);
	if (c.empty() || c == "no")
		return false;
	if (c == "yes")
		return true;
	error(column, quoted(c) + " is not yes or no");
	return false;
}

std::pair<int, int> TsvReader::range(const char* column, int lo, int hi, std::pair<int, int> fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return fallback;
	const size_t dash = c.find('-', 1);
	const std::optional<int> a = parseInt(c.substr(0, dash));
	const std::optional<int> b = dash == std::string_view::npos ? a : parseInt(c.substr(dash + 1));
	if (!a || !b || *a > *b || *a < lo || *b > hi) {
		error(column, quoted(c) + " is not a range LO-HI in " + std::to_string(lo) + " to " + std::to_string(hi));
		return fallback;
	}
	return {*a, *b};
}

std::pair<int, int> TsvReader::pair(const char* column, int lo, int hi) {
	const std::string_view c = cell(column);
	if (c.empty())
		return {0, 0};
	const std::vector<MapLine> words = splitMapLines(c);
	const std::vector<std::string>& w = words.front().words;
	std::optional<int> a, b;
	if (w.size() == 2) {
		a = parseInt(w[0]);
		b = parseInt(w[1]);
	}
	if (!a || !b || *a < lo || *a > hi || *b < lo || *b > hi) {
		error(column, quoted(c) + " is not two numbers X Y in " + std::to_string(lo) + " to " + std::to_string(hi));
		return {0, 0};
	}
	return {*a, *b};
}

int TsvReader::choice(const char* column, std::span<const char* const> names, int fallback) {
	const std::string_view c = cell(column);
	if (c.empty())
		return fallback;
	const auto it = std::ranges::find(names, c);
	if (it != names.end())
		return static_cast<int>(it - names.begin());
	std::string list;
	for (const char* n : names)
		list += (list.empty() ? "" : ", ") + std::string(n);
	error(column, quoted(c) + " is not one of " + list);
	return fallback;
}
