#include "talk.h"
#include "../core/paths.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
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
	enum class Kind : std::uint8_t { None, Greeting, Line, Topic };
	Kind kind = Kind::None;
	int line = 0;
	std::string text;
	bool paragraph = false; // an empty line came after some text
};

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
	}

  private:
	Talk& talk;
	MapErrors& errors;
	Block block;
	Topic topic;
	std::set<std::string, std::less<>> topicIds;
	bool greeting = false;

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
			topic = {id, title, {}, number};
			block.kind = Block::Kind::Topic;
			return;
		}
		if (!rest.empty()) {
			errors.add(number, "'" + std::string(word) + "' alone on its line, its text under it");
			return;
		}
		if (word == "greeting" && greeting) {
			errors.add(number, "a second 'greeting'");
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
			talk.greeting = block.text;
			greeting = true;
			break;
		case Block::Kind::Line:
			talk.lines.push_back(block.text);
			break;
		case Block::Kind::Topic:
			topic.text = block.text;
			talk.topics.push_back(topic);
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
