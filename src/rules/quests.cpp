#include "quests.h"
#include "../core/paths.h"
#include "awards.h"
#include "reputation.h"
#include "../world/tsv.h"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <format>
#include <sstream>
#include <utility>

namespace {

// The words of a cell, apart by spaces.
std::vector<std::string> wordsOf(std::string_view text) {
	std::vector<std::string> out;
	std::istringstream in{std::string(text)};
	for (std::string w; in >> w;)
		out.push_back(w);
	return out;
}

// `bring ITEM N [ITEM N]...` or `kill MAP [MONSTER]...`; none with the reason in `why`.
std::optional<QuestGoal> parseGoal(std::string_view text, std::string& why) {
	const std::vector<std::string> words = wordsOf(text);
	QuestGoal goal;
	if (!words.empty() && words[0] == "bring") {
		goal.kind = QuestGoal::Kind::Bring;
		if (words.size() < 3 || words.size() % 2 == 0) {
			why = "bring wants ITEM N pairs (bring chanterelle 5 bilberry 5)";
			return std::nullopt;
		}
		for (size_t i = 1; i + 1 < words.size(); i += 2) {
			int n = 0;
			const std::string& count = words[i + 1];
			const auto [end, ec] = std::from_chars(count.data(), count.data() + count.size(), n);
			if (ec != std::errc{} || end != count.data() + count.size() || n < 1) {
				why = "'" + count + "' is not a count of 1 or more";
				return std::nullopt;
			}
			goal.items.emplace_back(words[i], n);
		}
		return goal;
	}
	if (!words.empty() && words[0] == "kill") {
		goal.kind = QuestGoal::Kind::Kill;
		if (words.size() < 2) {
			why = "kill wants a map (kill bat-cave, kill pagirys rat rat_giant)";
			return std::nullopt;
		}
		goal.map = words[1];
		goal.monsters.assign(words.begin() + 2, words.end());
		return goal;
	}
	why = "a goal is `bring ITEM N...` or `kill MAP [MONSTER]...`";
	return std::nullopt;
}

// `FACTION:+N[,FACTION:-N]...` (plan reputation); none with the reason in `why`.
std::optional<std::vector<std::pair<std::string, int>>> parseReputation(std::string_view text, std::string& why) {
	std::vector<std::pair<std::string, int>> out;
	while (!text.empty()) {
		const size_t comma = text.find(',');
		const std::string_view part = text.substr(0, comma);
		text = comma == std::string_view::npos ? std::string_view{} : text.substr(comma + 1);
		const size_t colon = part.find(':');
		std::string_view by = colon == std::string_view::npos ? std::string_view{} : part.substr(colon + 1);
		const bool sign = by.size() > 1 && (by[0] == '+' || by[0] == '-') && by[1] != '-';
		if (by.starts_with('+'))
			by.remove_prefix(1);
		int n = 0;
		const auto [end, ec] = std::from_chars(by.data(), by.data() + by.size(), n);
		if (!sign || ec != std::errc{} || end != by.data() + by.size() || n == 0) {
			why = "'" + std::string(part) + "' is not FACTION:+N or FACTION:-N (baltic:+3,germanic:-5)";
			return std::nullopt;
		}
		out.emplace_back(part.substr(0, colon), n);
	}
	return out;
}

bool dead(const PartyTables& tables, const Character& c) {
	return worstCondition(tables, c.conditions) == Condition::Dead;
}

// Takes `n` of the item out of the grids, the first member's first.
void takeFromGrids(Party& party, std::string_view item, int n) {
	for (Character& c : party.members)
		while (n > 0) {
			const auto it = std::ranges::find_if(c.inventory.items(), [&](const PlacedItem& p) {
				return p.item.id == item;
			});
			if (it == c.inventory.items().end())
				break;
			c.inventory.take(it->x, it->y);
			n--;
		}
}

// What a done quest gave, for the message line: "Quest done: 150 gold, 300 experience each, a Spear".
std::string rewardText(const Tables& tables, const QuestRow& quest) {
	std::vector<std::string> parts;
	if (quest.gold > 0)
		parts.push_back(std::format("{} gold", quest.gold));
	if (quest.experience > 0)
		parts.push_back(std::format("{} experience each", quest.experience));
	if (const ItemRow* item = tables.item(quest.item))
		parts.push_back(item->name);
	std::string text = "Quest done";
	for (size_t i = 0; i < parts.size(); i++)
		text += (i == 0 ? ": " : ", ") + parts[i];
	return text;
}

// Whether a chain of `needs` leads from the quest back to it: it could never be given.
bool needsItself(const PartyTables& tables, const QuestRow& quest) {
	std::vector<std::string> open = quest.needs, seen;
	while (!open.empty()) {
		const std::string id = open.back();
		open.pop_back();
		if (id == quest.id)
			return true;
		if (std::ranges::contains(seen, id))
			continue;
		seen.push_back(id);
		if (const QuestRow* q = tables.quest(id))
			open.insert(open.end(), q->needs.begin(), q->needs.end());
	}
	return false;
}

} // namespace

