#include "scenario_script.h"
#include "timer.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>
#include <cmath>
#include <format>
#include <ranges>

namespace script {

namespace {

constexpr int PARTY = 4; // characters in the party (PARTY_SIZE: the rules, above this library)

constexpr std::array FIELDS = {
	FieldDef{Field::X, "x", false, false, "the party's x, metres from the west edge"},
	FieldDef{Field::Y, "y", false, false, "the height of its feet"},
	FieldDef{Field::Z, "z", false, false, "its z, metres from the north edge"},
	FieldDef{Field::Yaw, "yaw", false, false, "the way it looks, 0 to 360 (0 north, 90 west)"},
	FieldDef{Field::Pitch, "pitch", false, false, "up (above 0) or down"},
	FieldDef{Field::Grounded, "grounded", false, false, "1 on the ground, 0 in the air"},
	FieldDef{Field::Selected, "selected", false, false, "the selected character, 1 to 4 (0: none)"},
	FieldDef{Field::Character, "character", false, false, "whose screen is open, 1 to 4 (0: none)"},
	FieldDef{Field::Spellbook, "spellbook", false, false, "1 while the spellbook is open"},
	FieldDef{
		Field::Info,
		"info",
		false,
		false,
		"1 while the right button holds the info boxes open (plan item-info-box)"
	},
	FieldDef{
		Field::Screen,
		"screen",
		false,
		true,
		"what shows: title, create, game, menu, character, spellbook, building, talk, travel, rest, map, monster, look"
	},
	FieldDef{Field::Map, "map", false, true, "the map the party is on (its folder's name)"},
	FieldDef{Field::Hp, "hp", true, false, "character N's health"},
	FieldDef{Field::Mana, "mana", true, false, "character N's mana"},
	FieldDef{Field::Items, "items", true, false, "the items in character N's grid"},
	FieldDef{Field::Worn, "worn", true, false, "the items on character N's doll"},
	FieldDef{
		Field::Broken,
		"broken",
		true,
		false,
		"character N's broken items, worn and in the grid (plan repair-skill)"
	},
	FieldDef{Field::Gold, "gold", false, false, "the party's gold"},
	FieldDef{
		Field::Reputation,
		"reputation",
		false,
		false,
		"the party's reputation with the faction of the land it is in (plan reputation)"
	},
	FieldDef{Field::Points, "points", true, false, "character N's skill points"},
	FieldDef{Field::Skills, "skills", true, false, "the sum of character N's skill levels"},
	FieldDef{Field::Xp, "xp", true, false, "character N's experience"},
	FieldDef{Field::Level, "level", true, false, "character N's level (plan training-hall)"},
	FieldDef{Field::Alive, "alive", false, false, "the living monsters on the map (plan monster-combat)"},
	FieldDef{Field::Corpses, "corpses", false, false, "the corpses on the map not yet looted"},
	FieldDef{Field::Hostile, "hostile", false, false, "the monsters chasing or biting the party"},
	FieldDef{Field::Hunting, "hunting", false, false, "the monsters after their prey (plan wolves-hunt-deer)"},
	FieldDef{Field::MonsterX, "monster_x", false, false, "the x of the living monster nearest the party"},
	FieldDef{Field::MonsterZ, "monster_z", false, false, "its z"},
	FieldDef{Field::Arrows, "arrows", false, false, "the arrows in the air or stuck (plan free-shot)"},
	FieldDef{
		Field::PracticeArrows,
		"practice_arrows",
		false,
		false,
		"the arrows of an archer's practice, flying or stuck"
	},
	FieldDef{Field::Walkers, "walkers", false, false, "the villagers walking the streets (plan village-walkers)"},
	FieldDef{Field::Plants, "plants", false, false, "the forage plants on the map not yet picked (plan foraging)"},
	FieldDef{Field::Chests, "chests", false, false, "the chests on the map not yet opened (plan dungeon-chests)"},
	FieldDef{
		Field::ChestGold,
		"chest_gold",
		false,
		false,
		"the gold in the open chest, -1 none is open (plan chest-screen)"
	},
	FieldDef{Field::ChestItems, "chest_items", false, false, "the items in the open chest, -1 none is open"},
	FieldDef{
		Field::Traps,
		"traps",
		false,
		false,
		"the traps on the map neither sprung nor disarmed, the chests' too (plan traps-secret-doors)"
	},
	FieldDef{Field::Found, "found", false, false, "the traps and secret doors on the map the party has seen"},
	FieldDef{Field::Quests, "quests", false, false, "the quests given and not done (plan village-quests)"},
	FieldDef{Field::QuestsDone, "quests_done", false, false, "the quests done"},
	FieldDef{
		Field::Bounty,
		"bounty",
		false,
		true,
		"the map's bounty: offered, taken, killed, paid, lapsed, `none` (plan monthly-bounties)"
	},
	FieldDef{Field::Bounties, "bounties", false, false, "the bounties collected"},
	FieldDef{Field::Npc, "npc", false, true, "the person talked to (npcs.tsv's id), `none` (plan village-npcs)"},
	FieldDef{Field::Topic, "topic", false, true, "the topic shown (its id in the talk file), `none`"},
	FieldDef{
		Field::TalkPage,
		"talk_page",
		false,
		false,
		"the talk's tile page, 1 to talk_pages (0: none; plan talk-tiles-fit)"
	},
	FieldDef{Field::TalkPages, "talk_pages", false, false, "the talk's tile pages (0: none)"},
	FieldDef{Field::TalkScroll, "talk_scroll", false, false, "the talk text's lines scrolled by (0: its top)"},
	FieldDef{Field::Clock, "clock", false, false, "the clock's minutes since midnight, 0 to 1440 (plan time-of-day)"},
	FieldDef{Field::Day, "day", false, false, "the clock's day, 1 a new game's first (plan calendar)"},
	FieldDef{Field::Weekday, "weekday", false, false, "the clock's weekday, 1 (First Day) to 7 (plan weekdays)"},
	FieldDef{Field::Food, "food", false, false, "the party's food (plan calendar)"},
	FieldDef{Field::Hired, "hired", false, false, "the hired help with the party (plan hirelings)"},
	FieldDef{Field::Following, "following", false, false, "the quest followers with it"},
	FieldDef{
		Field::Sunlight,
		"sunlight",
		false,
		false,
		"the sun's share the weather leaves, 0 to 1 (plan weather-sunlight; 1 clear, 0.3 overcast)"
	},
	FieldDef{
		Field::Turn,
		"turn",
		false,
		false,
		"the turn mode's phase: 0 off, 1 party attack, 2 party walk, 3 monsters attack, 4 monsters walk"
	},
	FieldDef{
		Field::ViewportW,
		"viewport_w",
		false,
		false,
		"the width of the GL viewport last set (plan create-screen-resize)"
	},
	FieldDef{Field::ViewportH, "viewport_h", false, false, "the height of the GL viewport last set"},
	FieldDef{Field::Music, "music", false, true, "the music track wanted now (its file's name; plan map-music)"},
	FieldDef{Field::Ambience, "ambience", false, true, "the loudest ambience layer now (plan nature-ambience)"},
	FieldDef{
		Field::AnimalSound,
		"animal_sound",
		false,
		true,
		"the last animal sound's file name, none before the first (plan animal-sounds)"
	},
	FieldDef{Field::MouseHeld, "mouse_held", false, false, "1 while the window holds the mouse for free look"},
};

constexpr std::array OPS = {
	std::pair{Op::Lt, "<"},
	std::pair{Op::Le, "<="},
	std::pair{Op::Eq, "=="},
	std::pair{Op::Ne, "!="},
	std::pair{Op::Ge, ">="},
	std::pair{Op::Gt, ">"},
};

std::vector<std::string> split(std::string_view text) {
	std::vector<std::string> words;
	for (auto word : text | std::views::split(' ')) {
		std::string_view w(word.begin(), word.end());
		if (!w.empty())
			words.emplace_back(w);
	}
	return words;
}

// The whole of `text` as a T; none when any of it is not.
template <typename T> std::optional<T> whole(std::string_view text) {
	const std::string own(text);
	T out{};
	const char* end = own.c_str() + own.size();
	const auto [ptr, ec] = std::from_chars(own.c_str(), end, out);
	if (ec != std::errc{} || ptr != end)
		return std::nullopt;
	return out;
}

std::optional<float> number(std::string_view text) {
	const std::optional<float> n = whole<float>(text);
	return n && std::isfinite(*n) ? n : std::nullopt;
}

std::optional<int> member(std::string_view text) {
	const std::optional<int> n = whole<int>(text);
	if (!n || *n < 1 || *n > PARTY)
		return std::nullopt;
	return *n - 1;
}

bool oneOf(std::string_view word, std::initializer_list<std::string_view> words) {
	return std::ranges::find(words, word) != words.end();
}

// Reads `count` numbers from words[from] on into out; false on a missing or bad one.
bool numbers(const std::vector<std::string>& words, size_t from, std::initializer_list<float*> out) {
	size_t i = from;
	for (float* o : out) {
		if (i >= words.size())
			return false;
		const std::optional<float> n = number(words[i++]);
		if (!n)
			return false;
		*o = *n;
	}
	return true;
}

// expect FIELD [N] OP VALUE; the reason it is wrong, empty when right.
std::string parseExpect(Command& c) {
	const std::vector<std::string>& w = c.words;
	if (w.empty())
		return "a field";
	const auto* def = std::ranges::find(FIELDS, std::string_view(w[0]), &FieldDef::name);
	if (def == FIELDS.end())
		return "unknown field '" + w[0] + "'";
	c.field = def->field;
	size_t i = 1;
	if (def->member) {
		const std::optional<int> m = i < w.size() ? member(w[i]) : std::nullopt;
		if (!m)
			return std::string(def->name) + " takes a character's number, 1 to 4";
		c.member = *m;
		i++;
	}
	if (i + 2 != w.size())
		return "FIELD [N] OP VALUE";
	const auto* op = std::ranges::find(OPS, std::string_view(w[i]), &std::pair<Op, const char*>::second);
	if (op == OPS.end())
		return "unknown operator '" + w[i] + "' (< <= == != >= >)";
	c.op = op->first;
	if (def->text) {
		if (c.op != Op::Eq && c.op != Op::Ne)
			return std::string(def->name) + " is text: == or != only";
		c.value = w[i + 1];
		return {};
	}
	const std::optional<float> n = number(w[i + 1]);
	if (!n)
		return "not a number: " + w[i + 1];
	c.a = *n;
	return {};
}

// The shapes several commands share. Each parse function returns the reason the arguments are wrong, empty when right.

std::string parseWord(Command& c) {
	if (c.words.size() != 1)
		return "one word";
	c.word = c.words[0];
	return {};
}

std::string parseNothing(Command& c) { return c.words.empty() ? "" : "no arguments"; }

std::string parseChoice(Command& c, std::initializer_list<std::string_view> choices, const char* why) {
	if (c.words.size() != 1 || !oneOf(c.words[0], choices))
		return why;
	c.word = c.words[0];
	return {};
}

// As many numbers as `out` has, no more.
std::string parseNumbers(const Command& c, std::initializer_list<float*> out, const char* why) {
	return c.words.size() == out.size() && numbers(c.words, 0, out) ? "" : why;
}

// One whole number, `least` or more, into a.
std::string parseWhole(Command& c, int least, const char* why) {
	const std::optional<int> n = c.words.size() == 1 ? whole<int>(c.words[0]) : std::nullopt;
	if (!n || *n < least)
		return why;
	c.a = static_cast<float>(*n);
	return {};
}

// A character's number, then words up to `least` to `most` in all.
std::string parseMember(Command& c, size_t least, size_t most) {
	const std::optional<int> m = c.words.empty() ? std::nullopt : member(c.words[0]);
	if (c.words.size() < least || c.words.size() > most || !m)
		return "a character's number (1 to 4) first";
	c.member = *m;
	return {};
}

std::string parseMemberWord(Command& c) { return parseMember(c, 2, 2); }

// A character's number and a whole one, 0 or more, into a.
std::string parseMemberAmount(Command& c, const char* why) {
	if (std::string wrong = parseMember(c, 2, 2); !wrong.empty())
		return wrong;
	const std::optional<int> amount = whole<int>(c.words[1]);
	if (!amount || *amount < 0)
		return why;
	c.a = static_cast<float>(*amount); // exact below 2^24
	return {};
}

std::string parseMemberPoints(Command& c) { return parseMemberAmount(c, "N AMOUNT: skill points, 0 or more"); }

std::string parseDegrees(Command& c) { return parseNumbers(c, {&c.a}, "DEG"); }

std::string parseSize(Command& c) {
	const std::vector<std::string>& w = c.words;
	const size_t x = w.size() == 1 ? w[0].find('x') : std::string::npos;
	if (x == std::string::npos)
		return "WxH, as 1280x720";
	const std::optional<float> width = number(std::string_view(w[0]).substr(0, x));
	const std::optional<float> height = number(std::string_view(w[0]).substr(x + 1));
	if (!width || !height || *width < 1.f || *height < 1.f)
		return "WxH, as 1280x720";
	c.a = *width;
	c.b = *height;
	return {};
}

std::string parseClick(Command& c) {
	const std::vector<std::string>& w = c.words;
	c.right = w.size() == 3 && w[2] == "right";
	return (w.size() == 2 || c.right) && numbers(w, 0, {&c.a, &c.b}) ? "" : "X Y [right]: percent of the window";
}

// The commands with a shape of their own.

std::string parsePlot(Command& c) { // plan map-stages; member: the days left, 0 built, -1 burnt
	const std::vector<std::string>& w = c.words;
	const std::optional<int> days = w.size() == 3 ? whole<int>(w[2]) : std::nullopt;
	if (w.size() != 3 || (w[2] != "built" && w[2] != "burnt" && (!days || *days < 1)))
		return "ID BUILDING built|burnt|DAYS (1 or more, till it is ready)";
	c.word = w[0];
	c.value = w[1];
	c.member = w[2] == "built" ? 0 : days.value_or(-1);
	return {};
}

std::string parseBounty(Command& c) { // plan monthly-bounties; member 1: killed
	const std::vector<std::string>& w = c.words;
	const bool killed = w.size() == 4 && w[3] == "killed";
	if ((w.size() != 3 && !killed) || !numbers(w, 1, {&c.a, &c.b}))
		return "MONSTER X Z [killed]: a monsters.tsv row, where on the start map";
	c.word = w[0];
	c.member = killed ? 1 : 0;
	return {};
}

std::string parseVisited(Command& c) { // member: days ago (plan region-monster-reset)
	const std::vector<std::string>& w = c.words;
	const std::optional<int> days = w.size() == 2 ? whole<int>(w[1]) : std::optional(0);
	if (w.empty() || w.size() > 2 || !days || *days < 0)
		return "MAP [DAYS] (0 or more, since the first visit)";
	c.word = w[0];
	c.member = *days;
	return {};
}

std::string parseQuest(Command& c) { // member 1: done (plan travel-locks), 2: met (plan promotion-quests)
	const std::vector<std::string>& w = c.words;
	if (w.empty() || w.size() > 2 || (w.size() == 2 && w[1] != "done" && w[1] != "met"))
		return "ID [met|done]";
	c.word = w[0];
	c.member = w.size() < 2 ? 0 : w[1] == "done" ? 1 : 2;
	return {};
}

std::string parseReputation(Command& c) { // plan reputation
	const std::optional<int> n = c.words.size() == 2 ? whole<int>(c.words[1]) : std::nullopt;
	if (!n)
		return "FACTION N: factions.tsv's id, the points (below 0 too)";
	c.word = c.words[0];
	c.a = static_cast<float>(*n);
	return {};
}

std::string parseTime(Command& c) {
	const std::optional<int> minute = c.words.size() == 1 ? parseClock(c.words[0]) : std::nullopt;
	if (!minute)
		return "HH:MM, 00:00 to 23:59";
	c.member = *minute;
	return {};
}

std::string parseDate(Command& c) {
	const std::vector<std::string>& w = c.words;
	for (size_t i = 0; i < 3 && w.size() == 3; i++)
		if (const std::optional<int> n = whole<int>(w[i]))
			c.date[i] = *n;
	// The month's length: the calendar's (src/world/calendar.h), checked as the game starts.
	if (w.size() != 3 || c.date[0] < 1 || c.date[0] > 31 || c.date[1] < 1 || c.date[1] > 12 || c.date[2] < 1)
		return "DAY MONTH YEAR: 25 5 1250 (the month 1 to 12)";
	return {};
}

std::string parseClass(Command& c) { // plan tier3-perks
	const std::vector<std::string>& w = c.words;
	const std::optional<int> m = w.empty() ? std::nullopt : member(w[0]);
	const std::optional<int> level = w.size() == 3 ? whole<int>(w[2]) : std::optional<int>(0);
	if (!m || w.size() < 2 || w.size() > 3 || !level || (w.size() == 3 && *level < 1))
		return "N CLASS [LEVEL]: a character (1 to 4), a classes.tsv row, its level (1 or more)";
	c.member = *m;
	c.word = w[1];
	c.a = static_cast<float>(*level);
	return {};
}

std::string parseWait(Command& c) {
	const std::optional<int> t = c.words.size() == 1 ? parseDuration(c.words[0]) : std::nullopt;
	if (!t)
		return "T: ticks, 500ms or 2s";
	c.ticks = *t;
	return {};
}

std::string parseWalk(Command& c) {
	const std::vector<std::string>& w = c.words;
	if (w.size() != 2 || !oneOf(w[0], {"forward", "back", "left", "right"}) || !numbers(w, 1, {&c.a}) || c.a <= 0.f)
		return "forward|back|left|right and the metres (above 0)";
	c.word = w[0];
	return {};
}

std::string parseGo(Command& c) { // plan scenario-goto
	if (c.words.size() == 2 && oneOf(c.words[0], {"door", "npc", "chest"})) {
		c.word = c.words[0];
		c.value = c.words[1];
		return {};
	}
	if (c.words.size() == 1 && c.words[0] == "bounty") { // plan monthly-bounties
		c.word = c.words[0];
		return {};
	}
	return parseNumbers(c, {&c.a, &c.b}, "X Z, bounty, or door, npc or chest and its id");
}

std::string parseTurn(Command& c) {
	const std::vector<std::string>& w = c.words;
	if (w.size() != 2 || !oneOf(w[0], {"left", "right"}) || !numbers(w, 1, {&c.a}))
		return "left|right DEG";
	c.word = w[0];
	return {};
}

std::string parseHold(Command& c) {
	const std::optional<int> t = c.words.size() == 2 ? parseDuration(c.words[1]) : std::nullopt;
	if (!t)
		return "KEY T: a key's name and ticks, 500ms or 2s";
	c.word = c.words[0];
	c.ticks = *t;
	return {};
}

std::string parseType(Command& c) { // the rest of the line, its blanks too
	const size_t at = c.text.find(' ');
	if (at == std::string::npos)
		return "the text to type";
	c.word = c.text.substr(at + 1);
	return {};
}

std::string parseTile(Command& c) {
	for (const std::string& word : c.words)
		c.word += (c.word.empty() ? "" : " ") + word;
	return c.words.empty() ? "the tile's title or id" : "";
}

std::string parseTake(Command& c) { // plan chest-screen
	return parseWord(c).empty() ? "" : "ITEM (its id), gold or all: from the open chest";
}

std::string parseRelease(Command& c) {
	c.right = c.words.size() == 1 && c.words[0] == "right";
	return c.words.empty() || c.right ? "" : "[right]";
}

std::string parseWheel(Command& c) {
	constexpr const char* WHY = "X Y N: percent of the window, N notches (up above 0, down below)";
	std::string wrong = parseNumbers(c, {&c.a, &c.b, &c.c}, WHY);
	return wrong.empty() && (c.c == 0.f || std::floor(c.c) != c.c) ? WHY : wrong;
}

std::string parseShot(Command& c) {
	if (std::string wrong = parseWord(c); !wrong.empty())
		return wrong;
	const bool fileName = std::ranges::all_of(c.word, [](char ch) {
		return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '-' || ch == '_';
	});
	return fileName ? "" : "a file name: letters, digits, - and _";
}

constexpr std::array COMMANDS = {
	CommandDef{Cmd::Map, "map", "NAME|DIR", true, false, parseWord},
	CommandDef{
		Cmd::At,
		"at",
		"X Z",
		true,
		false,
		[](Command& c) { return parseNumbers(c, {&c.a, &c.b}, "X Z in metres"); }
	},
	CommandDef{Cmd::Entrance, "entrance", "ID", true, false, parseWord},
	CommandDef{
		Cmd::Party,
		"party",
		"default|create|menu",
		true,
		false,
		[](Command& c) { return parseChoice(c, {"default", "create", "menu"}, "default, create or menu"); }
	},
	CommandDef{Cmd::Give, "give", "N ITEM", true, false, parseMemberWord},
	CommandDef{Cmd::Without, "without", "ITEM", true, false, parseWord},
	CommandDef{Cmd::Wear, "wear", "N ITEM", true, false, parseMemberWord},
	CommandDef{
		Cmd::Skill,
		"skill",
		"N SKILL RANK [LEVEL]",
		true,
		false,
		[](Command& c) { return parseMember(c, 3, 4); }
	},
	CommandDef{Cmd::Condition, "condition", "N CONDITION", true, false, parseMemberWord},
	CommandDef{Cmd::Spell, "spell", "N SPELL", true, false, parseMemberWord},
	CommandDef{Cmd::Quick, "quick", "N SPELL", true, false, parseMemberWord},
	CommandDef{Cmd::Points, "points", "N AMOUNT", true, false, parseMemberPoints},
	CommandDef{Cmd::Health, "health", "N AMOUNT", true, false, parseMemberPoints},
	CommandDef{Cmd::Mana, "mana", "N AMOUNT", true, false, parseMemberPoints},
	CommandDef{Cmd::Class, "class", "N CLASS [LEVEL]", true, false, parseClass},
	CommandDef{
		Cmd::Xp,
		"xp",
		"N AMOUNT",
		true,
		false,
		[](Command& c) { return parseMemberAmount(c, "N AMOUNT: experience, 0 or more"); }
	},
	CommandDef{Cmd::Award, "award", "N ID", true, false, parseMemberWord},
	CommandDef{Cmd::Know, "know", "ID", true, false, parseWord},
	CommandDef{Cmd::Forget, "forget", "ID", true, false, parseWord},
	CommandDef{Cmd::Quest, "quest", "ID [met|done]", true, false, parseQuest},
	CommandDef{Cmd::Reputation, "reputation", "FACTION N", true, false, parseReputation},
	CommandDef{
		Cmd::Path,
		"path",
		"christian|pagan",
		true,
		false,
		[](Command& c) { return parseChoice(c, {"christian", "pagan"}, "christian or pagan"); }
	},
	CommandDef{
		Cmd::Gold,
		"gold",
		"N",
		true,
		false,
		[](Command& c) { return parseWhole(c, 0, "N: the party's gold, 0 or more"); }
	},
	CommandDef{
		Cmd::Food,
		"food",
		"N",
		true,
		false,
		[](Command& c) { return parseWhole(c, 0, "N: the party's food, 0 or more"); }
	},
	CommandDef{Cmd::Hire, "hire", "NPC", true, false, parseWord},
	CommandDef{Cmd::Follow, "follow", "NPC", true, false, parseWord},
	CommandDef{Cmd::Keeper, "keeper", "NPC", true, false, parseWord},
	CommandDef{Cmd::Visited, "visited", "MAP [DAYS]", true, false, parseVisited},
	CommandDef{Cmd::Plot, "plot", "ID BUILDING built|burnt|DAYS", true, false, parsePlot},
	CommandDef{Cmd::Cleared, "cleared", "KEY", true, false, parseWord},
	CommandDef{Cmd::Bounty, "bounty", "MONSTER X Z [killed]", true, false, parseBounty},
	CommandDef{Cmd::Time, "time", "HH:MM", true, false, parseTime},
	CommandDef{Cmd::Date, "date", "DAY MONTH YEAR", true, false, parseDate},
	CommandDef{
		Cmd::Day,
		"day",
		"N",
		true,
		false,
		[](Command& c) { return parseWhole(c, 1, "N: the clock's day, 1 or more"); }
	},
	CommandDef{
		Cmd::Weather,
		"weather",
		"clear|few|cloudy|overcast|rain|snow|mist",
		true,
		false,
		[](Command& c) {
			return parseChoice(
				c,
				{"clear", "few", "cloudy", "overcast", "rain", "snow", "mist"},
				"clear, few, cloudy, overcast, rain, snow or mist"
			);
		}
	},
	CommandDef{Cmd::Character, "character", "N", true, false, [](Command& c) { return parseMember(c, 1, 1); }},
	CommandDef{Cmd::Size, "size", "WxH", true, false, parseSize},
	CommandDef{Cmd::Face, "face", "DEG", true, true, parseDegrees},
	CommandDef{Cmd::Look, "look", "DEG", true, true, parseDegrees},
	CommandDef{Cmd::Wait, "wait", "T", false, true, parseWait},
	CommandDef{Cmd::Walk, "walk", "forward|back|left|right M", false, true, parseWalk},
	CommandDef{Cmd::Go, "go", "X Z | door|npc|chest ID | bounty", false, true, parseGo},
	CommandDef{Cmd::Turn, "turn", "left|right DEG", false, true, parseTurn},
	CommandDef{Cmd::Hold, "hold", "KEY T", false, true, parseHold},
	CommandDef{Cmd::Key, "key", "KEY", false, true, parseWord},
	CommandDef{Cmd::Type, "type", "TEXT", false, true, parseType},
	CommandDef{Cmd::Resize, "resize", "WxH", false, true, parseSize},
	CommandDef{Cmd::Click, "click", "X Y [right]", false, true, parseClick},
	CommandDef{Cmd::Tile, "tile", "NAME", false, true, parseTile},
	CommandDef{Cmd::Take, "take", "ITEM|gold|all", false, true, parseTake},
	CommandDef{Cmd::Press, "press", "X Y [right]", false, true, parseClick},
	CommandDef{Cmd::Release, "release", "[right]", false, true, parseRelease},
	CommandDef{
		Cmd::Drag,
		"drag",
		"X1 Y1 X2 Y2",
		false,
		true,
		[](Command& c) { return parseNumbers(c, {&c.a, &c.b, &c.c, &c.d}, "X1 Y1 X2 Y2: percent of the window"); }
	},
	CommandDef{Cmd::Wheel, "wheel", "X Y N", false, true, parseWheel},
	CommandDef{
		Cmd::Mouse,
		"mouse",
		"DX DY",
		false,
		true,
		[](Command& c) {
			return parseNumbers(c, {&c.a, &c.b}, "DX DY: the mouse moved by pixels (right and down above 0)");
		}
	},
	CommandDef{Cmd::Use, "use", "", false, true, parseNothing},
	CommandDef{Cmd::Attack, "attack", "", false, true, parseNothing},
	CommandDef{Cmd::Kill, "kill", "", false, true, parseNothing},
	CommandDef{Cmd::Respawn, "respawn", "", false, true, parseNothing},
	CommandDef{Cmd::Shot, "shot", "NAME", false, true, parseShot},
	CommandDef{Cmd::Expect, "expect", "FIELD [N] OP VALUE", false, true, parseExpect},
};

std::string_view trim(std::string_view s) {
	while (!s.empty() && (s.front() == ' ' || s.front() == '\t'))
		s.remove_prefix(1);
	while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
		s.remove_suffix(1);
	return s;
}

} // namespace

std::span<const CommandDef> commandDefs() { return COMMANDS; }
std::span<const FieldDef> fieldDefs() { return FIELDS; }

std::optional<int> parseDuration(std::string_view text) {
	int scale = 0; // ms per unit; 0: ticks
	if (text.ends_with("ms")) {
		scale = 1;
		text.remove_suffix(2);
	} else if (text.ends_with("s")) {
		scale = 1000;
		text.remove_suffix(1);
	}
	const std::optional<float> n = number(text);
	if (!n || *n < 0.f)
		return std::nullopt;
	if (scale == 0)
		return std::floor(*n) == *n ? std::optional<int>(static_cast<int>(*n)) : std::nullopt;
	return static_cast<int>(std::ceil(*n * static_cast<float>(scale) / static_cast<float>(TICK_MS)));
}

bool compare(float actual, Op op, float expected) {
	switch (op) {
	case Op::Lt:
		return actual < expected;
	case Op::Le:
		return actual <= expected;
	case Op::Eq:
		return actual == expected;
	case Op::Ne:
		return actual != expected;
	case Op::Ge:
		return actual >= expected;
	case Op::Gt:
		return actual > expected;
	}
	return false;
}

const char* opName(Op op) { return std::ranges::find(OPS, op, &std::pair<Op, const char*>::first)->second; }

std::optional<Script> parse(std::string_view text, std::vector<std::string>& errors) {
	Script s;
	const size_t before = errors.size();
	bool running = false; // a run command came: no more setup
	int line = 0;
	for (auto part : text | std::views::split('\n')) {
		line++;
		std::string_view l(part.begin(), part.end());
		if (const size_t hash = l.find('#'); hash != std::string_view::npos)
			l = l.substr(0, hash);
		std::string clean(trim(l));
		std::ranges::replace(clean, '\t', ' ');
		if (clean.empty())
			continue;
		std::vector<std::string> words = split(clean);
		const auto* def = std::ranges::find(COMMANDS, std::string_view(words[0]), &CommandDef::name);
		if (def == COMMANDS.end()) {
			errors.push_back(std::format("line {}: unknown command '{}'", line, words[0]));
			continue;
		}
		if (!def->run && running) {
			errors.push_back(
				std::format("line {}: {} is a setup command: before the first run command", line, def->name)
			);
			continue;
		}
		Command c{def->cmd, line, clean, {words.begin() + 1, words.end()}};
		if (const std::string why = def->parse(c); !why.empty()) {
			errors.push_back(std::format("line {}: {} {}: {}", line, def->name, def->usage, why));
			continue;
		}
		if (!def->setup && !running) {
			running = true;
			s.setupEnd = s.commands.size();
		}
		s.commands.push_back(std::move(c));
	}
	if (!running)
		s.setupEnd = s.commands.size();
	if (errors.size() > before)
		return std::nullopt;
	return s;
}

namespace {

// Case ignored for ASCII letters; others (Baltic ones) as written.
bool sameText(std::string_view a, std::string_view b) {
	return std::ranges::equal(a, b, [](char x, char y) {
		return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
	});
}

// "Trade (trade), Herbs (herbs)": the tiles on the page that shows, or the others.
std::string tileList(std::span<const Tile> tiles, bool shown) {
	std::string out;
	for (const Tile& t : tiles)
		if (t.shown == shown)
			out += std::format("{}{} ({})", out.empty() ? "" : ", ", t.title, t.names.empty() ? "" : t.names.front());
	return out;
}

} // namespace

const Tile* findTile(std::span<const Tile> tiles, std::string_view name, std::string& why) {
	std::vector<const Tile*> found;
	for (const Tile& t : tiles)
		if (sameText(t.title, name) ||
			std::ranges::any_of(t.names, [name](const std::string& n) { return sameText(n, name); }))
			found.push_back(&t);
	if (found.size() == 1)
		return found.front();
	if (found.empty()) {
		const std::string here = tileList(tiles, true), elsewhere = tileList(tiles, false);
		why = std::format("no tile '{}'; shown: {}", name, here.empty() ? "none" : here);
		if (!elsewhere.empty())
			why += "; on other pages: " + elsewhere;
		return nullptr;
	}
	why = std::format("{} tiles are '{}':", found.size(), name);
	for (const Tile* t : found)
		why += std::format(" {} ({})", t->title, t->names.empty() ? "" : t->names.back());
	return nullptr;
}

const Tile* tileAt(std::span<const Tile> tiles, float x, float y) {
	const auto it = std::ranges::find_if(tiles, [x, y](const Tile& t) {
		return t.shown && std::abs(x - t.x) <= t.w / 2 && std::abs(y - t.y) <= t.h / 2;
	});
	return it == tiles.end() ? nullptr : &*it;
}

bool viewNeeded(const ViewFrame& frame) {
	return frame.shot || frame.picture || frame.drawnHere < VIEW_FIRST_FRAMES || frame.sinceDrawn >= VIEW_EVERY_TICKS ||
		   (frame.sun && frame.toShot <= VIEW_GLARE_TICKS);
}

int ticksToShot(const Script& script, size_t next, int waitLeft) {
	int ticks = 0;
	for (size_t i = next; i < script.commands.size(); i++) {
		const Command& c = script.commands[i];
		if (c.cmd == Cmd::Shot)
			return ticks;
		if (c.cmd == Cmd::Wait || c.cmd == Cmd::Hold)
			ticks += i == next && waitLeft >= 0 ? waitLeft : c.ticks;
	}
	return NO_SHOT;
}

} // namespace script
