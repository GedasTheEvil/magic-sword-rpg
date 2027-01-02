#include "map_lines.h"
#include "tables.h"
#include "item_row.h"
#include "tsv.h"

#include <algorithm>
#include <array>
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

bool firstTime(int& seenAt, const MapLine& line, MapErrors& errors) {
	if (seenAt != 0) {
		errors.add(line.number, "'" + line.words[0] + "' again (first on line " + std::to_string(seenAt) + ")");
		return false;
	}
	seenAt = line.number;
	return true;
}

namespace {

// A header line: its keyword, its value in MapHeader, its usage; `free` reads the rest of the line as words (title),
// `inherits` (faction, tax, music, ambience, wake) comes from the region when missing and takes `none`; but the tax, a
// `percent`, is a whole number from 0 to 100.
struct HeaderField {
	const char* keyword;
	HeaderValue MapHeader::* value;
	const char* usage;
	bool free, inherits;
	bool percent = false;
};

constexpr std::array<HeaderField, 6> HEADER_FIELDS = {{
	{"title", &MapHeader::title, "title WORDS", true, false},
	{"faction", &MapHeader::faction, "faction ID", false, true},
	{"tax", &MapHeader::tax, "tax N", false, true, true},
	{"music", &MapHeader::music, "music FILE", false, true},
	{"ambience", &MapHeader::ambience, "ambience ID", false, true},
	{"wake", &MapHeader::wake, "wake MAP", false, true},
}};

void setOnce(HeaderValue& at, const MapLine& line, std::string value, MapErrors& errors) {
	if (firstTime(at.line, line, errors))
		at.value = std::move(value);
}

} // namespace

bool readHeaderLine(const MapLine& line, std::string_view nameKeyword, MapHeader& header, MapErrors& errors) {
	const std::string& keyword = line.words[0];
	if (keyword == nameKeyword) {
		const std::string usage = std::string(nameKeyword) + " NAME";
		const LineReader r(line, errors, usage);
		if (r.ok())
			setOnce(header.name, line, r.word(1), errors);
		return true;
	}
	if (keyword == "hostile") { // plan food-as-days: an indoor map is always the dearest place to rest
		if (nameKeyword == "indoor") {
			errors.add(line.number, "'hostile' is a region's line: an indoor map needs none");
			return true;
		}
		const LineReader r(line, errors, "hostile [until QUEST]");
		if (r.ok())
			setOnce(header.hostile, line, r.optionWord("until", ""), errors);
		return true;
	}
	const auto field = std::ranges::find_if(HEADER_FIELDS, [&](const HeaderField& f) { return keyword == f.keyword; });
	if (field == HEADER_FIELDS.end())
		return false;
	HeaderValue& at = header.*field->value;
	if (field->free) {
		if (line.words.size() < 2) {
			errors.add(line.number, std::string("too few words (usage: ") + field->usage + "...)");
			return true;
		}
		std::string text = line.words[1];
		for (size_t i = 2; i < line.words.size(); i++)
			text += " " + line.words[i];
		setOnce(at, line, text, errors);
		return true;
	}
	LineReader r(line, errors, field->usage);
	if (field->percent) {
		const int percent = r.integer(1, field->keyword);
		if (r.ok() && (percent < 0 || percent > 100))
			errors.add(line.number, std::string(field->keyword) + " '" + r.word(1) + "' is not from 0 to 100");
		else if (r.ok())
			setOnce(at, line, std::to_string(percent), errors);
		return true;
	}
	if (r.ok()) {
		const bool none = r.word(1) == "none";
		at.none = at.line == 0 ? none : at.none; // the first line counts, as setOnce has it
		setOnce(at, line, none ? "" : r.word(1), errors);
	}
	return true;
}

MapHeader readMapHeader(std::string_view text, std::string_view nameKeyword) {
	MapHeader header;
	MapErrors ignored("");
	for (const MapLine& line : splitMapLines(text))
		readHeaderLine(line, nameKeyword, header, ignored);
	return header;
}

int taxOf(const MapHeader& header) {
	int percent = 0;
	const std::string& text = header.tax.value; // readHeaderLine let only a number in
	std::from_chars(text.data(), text.data() + text.size(), percent);
	return percent;
}

void inheritHeader(MapHeader& own, const MapHeader& from) {
	for (const HeaderField& f : HEADER_FIELDS)
		if (f.inherits && (own.*f.value).line == 0) {
			(own.*f.value).value = (from.*f.value).value;
			(own.*f.value).none = (from.*f.value).none;
		}
}

