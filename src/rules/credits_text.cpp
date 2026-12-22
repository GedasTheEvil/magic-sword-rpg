#include "credits_text.h"
#include <fstream>
#include <string_view>

namespace {

std::string trimmed(std::string_view s) {
	const size_t from = s.find_first_not_of(" \t\r");
	if (from == std::string_view::npos)
		return {};
	return std::string(s.substr(from, s.find_last_not_of(" \t\r") - from + 1));
}

std::vector<std::string> cellsOf(std::string_view line) {
	std::vector<std::string> cells;
	for (size_t at = 0;;) {
		const size_t bar = line.find('|', at);
		cells.push_back(trimmed(line.substr(at, bar == std::string_view::npos ? bar : bar - at)));
		if (bar == std::string_view::npos)
			return cells;
		at = bar + 1;
	}
}

} // namespace

std::vector<CreditsRow> parseCredits(std::istream& in) {
	std::vector<CreditsRow> rows;
	for (std::string raw; std::getline(in, raw);) {
		const std::string line = trimmed(raw);
		if (line.starts_with("//"))
			continue;
		if (line.starts_with("#"))
			rows.push_back({true, {trimmed(std::string_view(line).substr(1))}});
		else if (line.empty())
			rows.push_back({});
		else
			rows.push_back({false, cellsOf(line)});
	}
	return rows;
}

std::vector<CreditsRow> loadCredits(const std::string& path) {
	std::ifstream in(path);
	if (!in)
		return {{false, {"No credits file: " + path}}};
	return parseCredits(in);
}
