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

class MapErrors;
struct Tables;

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
	std::string key; // its `id` option (lineKey); empty: none given
	// Plan town-horses: it stands at its place looking this way (0 north, anticlockwise from above: a horse before its
	// wagon), one alone, and never wanders; none: any way.
	std::optional<float> yaw;
	bool once = false; // ends in `once`: killed, it stays dead (plan region-monster-reset); outdoors only
};

// A decor model placed on a map (`decor` lines, region.h and indoor.h): `decor ID X Z [yaw DEG]` outdoors (on the
// ground), `decor ID X Y Z [yaw DEG]` indoors (y: the model's base).
struct PlacedDecor {
	std::string id; // a decor.tsv row
	float x = 0.f, z = 0.f, yawDeg = 0.f; // yaw: anticlockwise seen from above, 0 as modelled
	int line = 0;
	float y = 0.f; // indoors the model's base; outdoors unused (the ground's height)
};

// An item lying on a map (plan promotion-quests: a quest's, the broken bell by the road): `item ID X Z [yaw DEG] [id
// KEY] [returns]` outdoors (on the ground), `item ID X Y Z ...` indoors. Drawn as its row's `lies` decor row, taken
// once (src/rules/forage.h). `id`: its stable key (lineKey). `returns` (plan map-items): the region's reset lays it
// there again.
struct LyingItem {
	std::string item; // an items/ row with a `lies`
	float x = 0.f, z = 0.f, yawDeg = 0.f;
	int line = 0;
	float y = 0.f; // indoors its base; outdoors unused (the ground's height)
	std::string key; // its `id` option; empty: none given
	bool returns = false; // a region's alone
};

// The row lineKey counts a lying item by: its own prefix, for a forage line of the same item counts apart.
[[nodiscard]] inline std::string lyingRow(const LyingItem& i) { return "item-" + i.item; }

// A treasure chest (plan dungeon-chests, src/rules/chests.h): `chest ID X Z level N [yaw DEG] [gold DICE] [items N]
// [key ITEM] [trap KIND DIFFICULTY] [holds ITEM...]` outdoors (on the ground), `chest ID X Y Z level N ...` indoors.
// Opened once: gold, N rolled items of the treasure level (1 to 6) and those it `holds`.
constexpr float CHEST_REACH = 2.f; // metres from the party's middle to a chest's: it opens it
struct PlacedChest {
	std::string id; // what a save names it by
	float x = 0.f, z = 0.f, yawDeg = 0.f; // its front to the south at 0
	int line = 0;
	float y = 0.f; // indoors its base; outdoors unused until the game sets it (the ground's height)
	int level = 1;
	std::string gold; // dice (parseDice); empty: the level's (chestGold)
	int items = 1;
	std::string key; // an item some member must carry; empty: none
	std::vector<std::string> holds; // items/ rows
	// `trap KIND DIFFICULTY` (plan traps-secret-doors, src/rules/traps.h): a traps.tsv row; empty: none.
	std::string trap;
	int trapDifficulty = 0;
	std::string
		from; // `from QUEST` (plan bandit-lair): indoors, there once the quest is done (stageIndoor); empty: always
};

constexpr int MAX_DIFFICULTY = 20; // a trap's or a secret door's: 1 to this
// A trap's kind and difficulty: the row there, the number in its range; else an error on `line`.
void checkTrap(const std::string& kind, int difficulty, int line, const Tables& tables, MapErrors& errors);

// One map line of the header (plan map-common): its value and its line; line 0: not in the file (none, or inherited).
struct HeaderValue {
	std::string value;
	int line = 0;
	bool none = false; // its line, own or inherited, says `none` (plan map-music: no track, not the default one)
};

// What both map kinds say about the map as a whole (plan map-common, design.md Maps): `region NAME` / `indoor NAME`,
// `title WORDS...` (the name shown; none: its name), `faction ID` (plan reputation), `music FILE` (plan map-music),
// `ambience ID` (plan nature-ambience), `wake MAP` (where the party wakes after it went down: that map's start),
// `hostile [until QUEST]` (a region's only, plan food-as-days: a rest eats more; the value is the quest), `tax N`
// (percent on every lesson's price, 0 to 100; plan lesson-prices). Each once. `none` as faction, music, ambience or
// wake: none, and not inherited.
struct MapHeader {
	HeaderValue name, title, faction, music, ambience, wake, hostile, tax;
};

// Reads `line` into `header` when it is a header line (true; its errors added), else false. `nameKeyword`: `region` or
// `indoor`.
bool readHeaderLine(const MapLine& line, std::string_view nameKeyword, MapHeader& header, MapErrors& errors);
// Only the header lines of a map file's text, the other lines skipped, no errors (an indoor map reads its region's).
MapHeader readMapHeader(std::string_view text, std::string_view nameKeyword);
// The header's tax in percent; 0 without the line.
[[nodiscard]] int taxOf(const MapHeader& header);
// An indoor map's faction, tax, music, ambience and wake from the region its exit leads to, where it has no line of its
// own.
void inheritHeader(MapHeader& own, const MapHeader& from);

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

// Whether a once-only line is seen the first time; else an error naming where it was first ("'water' again (first on
// line 7)"). `seenAt`: 0 until seen.
bool firstTime(int& seenAt, const MapLine& line, MapErrors& errors);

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

// The `decor` and `monster` lines of both kinds (plan map-common): `withY` indoors (X Y Z), outdoors X Z with a
// monster's `wander`. None after an error (added).
std::optional<PlacedDecor> readPlacedDecor(const MapLine& line, bool withY, MapErrors& errors);
std::optional<PlacedMonster> readPlacedMonster(const MapLine& line, bool withY, MapErrors& errors);
std::optional<LyingItem> readLyingItem(const MapLine& line, bool withY, MapErrors& errors);
std::optional<PlacedChest> readPlacedChest(const MapLine& line, bool withY, MapErrors& errors);
// Each one's id its own, its items (`holds`, `key`) in items/.
void checkChests(const std::vector<PlacedChest>& chests, const Tables& tables, MapErrors& errors);
// Each one's item in items/ with a `lies` decor row; else an error on its line.
void checkLyingItems(const std::vector<LyingItem>& items, const Tables& tables, MapErrors& errors);

// Stable keys (plan game-state-complete, development.md Saved data): what a save names a placed line's things by
// (a monster's kill, a forage spot's pick), kept when a line is added or moved. A line's key is its `id KEY` option
// when given (lower-case letters, digits, `_`; readLineId), else its row id and its ordinal among the map's lines of
// that row ("rat:2", the second rat line); `ordinals` counts them, one per map and kind. A thing of the line: its key,
// `#` and its number in the line's group ("rat:2#0").
[[nodiscard]] std::string
lineKey(std::map<std::string, int>& ordinals, const std::string& row, const std::string& given);
[[nodiscard]] std::string groupKey(const std::string& lineKey, int number);
// A line's `id` option (empty without one); none, the error added, when it has other characters.
[[nodiscard]] std::optional<std::string> readLineId(const LineReader& r, int line, MapErrors& errors);
// The given ids of a map's lines of one kind: one given twice is an error on its second line.
template <class Placed> void checkLineIds(const std::vector<Placed>& lines, MapErrors& errors) {
	std::map<std::string, int> first;
	for (const Placed& p : lines)
		if (!p.key.empty() && !first.try_emplace(p.key, p.line).second)
			errors.add(p.line, "id '" + p.key + "' again (first on line " + std::to_string(first[p.key]) + ")");
}

#endif