std::optional<PlacedDecor> readPlacedDecor(const MapLine& line, bool withY, MapErrors& errors) {
	LineReader r(line, errors, withY ? "decor ID X Y Z [yaw DEG]" : "decor ID X Z [yaw DEG]");
	const size_t zAt = withY ? 4 : 3;
	PlacedDecor d{r.word(1), r.number(2, "x"), r.number(zAt, "z"), r.optionNumber("yaw", 0.f), line.number};
	if (withY)
		d.y = r.number(3, "y");
	if (!r.ok())
		return std::nullopt;
	return d;
}

std::optional<LyingItem> readLyingItem(const MapLine& line, bool withY, MapErrors& errors) {
	MapLine head = line; // `returns` is a word alone, the line's last (plan map-items)
	const bool returns = !withY && head.words.back() == "returns";
	if (returns)
		head.words.pop_back();
	LineReader r(head, errors, withY ? "item ID X Y Z [yaw DEG] [id KEY]" : "item ID X Z [yaw DEG] [id KEY] [returns]");
	const size_t zAt = withY ? 4 : 3;
	LyingItem i{r.word(1), r.number(2, "x"), r.number(zAt, "z"), r.optionNumber("yaw", 0.f), line.number, 0.f, {}};
	if (withY)
		i.y = r.number(3, "y");
	const std::optional<std::string> key = readLineId(r, line.number, errors);
	if (!r.ok() || !key)
		return std::nullopt;
	i.key = *key;
	i.returns = returns;
	return i;
}

std::optional<PlacedChest> readPlacedChest(const MapLine& line, bool withY, MapErrors& errors) {
	MapLine head = line; // `holds` takes words up to the line's end
	PlacedChest c;
	if (const auto holds = std::ranges::find(head.words, "holds"); holds != head.words.end()) {
		c.holds.assign(holds + 1, head.words.end());
		head.words.erase(holds, head.words.end());
		if (c.holds.empty())
			errors.add(line.number, "option 'holds' without its value (last on the line: holds ITEM...)");
	}
	// `trap` takes two words.
	if (const auto trap = std::ranges::find(head.words, "trap"); trap != head.words.end()) {
		const auto left = head.words.end() - trap;
		int difficulty = 0;
		if (left > 2) {
			const std::string& number = trap[2];
			const auto [stop, ec] = std::from_chars(number.data(), number.data() + number.size(), difficulty);
			if (ec != std::errc{} || stop != number.data() + number.size())
				difficulty = 0;
		}
		if (difficulty >= 1 && difficulty <= MAX_DIFFICULTY) {
			c.trap = trap[1];
			c.trapDifficulty = difficulty;
		} else
			errors.add(
				line.number,
				"option 'trap' needs KIND DIFFICULTY (1 to " + std::to_string(MAX_DIFFICULTY) + ")"
			);
		head.words.erase(trap, trap + std::min<std::ptrdiff_t>(left, 3));
	}
	LineReader r(
		head,
		errors,
		withY ? "chest ID X Y Z level N [yaw DEG] [gold DICE] [items N] [key ITEM] [from QUEST]"
			  : "chest ID X Z level N [yaw DEG] [gold DICE] [items N] [key ITEM]"
	);
	const size_t zAt = withY ? 4 : 3;
	c.id = r.word(1);
	c.x = r.number(2, "x");
	c.y = withY ? r.number(3, "y") : 0.f;
	c.z = r.number(zAt, "z");
	c.level = r.integer(zAt + 2, "level");
	c.yawDeg = r.optionNumber("yaw", 0.f);
	c.gold = r.optionWord("gold", "");
	c.items = r.optionInteger("items", 1);
	c.key = r.optionWord("key", "");
	c.from = r.optionWord("from", "");
	c.line = line.number;
	if (!r.ok())
		return std::nullopt;
	if (c.level < 1 || c.level > MAX_TREASURE_LEVEL || c.items < 0) {
		errors.add(line.number, "level must be 1 to " + std::to_string(MAX_TREASURE_LEVEL) + ", items 0 or more");
		return std::nullopt;
	}
	if (!c.gold.empty() && !parseDice(c.gold)) {
		errors.add(line.number, "gold '" + c.gold + "' is no dice (6d10, or a number)");
		return std::nullopt;
	}
	return c;
}