std::vector<QuestRow> parseQuests(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {
		{"id", true},
		{"giver"}, // none: given at a new game (plan invitation-letter)
		{"to"}, // none: the giver (plan kernave-duke)
		{"title", true},
		{"award", true},
		{"goal", true},
		{"gold"},
		{"experience"},
		{"item"},
		{"offer", true},
		{"waiting", true},
		{"done", true},
		{"log", true},
		{"needs"}, // plan quest-deliver
		{"advance"},
		{"reputation"} // plan reputation
	};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<QuestRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		QuestRow q;
		q.line = row.line;
		q.id = r.id("id");
		q.giver = r.id("giver");
		q.to = r.id("to");
		q.title = r.text("title");
		q.award = r.id("award");
		std::string why;
		if (const std::optional<QuestGoal> goal = parseGoal(r.cell("goal"), why))
			q.goal = *goal;
		else
			r.error("goal", why);
		q.gold = r.integer("gold", 0, 1'000'000, 0);
		q.experience = r.integer("experience", 0, 10'000'000, 0);
		q.item = r.id("item");
		q.offer = r.text("offer");
		q.waiting = r.text("waiting");
		q.done = r.text("done");
		q.log = r.text("log");
		q.needs = r.ids("needs");
		q.advance = r.integer("advance", 0, 1'000'000, 0);
		if (const auto moved = parseReputation(r.cell("reputation"), why))
			q.reputation = *moved;
		else
			r.error("reputation", why);
		if (r.rowOk() && std::ranges::contains(rows, q.id, &QuestRow::id))
			r.error("id", "'" + q.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(q));
	}
	return rows;
}

void checkQuests(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	const std::string& mapsDir,
	std::vector<std::string>& errors
) {
	MapErrors e(tablesDir + "/quests.tsv");
	for (const QuestRow& q : partyTables.quests) {
		if (!q.giver.empty() && tables.npc(q.giver) == nullptr)
			e.add(q.line, "giver: no person '" + q.giver + "' in npcs.tsv");
		if (!q.to.empty() && tables.npc(q.to) == nullptr)
			e.add(q.line, "to: no person '" + q.to + "' in npcs.tsv");
		for (const auto& [item, n] : q.goal.items)
			if (tables.item(item) == nullptr)
				e.add(q.line, "goal: no item '" + item + "' in items/");
		if (q.goal.kind == QuestGoal::Kind::Kill && !std::filesystem::is_directory(Paths::findDir(mapsDir, q.goal.map)))
			e.add(q.line, "goal: no map '" + q.goal.map + "' in " + mapsDir);
		for (const std::string& m : q.goal.monsters)
			if (tables.monster(m) == nullptr)
				e.add(q.line, "goal: no monster '" + m + "' in monsters.tsv");
		for (const std::string& need : q.needs)
			if (partyTables.quest(need) == nullptr)
				e.add(q.line, "needs: no quest '" + need + "' in quests.tsv");
		for (const auto& [faction, by] : q.reputation)
			if (tables.faction(faction) == nullptr)
				e.add(q.line, "reputation: no faction '" + faction + "' in factions.tsv");
		if (needsItself(partyTables, q))
			e.add(q.line, "needs: '" + q.id + "' needs itself, by way of its needs");
		if (!q.item.empty() && tables.item(q.item) == nullptr)
			e.add(q.line, "item: no item '" + q.item + "' in items/");
	}
	errors.insert(errors.end(), e.all().begin(), e.all().end());
}

void checkEdgeQuests(
	const PartyTables& partyTables,
	const Region& region,
	const std::string& dir,
	std::vector<std::string>& errors
) {
	MapErrors e(dir + "/region.map");
	for (const RegionEdge& edge : region.text.edges)
		if (!edge.needs.empty() && partyTables.quest(edge.needs) == nullptr)
			e.add(edge.line, "edge: needs: no quest '" + edge.needs + "' in quests.tsv");
	errors.insert(errors.end(), e.all().begin(), e.all().end());
}

void checkCoachQuests(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
) {
	MapErrors e(tablesDir + "/buildings.tsv");
	for (const BuildingRow& b : tables.buildings)
		for (const CoachRoute& c : b.coaches)
			if (!c.needs.empty() && partyTables.quest(c.needs) == nullptr)
				e.add(b.line, "coach: needs: no quest '" + c.needs + "' in quests.tsv");
	errors.insert(errors.end(), e.all().begin(), e.all().end());
}

int countInGrids(const Party& party, std::string_view item) {
	int n = 0;
	for (const Character& c : party.members)
		n += static_cast<int>(std::ranges::count(c.inventory.items(), item, [](const PlacedItem& p) {
			return std::string_view(p.item.id);
		}));
	return n;
}

