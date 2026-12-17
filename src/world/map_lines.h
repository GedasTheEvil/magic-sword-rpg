#ifndef MAP_LINES_H
#define MAP_LINES_H

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The map files' line format (plan map-outdoor, design.md Maps): one keyword per line, one entity per line, words
// apart by spaces or tabs, `#` to the end of the line a comment, numbers in metres. Read here into words; the map
// kinds (region.h) turn them into typed structs, with errors that name the file and line.

// One line with words: its number (1 is the first) and its words, the keyword first.
struct MapLine {
	int number = 0;
	std::vector<std::string> words;
};

// A monster placed on a map (`monster` lines, region.h and indoor.h): a group of `count` spread around (x, z).
struct PlacedMonster {
	std::string id; // a monsters.tsv row
	float x = 0.f, z = 0.f;
	int count = 1; // a group of them
	float radius = 0.f; // spread around (x, z)
	int line = 0;
	float y = 0.f; // indoors (plan bat-cave): a height in the room it stands in, where rooms overlap; outdoors unused
	std::optional<float>
		wander; // metres round its place each wanders (plan village-animals: a pen, a yard); none: its row's
};

// The lines of `text` with words in them: blank and comment-only lines left out.
std::vector<MapLine> splitMapLines(std::string_view text);

// The errors of one file, each as `file:line: message` (the editor's clickable form).
class MapErrors {
  public:
	explicit MapErrors(std::string file) : file(std::move(file)) {}
	void add(int line, const std::string& message);
	void addFile(const std::string& message); // about the file as a whole: `file: message`
	[[nodiscard]] bool empty() const { return list.empty(); }
	[[nodiscard]] const std::vector<std::string>& all() const { return list; }
	[[nodiscard]] const std::string& path() const { return file; }

  private:
	std::string file;
	std::vector<std::string> list;
};

// One line read against its usage, e.g. `model NAME X Z [yaw DEG]`: the keyword, then the words in capitals are
// values (word(1), number(2)...), the lower-case ones literals the line must have there, and each `[key VALUE]` an
// option after them, in any order. A missing or extra word, a wrong literal, an unknown or repeated option is an error
// with the usage in it; so is a value that is not a number where one is read as such. ok() says whether all went well.
class LineReader {
  public:
	LineReader(const MapLine& line, MapErrors& errors, std::string_view usage);
	[[nodiscard]] const std::string& word(size_t i) const;
	// A finite number (`what` names it in the error); 0 after an error.
	float number(size_t i, const char* what);
	int integer(size_t i, const char* what);
	[[nodiscard]] bool has(const std::string& key) const { return options.contains(key); }
	float optionNumber(const std::string& key, float fallback);
	int optionInteger(const std::string& key, int fallback);
	// The option's word as written; the fallback without it.
	[[nodiscard]] std::string optionWord(const std::string& key, const std::string& fallback) const;
	[[nodiscard]] bool ok() const { return good; }

  private:
	const MapLine& line;
	MapErrors& errors;
	std::string usage;
	std::map<std::string, std::string> options;
	bool good = true;
	void fail(const std::string& message);
	float parseNumber(const std::string& text, const char* what);
};

#endif
