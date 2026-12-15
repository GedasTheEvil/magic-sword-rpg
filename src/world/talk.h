#ifndef TALK_H
#define TALK_H

#include "map_lines.h"
#include "tables.h"
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// What a person says (plans village-npcs, village-walkers): content/talk/<id>.txt, a file per person (npcs.tsv's
// `talk`), plain lines so that quests and shops can add topics. A keyword line starts a block, the lines under it are
// its text (joined by spaces; an empty line starts a new paragraph); `#` lines are comments:
//
//   greeting               what they say when picked
//   line                   one of a pool: a random one is the greeting (villagers who share one file)
//   topic ID TITLE...      a topic: its tile's title, then its text
//   teaches ID             alone on its line, no text: they teach knowledge ID for gold (plan knowledge; its row in
//                          knowledge.tsv, checked by checkTeachers in src/rules/knowledge.h)
//
// A person needs a greeting or a line. GL-free; tests/unit/talk_test.cpp.

constexpr const char* TALK_DIR = CONTENT_DIR "talk";

struct Topic {
	std::string id, title, text;
	int line = 0;
};

struct Teaching {
	std::string id; // a knowledge
	int line = 0;
};

struct Talk {
	std::string greeting;
	std::vector<std::string> lines; // the pool
	std::vector<Topic> topics;
	std::vector<Teaching> teaches; // plan knowledge

	// The greeting; from the pool the one `pick` chooses (any number, taken modulo).
	[[nodiscard]] std::string greet(unsigned pick) const;
	[[nodiscard]] const Topic* topic(std::string_view id) const;
};

// One file's text; its errors (a block without text, a topic again or without a title, text before any keyword, no
// greeting and no line, a `teaches` without an id or again) into `errors`.
Talk parseTalk(std::string_view text, MapErrors& errors);

// The talk of every person in the tables, by talk id, from `dir` (TALK_DIR): a missing file is an error on the
// person's row (npcs.tsv); the files' own errors as `dir/vaidotas.txt:3: ...`.
std::map<std::string, Talk>
loadTalk(const std::string& dir, const Tables& tables, const std::string& tablesDir, std::vector<std::string>& errors);

#endif