bool questDone(const Party& party, std::string_view quest) {
	const auto it = party.quests.find(std::string(quest));
	return it != party.quests.end() && it->second.done;
}

bool questOpen(const Party& party, const QuestRow& quest) {
	return std::ranges::all_of(quest.needs, [&](const std::string& need) { return questDone(party, need); });
}

QuestStep questStep(const Party& party, const QuestRow& quest) {
	const auto it = party.quests.find(quest.id);
	if (it == party.quests.end() || !it->second.given)
		return QuestStep::Offer;
	if (it->second.done)
		return QuestStep::Done;
	bool met = it->second.met;
	if (quest.goal.kind == QuestGoal::Kind::Bring)
		met = std::ranges::all_of(quest.goal.items, [&](const auto& want) {
			return countInGrids(party, want.first) >= want.second;
		});
	return met ? QuestStep::Ready : QuestStep::Waiting;
}

const std::string& questHolder(const Party& party, const QuestRow& quest) {
	return quest.to.empty() || questStep(party, quest) == QuestStep::Offer ? quest.giver : quest.to;
}

std::vector<const QuestRow*> questsOf(const PartyTables& tables, const Party& party, std::string_view npc) {
	std::vector<const QuestRow*> out;
	for (const QuestRow& q : tables.quests)
		// None: the party's from the start (plan invitation-letter), its tile only at its `to` person.
		if (const std::string& at = questHolder(party, q);
			!at.empty() && at == npc && (questStep(party, q) != QuestStep::Offer || questOpen(party, q)))
			out.push_back(&q);
	return out;
}

std::vector<const QuestRow*> currentQuests(const PartyTables& tables, const Party& party) {
	std::vector<const QuestRow*> out;
	for (const QuestRow& q : tables.quests)
		if (const QuestStep step = questStep(party, q); step == QuestStep::Waiting || step == QuestStep::Ready)
			out.push_back(&q);
	return out;
}

int questsDone(const Party& party) {
	return static_cast<int>(std::ranges::count_if(party.quests, [](const auto& q) { return q.second.done; }));
}

QuestTalk talkQuest(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells,
	std::string_view faction
) {
	QuestProgress& progress = party.quests[quest.id];
	switch (questStep(party, quest)) {
	case QuestStep::Offer:
		progress.given = true;
		progress.faction = faction;
		party.gold += quest.advance;
		return {
			quest.offer,
			"New quest: " + quest.log + (quest.advance > 0 ? std::format(" ({} gold in advance)", quest.advance) : "")
		};
	case QuestStep::Waiting:
		return {quest.waiting, {}};
	case QuestStep::Done:
		return {quest.done, {}};
	case QuestStep::Ready:
		break;
	}
	// The reward: its item first, refused without room before anything is taken.
	if (const ItemRow* item = tables.item(quest.item)) {
		// The bring goal's items leave the grids first: their cells may be the item's room.
		Party after = party;
		for (const auto& [id, n] : quest.goal.items)
			takeFromGrids(after, id, n);
		if (putInGrids(tables, after, selected, *item, cells(*item)) < 0)
			return {quest.waiting, "No room for the " + item->name + ": make room first"};
		party = std::move(after);
	} else
		for (const auto& [id, n] : quest.goal.items)
			takeFromGrids(party, id, n);
	QuestProgress& done = party.quests[quest.id];
	done.done = true;
	party.gold += quest.gold;
	for (int m = 0; m < PARTY_SIZE; m++) {
		Character& c = party.members[static_cast<size_t>(m)];
		if (!dead(partyTables, c))
			giveExperience(c, quest.experience);
		grant(partyTables, party, m, quest.award);
	}
	std::string message = rewardText(tables, quest);
	std::vector<std::pair<std::string, int>> moved = quest.reputation; // plan reputation
	if (moved.empty())
		moved.emplace_back(done.faction.empty() ? std::string(faction) : done.faction, REPUTATION_QUEST);
	for (const auto& [whose, by] : moved)
		if (const std::string text = changeReputation(tables, party, whose, by); !text.empty())
			message += ". " + text;
	return {quest.done, message};
}

std::vector<const QuestRow*> markKills(
	const PartyTables& tables,
	Party& party,
	std::string_view map,
	const std::function<bool(const std::vector<std::string>&)>& cleared
) {
	std::vector<const QuestRow*> met;
	for (const QuestRow& q : tables.quests) {
		if (q.goal.kind != QuestGoal::Kind::Kill || q.goal.map != map)
			continue;
		const auto it = party.quests.find(q.id);
		if (it != party.quests.end() && it->second.met)
			continue;
		if (cleared(q.goal.monsters)) {
			party.quests[q.id].met = true;
			met.push_back(&q);
		}
	}
	return met;
}
