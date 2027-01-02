#include "notes_screen.h"
#include "award_row.h"
#include "awards.h"
#include "bounties.h"
#include "class_row.h"
#include "hirelings.h"
#include "notes.h"
#include "party_path.h"
#include "party_tables.h"
#include "quest_row.h"
#include "quests.h"
#include "rank_trainers.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>
#include <optional>
#include <set>
#include <utility>

namespace {

// Adds the heading before its first row.
class Group {
  public:
	Group(std::vector<NotesLine>& lines, std::string title) : lines_(lines), title_(std::move(title)) {}
	void add(std::string text, std::string info = {}) {
		if (!std::exchange(begun_, true))
			lines_.push_back({.text = title_, .heading = true});
		lines_.push_back({.text = std::move(text), .info = std::move(info)});
	}

  private:
	std::vector<NotesLine>& lines_;
	std::string title_;
	bool begun_ = false;
};

void questLines(
	std::vector<NotesLine>& lines,
	const Tables& tables,
	const PartyTables& partyTables,
	const Party& party
) {
	Group current(lines, "Current quests");
	for (const QuestRow* q : currentQuests(partyTables, party)) {
		const std::string text = questLogLine(party, *q);
		const std::string pieces = piecesText(party, *q); // plan promotion-quests: what is brought and missing
		current.add(text, text + "\n" + q->offer + (pieces.empty() ? "" : "\n" + pieces));
	}
	for (const std::string& bounty : bountyLog(tables, party)) // plan monthly-bounties
		current.add(bounty);
	if (const std::string following = followersText(tables, party); !following.empty()) // plan hirelings
		current.add(following);
	Group done(lines, "Completed quests");
	std::set<std::string> told; // all four hold a quest's award
	for (int member = 0; member < PARTY_SIZE; member++)
		for (const AwardRow* row : awardsOf(partyTables, party, member))
			if (row->kind == AwardKind::Quest && told.insert(row->id).second) {
				const Character& c = party.members[static_cast<size_t>(member)];
				const std::string text = awardText(partyTables, c, *row);
				done.add(text, text + "\n" + awardText(partyTables, c, *row, true));
			}
	if (const std::string sum = bountiesCollected(party); !sum.empty())
		done.add(sum);
}

void mixLines(std::vector<NotesLine>& lines, const Tables& tables, const PartyTables& partyTables, const Party& party) {
	const auto name = [&](const std::string& id) {
		const ItemRow* item = tables.item(id);
		return item != nullptr ? item->name : id;
	};
	const auto group = [&](std::optional<Rank> rank, std::string title) {
		Group mixes(lines, std::move(title));
		for (const AlchemyRow& m : tables.alchemy)
			if (m.rank == rank && party.notes.mixes.contains({m.input1, m.input2}))
				mixes.add(std::format("{} + {} = {}", name(m.input1), name(m.input2), name(m.result)));
	};
	group(std::nullopt, "Basic colours");
	for (size_t rank = 0; rank < RANKS; rank++)
		group(static_cast<Rank>(rank), partyTables.rankName[rank]);
}

void trainerLines(
	std::vector<NotesLine>& lines,
	const Tables& tables,
	const PartyTables& partyTables,
	const std::map<std::string, Talk>& talk,
	const Party& party
) {
	for (const SkillRow& skill : partyTables.skills)
		for (const auto& [id, place] : party.notes.trainers) {
			const NpcRow* who = tables.npc(id);
			const auto words = who != nullptr ? talk.find(who->talk) : talk.end();
			if (words == talk.end())
				continue;
			std::string ranks;
			for (size_t rank = 0; rank < RANKS; rank++)
				for (const RankTeaching& lesson : words->second.ranks) {
					if (lesson.skill != skill.skill || lesson.rank != static_cast<Rank>(rank))
						continue;
					ranks += (ranks.empty() ? "" : ", ") + std::string(RANK_NAMES[rank]);
					if (const Path path = lessonPath(lesson); path != Path::None)
						ranks += std::format(" ({})", pathName(path).substr(std::string_view("the ").size()));
				}
			if (!ranks.empty())
				lines.push_back({.text = std::format("{}: {} {}, {}", who->name, ranks, skill.name, placeText(place))});
		}
}

} // namespace

std::vector<NotesLine> notesLines(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::map<std::string, Talk>& talk,
	const Party& party,
	NotesTab tab
) {
	std::vector<NotesLine> lines;
	switch (tab) {
	case NotesTab::Quests:
		questLines(lines, tables, partyTables, party);
		break;
	case NotesTab::Potions:
		mixLines(lines, tables, partyTables, party);
		break;
	case NotesTab::Trainers:
		trainerLines(lines, tables, partyTables, talk, party);
		break;
	}
	return lines;
}

NotesLayout notesLayout(const std::vector<NotesLine>& texts, int scroll, const TextSplit& split) {
	constexpr float LEFT = 14.f, RIGHT = 146.f, TOP = 98.f, ROW = 7.f, GAP = 1.5f, TITLE = 34.f, CLOSE = 20.f;
	NotesLayout l;
	const float y = TOP - ROW;
	l.title = {LEFT, y, TITLE, ROW};
	l.close = {RIGHT - CLOSE, y, CLOSE, ROW};
	const float from = LEFT + TITLE + GAP, tabW = (l.close.x - from) / static_cast<float>(l.tabs.size()) - GAP;
	for (size_t i = 0; i < l.tabs.size(); i++)
		l.tabs[i] = {from + static_cast<float>(i) * (tabW + GAP), y, tabW, ROW};
	l.panel = {LEFT, ui::SCREEN_BOTTOM + 1.f, RIGHT - LEFT, y - GAP - ui::SCREEN_BOTTOM - 1.f};
	std::vector<NotesLine> all;
	for (size_t i = 0; i < texts.size(); i++) {
		NotesLine line = texts[i];
		line.entry = static_cast<int>(i);
		addText(all, line, texts[i].text, textWidth(l.panel), split);
	}
	l.scroll = scroll;
	l.lines = shownLines(all, l.panel, l.scroll, l.maxScroll);
	return l;
}

const NotesLine* notesLineAt(const NotesLayout& layout, float x, float y) {
	for (const NotesLine& line : layout.lines)
		if (!line.info.empty() && line.rect.contains(x, y))
			return &line;
	return nullptr;
}