void checkTrap(const std::string& kind, int difficulty, int line, const Tables& tables, MapErrors& errors) {
	if (tables.trap(kind) == nullptr)
		errors.add(line, "unknown trap '" + kind + "' (not in traps.tsv)");
	if (difficulty < 1 || difficulty > MAX_DIFFICULTY)
		errors.add(line, "a difficulty is 1 to " + std::to_string(MAX_DIFFICULTY));
}

void checkChests(const std::vector<PlacedChest>& chests, const Tables& tables, MapErrors& errors) {
	std::map<std::string, int> first;
	for (const PlacedChest& c : chests) {
		if (!first.try_emplace(c.id, c.line).second)
			errors.add(c.line, "chest '" + c.id + "' again (first on line " + std::to_string(first[c.id]) + ")");
		if (!c.trap.empty())
			checkTrap(c.trap, c.trapDifficulty, c.line, tables, errors);
		std::vector<std::string> named = c.holds;
		if (!c.key.empty())
			named.push_back(c.key);
		for (const std::string& id : named)
			if (tables.item(id) == nullptr)
				errors.add(c.line, "unknown item '" + id + "' (not in items/)");
	}
}

void checkLyingItems(const std::vector<LyingItem>& items, const Tables& tables, MapErrors& errors) {
	for (const LyingItem& i : items) {
		const ItemRow* row = tables.item(i.item);
		if (row == nullptr)
			errors.add(i.line, "unknown item '" + i.item + "' (not in items/)");
		else if (row->lies.empty())
			errors.add(i.line, "'" + i.item + "' has no `lies` decor in its items/ file: nothing to draw");
	}
}

std::optional<PlacedMonster> readPlacedMonster(const MapLine& line, bool withY, MapErrors& errors) {
	MapLine head = line; // `once` is a word alone, the line's last (plan region-monster-reset)
	const bool once = head.words.back() == "once";
	if (once)
		head.words.pop_back();
	if (once && withY) {
		errors.add(line.number, "once is for a region: an indoor map's monsters never come back");
		return std::nullopt;
	}
	LineReader r(
		head,
		errors,
		withY ? "monster ID X Y Z [count N] [radius METRES] [id KEY]"
			  : "monster ID X Z [count N] [radius METRES] [wander METRES] [yaw DEG] [id KEY] [once]"
	);
	const size_t zAt = withY ? 4 : 3;
	PlacedMonster m{r.word(1), r.number(2, "x"), r.number(zAt, "z"), 1, 0.f, line.number};
	if (withY)
		m.y = r.number(3, "y");
	m.count = r.optionInteger("count", 1);
	m.radius = r.optionNumber("radius", 0.f);
	if (r.has("wander"))
		m.wander = r.optionNumber("wander", 0.f);
	const bool stands = r.has("yaw"); // plan town-horses
	if (stands)
		m.yaw = r.optionNumber("yaw", 0.f);
	const std::optional<std::string> key = readLineId(r, line.number, errors);
	if (!r.ok() || !key)
		return std::nullopt;
	m.key = *key;
	m.once = once;
	if (m.count < 1 || m.radius < 0.f || m.wander.value_or(0.f) < 0.f) {
		errors.add(
			line.number,
			withY ? "count must be 1 or more, radius 0 or more" : "count must be 1 or more, radius and wander 0 or more"
		);
		return std::nullopt;
	}
	if (stands && (m.count > 1 || m.wander.value_or(0.f) > 0.f)) {
		errors.add(line.number, "a yaw is for one that stands: no count, no wander");
		return std::nullopt;
	}
	if (stands)
		m.wander = 0.f;
	return m;
}

std::string lineKey(std::map<std::string, int>& ordinals, const std::string& row, const std::string& given) {
	const int n = ++ordinals[row]; // counted for a line with an id too: the others keep theirs when it gets one
	return given.empty() ? row + ":" + std::to_string(n) : given;
}

std::string groupKey(const std::string& lineKey, int number) { return lineKey + "#" + std::to_string(number); }

std::optional<std::string> readLineId(const LineReader& r, int line, MapErrors& errors) {
	std::string id = r.optionWord("id", "");
	const bool plain = std::ranges::all_of(id, [](char c) {
		return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
	});
	if (!plain) {
		errors.add(line, "id '" + id + "': lower-case letters, digits and _ only");
		return std::nullopt;
	}
	return id;
}
