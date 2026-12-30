#include "talk.h"
#include "../core/paths.h"
#include "people_row.h"
#include "rule_names.h"
#include "tsv.h"
#include "map_lines.h"
#include "tables.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>

namespace {

std::string_view trimmed(std::string_view s) {
	const size_t a = s.find_first_not_of(" \t\r");
	if (a == std::string_view::npos)
		return {};
	const size_t b = s.find_last_not_of(" \t\r");
	return s.substr(a, b - a + 1);
}

// The block being read: its text so far, where it goes.
struct Block {
	enum class Kind : std::uint8_t { None, Greeting, Line, Topic, Bounty };
	Kind kind = Kind::None;
	int line = 0;
	std::string text;
	bool paragraph = false; // an empty line came after some text
	std::vector<TalkNeed> needs; // plan talk-options
	std::string* bounty = nullptr; // plan monthly-bounties: which of its texts
};

// "ID X Z" (plan hirelings's `stays`): the id, the place.
struct Stays {
	std::string id;
	float x = 0.f, z = 0.f;
};
std::optional<Stays> parseStays(std::string_view words) {
	std::istringstream in{std::string(words)};
	Stays s;
	std::string more;
	if (!(in >> s.id >> s.x >> s.z) || in >> more || !isId(s.id))
		return std::nullopt;
	return s;
}

// One gate of a `needs` line: `quest:ID`, `quest:ID:done`, `turn:ID`, `item:ID`; none: not one of them.
std::optional<TalkNeed> parseNeed(std::string_view word, int line) {
	const size_t colon = word.find(':');
	if (colon == std::string_view::npos)
		return std::nullopt;
	const std::string_view kind = word.substr(0, colon);
	std::string_view id = word.substr(colon + 1);
	TalkNeed need{TalkNeed::Kind::Item, {}, line};
	if (kind == "quest") {
		need.kind = TalkNeed::Kind::Quest;
		if (id.ends_with(":done")) {
			need.kind = TalkNeed::Kind::QuestDone;
			id.remove_suffix(std::string_view(":done").size());
		}
	} else if (kind == "turn") // plan saturn-signs: a story turn reached, as a quest done
		need.kind = TalkNeed::Kind::QuestDone;
	else if (kind == "follower") // plan hirelings
		need.kind = TalkNeed::Kind::Follower;
	else if (kind == "away") // plan fort-church
		need.kind = TalkNeed::Kind::Away;
	else if (kind != "item")
		return std::nullopt;
	if (!isId(id))
		return std::nullopt;
	need.id = id;
	return need;
}

void add(Block& b, std::string_view words) {
	if (!b.text.empty())
		b.text += b.paragraph ? "\n" : " ";
	b.text += words;
	b.paragraph = false;
}

class Reader {
  public:
	Reader(Talk& talk, MapErrors& errors) : talk(talk), errors(errors) {}

