#include "map_lines.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>

std::vector<MapLine> splitMapLines(std::string_view text) {
	std::vector<MapLine> lines;
	int number = 0;
	while (!text.empty()) {
		number++;
		const size_t end = text.find('\n');
		std::string_view row = text.substr(0, end);
		text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
		row = row.substr(0, row.find('#'));
		MapLine line{number, {}};
		size_t at = 0;
		while (true) {
			at = row.find_first_not_of(" \t\r", at);
			if (at == std::string_view::npos)
				break;
			const size_t stop = std::min(row.find_first_of(" \t\r", at), row.size());
			line.words.emplace_back(row.substr(at, stop - at));
			at = stop;
		}
		if (!line.words.empty())
			lines.push_back(std::move(line));
	}
	return lines;
}

void MapErrors::add(int line, const std::string& message) {
	list.push_back(file + ":" + std::to_string(line) + ": " + message);
}

void MapErrors::addFile(const std::string& message) { list.push_back(file + ": " + message); }

namespace {
bool isValue(std::string_view word) { return !word.empty() && std::isupper(static_cast<unsigned char>(word[0])) != 0; }
} // namespace

LineReader::LineReader(const MapLine& line, MapErrors& errors, std::string_view usage)
	: line(line), errors(errors), usage(usage) {
	const std::vector<MapLine> parsed = splitMapLines(usage);
	const std::vector<std::string>& pattern = parsed.front().words;
	size_t fixed = 0; // the keyword and the positional words
	while (fixed < pattern.size() && pattern[fixed].front() != '[')
		fixed++;
	if (line.words.size() < fixed) {
		fail("too few words");
		return;
	}
	for (size_t i = 1; i < fixed; i++)
		if (!isValue(pattern[i]) && line.words[i] != pattern[i]) {
			fail("expected '" + pattern[i] + "', not '" + line.words[i] + "'");
			return;
		}
	for (size_t i = fixed; i < line.words.size(); i += 2) {
		const std::string& key = line.words[i];
		bool known = false;
		for (size_t p = fixed; p < pattern.size(); p += 2)
			known = known || pattern[p].substr(1) == key;
		if (!known) {
			fail(i == fixed && fixed == pattern.size() ? "too many words" : "unknown option '" + key + "'");
			return;
		}
		if (i + 1 >= line.words.size()) {
			fail("option '" + key + "' without its value");
			return;
		}
		if (!options.emplace(key, line.words[i + 1]).second) {
			fail("option '" + key + "' twice");
			return;
		}
	}
}

void LineReader::fail(const std::string& message) {
	if (good) // the first error of a line only: the later ones follow from it
		errors.add(line.number, message + " (usage: " + usage + ")");
	good = false;
}

const std::string& LineReader::word(size_t i) const {
	static const std::string NONE;
	return i < line.words.size() ? line.words[i] : NONE;
}

float LineReader::parseNumber(const std::string& text, const char* what) {
	float value = 0.f;
	const char* end = text.data() + text.size();
	const auto [stop, ec] = std::from_chars(text.data(), end, value);
	if (ec != std::errc{} || stop != end || !std::isfinite(value)) {
		fail(std::string(what) + " '" + text + "' is not a number");
		return 0.f;
	}
	return value;
}

float LineReader::number(size_t i, const char* what) { return good ? parseNumber(word(i), what) : 0.f; }

int LineReader::integer(size_t i, const char* what) {
	if (!good)
		return 0;
	int value = 0;
	const std::string& text = word(i);
	const char* end = text.data() + text.size();
	const auto [stop, ec] = std::from_chars(text.data(), end, value);
	if (ec != std::errc{} || stop != end) {
		fail(std::string(what) + " '" + text + "' is not a whole number");
		return 0;
	}
	return value;
}

float LineReader::optionNumber(const std::string& key, float fallback) {
	const auto it = options.find(key);
	return it == options.end() || !good ? fallback : parseNumber(it->second, key.c_str());
}

int LineReader::optionInteger(const std::string& key, int fallback) {
	const auto it = options.find(key);
	if (it == options.end() || !good)
		return fallback;
	const float value = parseNumber(it->second, key.c_str());
	if (good && value != std::floor(value)) {
		fail(key + " '" + it->second + "' is not a whole number");
		return fallback;
	}
	return static_cast<int>(value);
}

std::string LineReader::optionWord(const std::string& key, const std::string& fallback) const {
	const auto it = options.find(key);
	return it == options.end() ? fallback : it->second;
}
