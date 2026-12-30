#ifndef TALK_H
#define TALK_H

#include "map_lines.h"
#include "tables_fwd.h"
#include "rule_names.h"
#include "../core/paths.h"
#include <cstdint>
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
//   learn SKILL            alone on its line: they teach that skill (skills.tsv's id), none to normal, for gold (plan
//                          skill-teachers; src/rules/skill_teachers.h)
//   trains MAX             alone on its line: a training hall's master, who trains a character's next level for
//                          gold up to level MAX (plan training-hall; src/rules/training.h)
//   trains SKILL RANK      alone on its line: they teach that skill's rank (expert, master, grandmaster) for gold (plan
//                          rank-trainers; src/rules/rank_trainers.h); master of an elemental or a self school goes on
//                          with the teacher's path, `trains fire master pagan` (christian or pagan; plan path-choice)
//   needs GATE...          right under a greeting or a topic line, before its text (plan talk-options): it shows
//                          only while every gate holds; `quest:ID` (given), `quest:ID:done` (rewarded), `turn:ID` (a
//                          story turn reached, plan saturn-signs: src/rules/turns.h), `item:ID` (a
//                          member carries it), `follower:ID` (person ID follows the party; plan hirelings), `away:ID`
//                          (they follow it, are hired, or stay where they were left; plan fort-church). Evaluated and
//                          checked in src/rules/talk_options.h.
//   admit GATE...          alone on its line (plan kernave-duke): a person behind a door keeper, shown on their
//                          building's screen only while every gate of one `admit` line holds (the gates as `needs`');
//                          none: always shown. The steward lets the party in to the duke: `admit
//                          item:invitation_letter`, `admit quest:answer_call:done`.
//
//   hire PROFESSION        alone on its line: the party can hire them as that (hirelings.tsv; plan hirelings,
//                          src/rules/hirelings.h)
//   follow ID              right under a topic line, before its text: taking the topic, person ID (npcs.tsv) joins the
//                          party as a follower. Not shown while they are away; a craftsman of a quest's building only
//                          while it wants one of their trade (src/rules/builders.h; plan fort-church)
//   price GOLD             as `follow`: what taking the topic costs, on its tile with a coin (plan fort-church)
//   stays ID X Z           as `follow`: follower ID stays at (X, Z) on the map of this talk
//   bounty REGION STEP     they pay the month's bounty of that region (plan monthly-bounties, src/rules/bounties.h);
//                          under it what they say: STEP `offer` when it is taken, `waiting` asked again before the
//                          monster is dead, `done` at the reward; all three. In the text {monster} is "a pack leader",
//                          {place} "in the woods, some 250 paces to the north-east", {gold} "400", {time} "before the
//                          month is out"
//
// A person needs a greeting without gates or a line; gated greetings come before it, the first that holds wins.
// GL-free; tests/unit/talk_test.cpp.

constexpr const char* TALK_DIR = CONTENT_DIR "talk";

// A gate on a topic or a greeting (plan talk-options): what the party must have for it to show.
struct TalkNeed {
	enum class Kind : std::uint8_t { Quest, QuestDone, Item, Follower, Away };
	Kind kind = Kind::Quest;
	std::string id; // a quests.tsv, an items/ or an npcs.tsv id
	int line = 0;
};

struct Topic {
	std::string id, title, text;
	int line = 0;
	std::vector<TalkNeed> needs; // none: always shown
	std::string follow, stays; // plan hirelings: who joins the party, who leaves it, taken; empty: nobody
	float stayX = 0.f, stayZ = 0.f; // where
	int price = 0; // plan fort-church: gold, paid as it is taken; 0: free
	// Plan fort-buildings: the speaker leaves their place to keep `keeps`, a building of the party's fort, as `keeper`,
	// an npcs.tsv row of their own there; `takes`: an items/ id the party gives for it. Empty: neither.
	std::string keeps, keeper, takes;
};

// A greeting with gates: said instead of the plain one while they hold.
struct GatedGreeting {
	std::string text;
	std::vector<TalkNeed> needs;
};

struct Teaching {
	std::string id; // a knowledge
	int line = 0;
};

struct SkillTeaching {
	Skill skill = Skill::None;
	int line = 0;
};

struct RankTeaching {
	Skill skill = Skill::None;
	Rank rank = Rank::Expert;
	int line = 0;
	Path path = Path::None; // the teacher's, where each path has its own (taughtByPath)
};

// A bounty's giver (plan monthly-bounties): what they say at each step.
struct BountyWords {
	std::string region; // the map's folder; empty: they give none
	std::string offer, waiting, done;
	int line = 0;
};

struct Talk {
	std::string greeting;
	std::vector<GatedGreeting> gated; // the file's order: the first whose gates hold is the greeting
	std::vector<std::string> lines; // the pool
	std::vector<Topic> topics;
	std::vector<Teaching> teaches; // plan knowledge
	std::vector<SkillTeaching> skills; // plan skill-teachers: the `learn` lines
	std::vector<RankTeaching> ranks; // plan rank-trainers: the `trains SKILL RANK` lines
	std::string hire; // plan hirelings: the profession they can be hired as; empty: not for hire
	int hireLine = 0;
	BountyWords bounty;
	bool steward = false; // plan fort-buildings: the party's fort is run with them (fort_page.h)
	int trains = 0; // plan training-hall: the highest level they train, 0 none
	std::vector<std::vector<TalkNeed>> admits; // plan kernave-duke: the ways in, any one enough; none: always in

	// The greeting without gates; from the pool the one `pick` chooses (any number, taken modulo).
	[[nodiscard]] std::string greet(unsigned pick) const;
	[[nodiscard]] const Topic* topic(std::string_view id) const;
};

// One file's text; its errors (a block without text, a topic again or without a title, text before any keyword, no
// greeting and no line, a `teaches` without an id or again, a `learn` without a skill or again, a `trains` without a
// level or a skill and its rank, or again, a `needs` not right under a greeting or a topic or with a bad gate, an
// `admit` without a gate or with a bad one, a `keeps` without its two ids, a `bounty` without its three texts) into
// `errors`.
Talk parseTalk(std::string_view text, MapErrors& errors);

// The talk of every person in the tables, by talk id, from `dir` (TALK_DIR): a missing file is an error on the
// person's row (npcs.tsv); the files' own errors as `dir/vaidotas.txt:3: ...`.
std::map<std::string, Talk>
loadTalk(const std::string& dir, const Tables& tables, const std::string& tablesDir, std::vector<std::string>& errors);

#endif