	void line(int number, std::string_view raw) {
		const std::string_view s = trimmed(raw);
		if (s.starts_with('#'))
			return;
		if (s.empty()) {
			block.paragraph = !block.text.empty();
			return;
		}
		const std::string_view word = s.substr(0, s.find_first_of(" \t"));
		if (word == "teaches") {
			teaches(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "learn") {
			learn(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "trains") {
			trains(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "needs") {
			needs(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "admit") {
			admit(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "hire") {
			hire(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "steward") { // plan fort-buildings: a line of its own, as `teaches`
			close();
			block = {};
			talk.steward = true;
			return;
		}
		if (word == "follow" || word == "stays" || word == "price" || word == "keeps" || word == "takes") {
			moves(number, word, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "bounty") {
			bounty(number, trimmed(s.substr(word.size())));
			return;
		}
		if (word == "greeting" || word == "line" || word == "topic") {
			keyword(number, word, trimmed(s.substr(word.size())));
			return;
		}
		if (block.kind == Block::Kind::None) {
			errors.add(number, "text before a 'greeting', 'line' or 'topic ID TITLE' line");
			return;
		}
		add(block, s);
	}

	void end() {
		close();
		if (!greeting && talk.lines.empty())
			errors.addFile("no 'greeting' and no 'line': nothing to say");
		if (const BountyWords& b = talk.bounty;
			!b.region.empty() && (b.offer.empty() || b.waiting.empty() || b.done.empty()))
			errors.add(b.line, "'bounty " + b.region + "' needs its offer, waiting and done");
	}

  private:
	Talk& talk;
	MapErrors& errors;
	Block block;
	Topic topic;
	std::set<std::string, std::less<>> topicIds;
	bool greeting = false;

	// Gates on the block just opened (plan talk-options): a greeting or a topic, before its text.
	void needs(int number, std::string_view gates) {
		const bool gated = block.kind == Block::Kind::Greeting || block.kind == Block::Kind::Topic;
		if (!gated || !block.text.empty()) {
			errors.add(number, "'needs' right under a 'greeting' or a 'topic' line, before its text");
			return;
		}
		block.needs = gatesOf(number, "needs", gates);
	}

	// Someone joins the party or leaves it with the topic just opened (plan hirelings), or it costs gold, before its
	// text.
	void moves(int number, std::string_view word, std::string_view rest) {
		if (block.kind != Block::Kind::Topic || !block.text.empty()) {
			errors.add(number, "'" + std::string(word) + "' right under a 'topic' line, before its text");
			return;
		}
		if (word == "price") { // plan fort-church
			const auto [end, ec] = std::from_chars(rest.data(), rest.data() + rest.size(), topic.price);
			if (ec != std::errc{} || end != rest.data() + rest.size() || topic.price < 1)
				errors.add(number, "'price GOLD': 1 or more");
			return;
		}
		if (word == "keeps") { // plan fort-buildings
			const size_t space = rest.find_first_of(" \t");
			const std::string_view who = space == std::string_view::npos ? std::string_view{}
																		 : trimmed(rest.substr(space));
			if (!isId(rest.substr(0, space)) || !isId(who)) {
				errors.add(number, "'keeps BUILDING NPC': the fort's building and who they are there");
				return;
			}
			topic.keeps = rest.substr(0, space);
			topic.keeper = who;
			return;
		}
		if (word == "takes") {
			if (isId(rest))
				topic.takes = rest;
			else
				errors.add(number, "'takes ITEM': one item's id");
			return;
		}
		if (word == "follow") {
			if (isId(rest))
				topic.follow = rest;
			else
				errors.add(number, "'follow ID': one person's id");
			return;
		}
		if (const std::optional<Stays> s = parseStays(rest)) {
			topic.stays = s->id;
			topic.stayX = s->x;
			topic.stayZ = s->z;
		} else
			errors.add(number, "'stays ID X Z': a person's id and the place");
	}

	// For hire (plan hirelings): a line of its own, as `teaches`.
	void hire(int number, std::string_view id) {
		close();
		block = {};
		if (!isId(id))
			errors.add(number, "'hire PROFESSION': one id of hirelings.tsv");
		else if (!talk.hire.empty())
			errors.add(number, "'hire' again");
		else {
			talk.hire = id;
			talk.hireLine = number;
		}
	}

	// A way in past a door keeper (plan kernave-duke): a line of its own, as `teaches`.
	void admit(int number, std::string_view gates) {
		close();
		block = {};
		if (std::vector<TalkNeed> way = gatesOf(number, "admit", gates); !way.empty())
			talk.admits.push_back(std::move(way));
	}

	// The gates of a `needs` or an `admit` line; each bad one, or none, an error.
	std::vector<TalkNeed> gatesOf(int number, const std::string& keyword, std::string_view gates) {
		std::vector<TalkNeed> out;
		if (gates.empty())
			errors.add(
				number,
				"'" + keyword + " GATE...': quest:ID, quest:ID:done, turn:ID, item:ID, follower:ID or away:ID"
			);
		while (!gates.empty()) {
			const size_t space = gates.find_first_of(" \t");
			const std::string_view word = gates.substr(0, space);
			gates = trimmed(space == std::string_view::npos ? std::string_view{} : gates.substr(space));
			if (const std::optional<TalkNeed> need = parseNeed(word, number))
				out.push_back(*need);
			else
				errors.add(
					number,
					keyword + " '" + std::string(word) +
						"': quest:ID, quest:ID:done, turn:ID, item:ID, follower:ID or away:ID"
				);
		}
		return out;
	}

	// A training hall's master (plan training-hall), or with two words a rank's trainer: a line of its own, as
	// `teaches`.
	void trains(int number, std::string_view max) {
		close();
		block = {};
		if (const size_t space = max.find_first_of(" \t"); space != std::string_view::npos) {
			trainsRank(number, max.substr(0, space), trimmed(max.substr(space)));
			return;
		}
		int level = 0;
		const auto [end, ec] = std::from_chars(max.data(), max.data() + max.size(), level);
		if (ec != std::errc{} || end != max.data() + max.size() || level < 2) {
			errors.add(number, "'trains MAX': the highest level they train, 2 or more; or 'trains SKILL RANK'");
			return;
		}
		if (talk.trains > 0) {
			errors.add(number, "'trains' again");
			return;
		}
		talk.trains = level;
	}

	// `trains SKILL RANK [PATH]` (plans rank-trainers, path-choice).
	void trainsRank(int number, std::string_view skillId, std::string_view rankAndPath) {
		const std::string_view rankName = rankAndPath.substr(0, rankAndPath.find_first_of(" \t"));
		const std::string_view pathName = trimmed(rankAndPath.substr(rankName.size()));
		const auto* skill = std::ranges::find(SKILL_NAMES, skillId);
		const auto* rank = std::ranges::find(RANK_NAMES, rankName);
		if (skill == SKILL_NAMES.end() || rank == RANK_NAMES.end() || rank == RANK_NAMES.begin()) {
			errors.add(number, "'trains SKILL RANK': a skill id of skills.tsv, then expert, master or grandmaster");
			return;
		}
		const auto* path = std::ranges::find(PATH_WORDS, pathName);
		if (path == PATH_WORDS.end()) {
			errors.add(number, "'trains SKILL RANK PATH': the path is christian or pagan");
			return;
		}
		const RankTeaching lesson{
			static_cast<Skill>(skill - SKILL_NAMES.begin()),
			static_cast<Rank>(rank - RANK_NAMES.begin()),
			number,
			static_cast<Path>(path - PATH_WORDS.begin())
		};
		if (taughtByPath(lesson.skill, lesson.rank) != (lesson.path != Path::None)) {
			errors.add(number, "'trains': master of an elemental or a self school, and only it, names a path");
			return;
		}
		const bool again = std::ranges::any_of(talk.ranks, [&](const RankTeaching& t) {
			return t.skill == lesson.skill && t.rank == lesson.rank;
		});
		if (again) {
			errors.add(number, "trains '" + std::string(skillId) + " " + std::string(rankName) + "' again");
			return;
		}
		talk.ranks.push_back(lesson);
	}

	// A line of its own: the block before it ends, no text comes under it.
	void teaches(int number, std::string_view id) {
		close();
		block = {};
		if (!isId(id)) {
			errors.add(number, "'teaches ID': one knowledge id");
			return;
		}
		if (std::ranges::contains(talk.teaches, id, &Teaching::id)) {
			errors.add(number, "teaches '" + std::string(id) + "' again");
			return;
		}
		talk.teaches.push_back({std::string(id), number});
	}

	// A skill's teacher (plan skill-teachers): a line of its own, as `teaches`.
	void learn(int number, std::string_view id) {
		close();
		block = {};
		const auto* name = std::ranges::find(SKILL_NAMES, id);
		if (id.empty() || name == SKILL_NAMES.end()) {
			errors.add(number, "'learn SKILL': one skill id of skills.tsv");
			return;
		}
		const auto skill = static_cast<Skill>(name - SKILL_NAMES.begin());
		if (std::ranges::contains(talk.skills, skill, &SkillTeaching::skill)) {
			errors.add(number, "learn '" + std::string(id) + "' again");
			return;
		}
		talk.skills.push_back({skill, number});
	}

	// One of a bounty's texts (plan monthly-bounties): a block, all of one region.
	void bounty(int number, std::string_view rest) {
		close();
		block = {};
		BountyWords& b = talk.bounty;
		const size_t space = rest.find_first_of(" \t");
		const std::string_view region = rest.substr(0, space);
		const std::string_view step = space == std::string_view::npos ? "" : trimmed(rest.substr(space));
		std::string* const text = step == "offer"	  ? &b.offer
								  : step == "waiting" ? &b.waiting
								  : step == "done"	  ? &b.done
													  : nullptr;
		if (!isId(region) || text == nullptr || (!b.region.empty() && b.region != region))
			errors.add(number, "'bounty REGION STEP': one region's folder, then offer, waiting or done");
		else if (!text->empty())
			errors.add(number, "bounty '" + std::string(step) + "' again");
		else {
			if (b.region.empty())
				b.line = number;
			b.region = region;
			block.line = number;
			block.kind = Block::Kind::Bounty;
			block.bounty = text;
		}
	}

	void keyword(int number, std::string_view word, std::string_view rest) {
		close();
		block = {};
		block.line = number;
		if (word == "topic") {
			const size_t space = rest.find_first_of(" \t");
			const std::string id(rest.substr(0, space));
			const std::string title(space == std::string_view::npos ? "" : trimmed(rest.substr(space)));
			if (!isId(id) || title.empty()) {
				errors.add(number, "a topic is 'topic ID TITLE...'");
				return;
			}
			if (!topicIds.insert(id).second) {
				errors.add(number, "topic '" + id + "' again");
				return;
			}
			topic = Topic{.id = id, .title = title, .line = number};
			block.kind = Block::Kind::Topic;
			return;
		}
		if (!rest.empty()) {
			errors.add(number, "'" + std::string(word) + "' alone on its line, its text under it");
			return;
		}
		block.kind = word == "greeting" ? Block::Kind::Greeting : Block::Kind::Line;
	}

	void close() {
		if (block.kind == Block::Kind::None)
			return;
		if (block.text.empty()) {
			errors.add(block.line, "no text under it");
			return;
		}
		switch (block.kind) {
		case Block::Kind::Greeting:
			if (!block.needs.empty())
				talk.gated.push_back({block.text, block.needs});
			else if (greeting)
				errors.add(block.line, "a second 'greeting'");
			else {
				talk.greeting = block.text;
				greeting = true;
			}
			break;
		case Block::Kind::Line:
			talk.lines.push_back(block.text);
			break;
		case Block::Kind::Topic:
			topic.text = block.text;
			topic.needs = block.needs;
			talk.topics.push_back(topic);
			break;
		case Block::Kind::Bounty:
			*block.bounty = block.text;
			break;
		case Block::Kind::None:
			break;
		}
		block.kind = Block::Kind::None;
	}
};

} // namespace

std::string Talk::greet(unsigned pick) const {
	if (!greeting.empty() || lines.empty())
		return greeting;
	return lines[pick % lines.size()];
}

const Topic* Talk::topic(std::string_view id) const {
	for (const Topic& t : topics)
		if (t.id == id)
			return &t;
	return nullptr;
}

Talk parseTalk(std::string_view text, MapErrors& errors) {
	Talk talk;
	Reader reader(talk, errors);
	int number = 0;
	size_t at = 0;
	while (at <= text.size()) {
		const size_t end = std::min(text.find('\n', at), text.size());
		reader.line(++number, text.substr(at, end - at));
		at = end + 1;
	}
	reader.end();
	return talk;
}

std::map<std::string, Talk>
loadTalk(const std::string& dir, const Tables& tables, const std::string& tablesDir, std::vector<std::string>& errors) {
	std::map<std::string, Talk> all;
	MapErrors rows(tablesDir + "/npcs.tsv");
	for (const NpcRow& n : tables.npcs) {
		if (all.contains(n.talk))
			continue;
		const std::string path = Paths::find(dir, n.talk + ".txt"); // in its group (plan media-groups)
		std::ifstream in(path);
		if (!in) {
			rows.add(n.line, "talk: no file " + path);
			continue;
		}
		std::stringstream text;
		text << in.rdbuf();
		MapErrors fileErrors(path);
		all[n.talk] = parseTalk(text.str(), fileErrors);
		errors.insert(errors.end(), fileErrors.all().begin(), fileErrors.all().end());
	}
	errors.insert(errors.end(), rows.all().begin(), rows.all().end());
	return all;
}
