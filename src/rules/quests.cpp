#include "quests.h"
#include "turns.h"
#include "fort_row.h"
#include "../core/paths.h"
#include "awards.h"
#include "hirelings.h"
#include "reputation.h"
#include "../world/indoor.h"
#include "../world/tsv.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "party_path.h"
#include "party_tables.h"
#include "quest_row.h"
#include "../world/map_lines.h"
#include "class_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <format>
#include <map>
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

// A count of 1 or more; none with the reason in `why`.
std::optional<int> parseCount(const std::string& word, std::string& why) {
	int n = 0;
	const auto [end, ec] = std::from_chars(word.data(), word.data() + word.size(), n);
	if (ec != std::errc{} || end != word.data() + word.size() || n < 1) {
		why = "'" + word + "' is not a count of 1 or more";
		return std::nullopt;
	}
	return n;
}

// `NAME later`, `NAME colours N`, `NAME mixes RANK N|all` or `NAME ITEM N [ITEM N]...`.
std::optional<QuestPiece> parsePiece(const std::vector<std::string>& words, std::string& why) {
	why = "a piece is NAME ITEM N..., NAME colours N, NAME mixes RANK N|all or NAME later";
	if (words.size() < 2)
		return std::nullopt;
	QuestPiece piece;
	piece.name = words[0];
	if (words[1] == "later" && words.size() == 2) {
		piece.kind = QuestPiece::Kind::Later;
		return piece;
	}
	if (words[1] == "colours" && words.size() == 3) {
		piece.kind = QuestPiece::Kind::Colours;
		const std::optional<int> n = parseCount(words[2], why);
		piece.count = n.value_or(0);
		return n ? std::optional(piece) : std::nullopt;
	}
	if (words[1] == "mixes" && words.size() == 4) {
		piece.kind = QuestPiece::Kind::Mixes;
		const auto rank = std::ranges::find(RANK_NAMES, words[2]);
		if (rank == RANK_NAMES.end()) {
			why = "'" + words[2] + "' is not a rank";
			return std::nullopt;
		}
		piece.rank = static_cast<Rank>(rank - RANK_NAMES.begin());
		if (words[3] == "all")
			return piece;
		const std::optional<int> n = parseCount(words[3], why);
		piece.count = n.value_or(0);
		return n ? std::optional(piece) : std::nullopt;
	}
	if (words.size() % 2 == 0)
		return std::nullopt;
	for (size_t i = 1; i + 1 < words.size(); i += 2) {
		const std::optional<int> n = parseCount(words[i + 1], why);
		if (!n)
			return std::nullopt;
		piece.items.emplace_back(words[i], *n);
	}
	return piece;
}

// The words after `pieces`, the pieces apart by `|`.
std::optional<QuestGoal> parsePieces(const std::vector<std::string>& words, std::string& why) {
	QuestGoal goal;
	goal.kind = QuestGoal::Kind::Pieces;
	std::vector<std::string> one;
	for (size_t i = 1; i <= words.size(); i++) {
		if (i < words.size() && words[i] != "|") {
			one.push_back(words[i]);
			continue;
		}
		const std::optional<QuestPiece> piece = parsePiece(one, why);
		if (!piece)
			return std::nullopt;
		if (std::ranges::contains(goal.pieces, piece->name, &QuestPiece::name)) {
			why = "piece '" + piece->name + "' again";
			return std::nullopt;
		}
		goal.pieces.push_back(*piece);
		one.clear();
	}
	return goal;
}

// `ID[:N][|ID[:N]]...` (plan fort-church): the craftsmen of one trade, the party's choice; none: not such a word.
std::optional<std::vector<QuestBuilder>> parseBuilders(const std::string& word) {
	std::vector<QuestBuilder> out;
	std::istringstream in(word);
	for (std::string one; std::getline(in, one, '|');) {
		const size_t colon = one.find(':');
		QuestBuilder who{one.substr(0, colon)};
		std::string why;
		if (colon != std::string::npos) {
			const std::optional<int> haste = parseCount(one.substr(colon + 1), why);
			if (!haste)
				return std::nullopt;
			who.haste = *haste;
		}
		if (!isId(who.npc))
			return std::nullopt;
		out.push_back(std::move(who));
	}
	return out.empty() ? std::nullopt : std::optional(out);
}

// `build BUILDING MAP PLOT [by WHO...]` (plan fort-church); none with the reason in `why`.
std::optional<QuestGoal> parseBuildGoal(const std::vector<std::string>& words, std::string& why) {
	why = "build wants a building, a map, its plot and who raises it (build fort_church vilkakalnis church by eckart "
		  "domazhir|dailius:2)";
	if (words.size() < 4 || words.size() == 5 || (words.size() > 4 && words[4] != "by"))
		return std::nullopt;
	QuestGoal goal;
	goal.kind = QuestGoal::Kind::Build;
	goal.building = words[1];
	goal.map = words[2];
	goal.plot = words[3];
	for (size_t i = 5; i < words.size(); i++) {
		const std::optional<std::vector<QuestBuilder>> trade = parseBuilders(words[i]);
		if (!trade)
			return std::nullopt;
		goal.by.push_back(*trade);
	}
	return goal;
}

// `keeper BUILDING [MAP]` (plan fort-buildings); none with the reason in `why`.
std::optional<QuestGoal> parseKeeperGoal(const std::vector<std::string>& words, std::string& why) {
	if (words.size() < 2 || words.size() > 3) {
		why = "keeper wants a building of the fort, and the map it has to stand on, if it has to (keeper fort_tavern "
			  "vilkakalnis)";
		return std::nullopt;
	}
	QuestGoal goal;
	goal.kind = QuestGoal::Kind::Keeper;
	goal.building = words[1];
	if (words.size() == 3)
		goal.map = words[2];
	return goal;
}

// `clear MAP KEY* [MONSTER]...` or `raise ITEM MAP PLOT` (plan fort-steward); none with the reason in `why`.
std::optional<QuestGoal> parsePlaceGoal(const std::vector<std::string>& words, std::string& why) {
	QuestGoal goal;
	if (words[0] == "raise") {
		if (words.size() != 4) {
			why = "raise wants an item, a map and its plot (raise folded_tent vilkakalnis dwelling)";
			return std::nullopt;
		}
		goal.kind = QuestGoal::Kind::Raise;
		goal.items.emplace_back(words[1], 1);
		goal.map = words[2];
		goal.plot = words[3];
		return goal;
	}
	if (words.size() < 3 || words[2].size() < 2 || !words[2].ends_with('*')) {
		why = "clear wants a map and the start of its keys (clear vilkakalnis fort_*)";
		return std::nullopt;
	}
	goal.kind = QuestGoal::Kind::Kill;
	goal.map = words[1];
	goal.keys = words[2].substr(0, words[2].size() - 1);
	goal.monsters.assign(words.begin() + 3, words.end());
	return goal;
}

// `bring ITEM N [ITEM N]...`, `show ...` as it, `kill MAP [MONSTER]...`, a place's (parsePlaceGoal) or `pieces ...`;
// none with the reason in `why`.
std::optional<QuestGoal> parseGoal(std::string_view text, std::string& why) {
	const std::vector<std::string> words = wordsOf(text);
	QuestGoal goal;
	if (!words.empty() && words[0] == "pieces")
		return parsePieces(words, why);
	if (!words.empty() && (words[0] == "clear" || words[0] == "raise"))
		return parsePlaceGoal(words, why);
	if (words.size() == 2 && words[0] == "escort") { // plan bandit-lair
		goal.kind = QuestGoal::Kind::Escort;
		goal.npc = words[1];
		return goal;
	}
	if (!words.empty() && words[0] == "keeper")
		return parseKeeperGoal(words, why);
	if (!words.empty() && words[0] == "build")
		return parseBuildGoal(words, why);
	if (!words.empty() && (words[0] == "bring" || words[0] == "show")) {
		goal.kind = words[0] == "show" ? QuestGoal::Kind::Show : QuestGoal::Kind::Bring;
		if (words.size() < 3 || words.size() % 2 == 0) {
			why = "bring and show want ITEM N pairs (bring chanterelle 5 bilberry 5)";
			return std::nullopt;
		}
		for (size_t i = 1; i + 1 < words.size(); i += 2) {
			const std::optional<int> n = parseCount(words[i + 1], why);
			if (!n)
				return std::nullopt;
			goal.items.emplace_back(words[i], *n);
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
	why =
		"a goal is `bring ITEM N...`, `show ITEM N...`, `kill MAP [MONSTER]...`, `clear MAP KEY* [MONSTER]...`, `raise "
		"ITEM MAP PLOT`, `build BUILDING MAP PLOT [by WHO...]`, `escort NPC` or `pieces NAME WHAT | NAME WHAT...`";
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

// What a done quest gave, for the message line: "Quest done: 150 gold, 300 experience each, a Spear".
std::string rewardText(const Tables& tables, const QuestRow& quest, int experience) {
	std::vector<std::string> parts;
	if (quest.gold > 0)
		parts.push_back(std::format("{} gold", quest.gold));
	if (quest.pays > 0)
		parts.push_back(std::format("{} gold paid", quest.pays));
	if (experience > 0)
		parts.push_back(std::format("{} experience each", experience));
	if (const ItemRow* item = tables.item(quest.item))
		parts.push_back(item->name);
	std::string text = "Quest done";
	for (size_t i = 0; i < parts.size(); i++)
		text += (i == 0 ? ": " : ", ") + parts[i];
	return text;
}

// One each of the ids in `wanted` the party holds, the first `count` of them; none when it holds fewer.
std::optional<std::vector<std::pair<std::string, int>>>
oneOfEach(const Party& party, const std::vector<std::vector<std::string>>& wanted, size_t count) {
	std::vector<std::pair<std::string, int>> out;
	for (const std::vector<std::string>& any : wanted) {
		if (out.size() == count)
			break;
		const auto held = std::ranges::find_if(any, [&](const std::string& id) { return countInGrids(party, id) > 0; });
		if (held != any.end())
			out.emplace_back(*held, 1);
	}
	return out.size() == count ? std::optional(out) : std::nullopt;
}

void giveAll(const PartyTables& tables, Party& party, int experience) {
	for (Character& c : party.members)
		if (!dead(tables, c))
			giveExperience(c, experience);
}

// "fire, water"
std::string pieceNames(const Party& party, const QuestRow& quest, bool brought) {
	const auto it = party.quests.find(quest.id);
	std::string text;
	for (const QuestPiece& p : quest.goal.pieces) {
		if ((it != party.quests.end() && it->second.pieces.contains(p.name)) != brought)
			continue;
		std::string name = p.name;
		std::ranges::replace(name, '_', ' ');
		text += (text.empty() ? "" : ", ") + name;
	}
	return text;
}

// The quest is done: the gold, `experience` (all of it, or the last piece's share), the award to all four, the
// promotion, the reputation; the message line's text.
std::string reward(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	const QuestRow& quest,
	int experience,
	std::string_view faction
) {
	QuestProgress& done = party.quests[quest.id];
	done.done = true;
	reachTurns(partyTables, party); // plan saturn-signs
	party.gold += quest.gold - quest.pays;
	leave(party, quest.goal.npc); // plan bandit-lair: brought home
	giveAll(partyTables, party, experience);
	// Plan fort-church: a craftsman whose name is in the award: the row `AWARD_NPC`, where there is one.
	std::string award = quest.award;
	for (const std::string& piece : done.pieces)
		if (partyTables.award(quest.award + "_" + piece) != nullptr)
			award = quest.award + "_" + piece;
	for (int m = 0; m < PARTY_SIZE; m++)
		grant(partyTables, party, m, award);
	std::string message = rewardText(tables, quest, experience);
	for (const std::string& text : choosePath(tables, party, quest.path)) // plan path-choice: before a promotion by it
		message += ". " + text;
	if (const ClassRow* to = promotionOf(partyTables, quest, party.path))
		if (const std::string text = promoteParty(partyTables, party, *to); !text.empty())
			message += ". " + text;
	std::vector<std::pair<std::string, int>> moved = quest.reputation; // plan reputation
	if (moved.empty() && !quest.noReputation)
		moved.emplace_back(done.faction.empty() ? std::string(faction) : done.faction, REPUTATION_QUEST);
	for (const auto& [whose, by] : moved)
		if (const std::string text = changeReputation(tables, party, whose, by); !text.empty())
			message += ". " + text;
	if (const NpcRow* who = tables.npc(quest.joins)) { // plan fort-steward
		follow(party, who->id);
		message += ". " + who->name + " joins";
	}
	return message;
}

// Why the party's path stops the quest now (plan path-choice): it sets a path and the party has one, or promotes by it
// and the party has none; empty: it does not.
std::string pathRefusal(const Party& party, const QuestRow& quest) {
	if (quest.path != Path::None)
		return party.path != Path::None ? "The party has chosen " + pathName(party.path) + " already" : "";
	return quest.promoteByPath && party.path == Path::None ? "Not before the party chooses its path" : "";
}

// A quest in pieces asked about: every missing piece the party holds whole is taken and pays its share; the last one
// does the quest.
QuestTalk talkPieces(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	const QuestRow& quest,
	std::string_view faction
) {
	QuestProgress& progress = party.quests[quest.id];
	int taken = 0;
	for (const QuestPiece& piece : quest.goal.pieces) {
		if (progress.pieces.contains(piece.name))
			continue;
		const auto items = pieceHeld(tables, party, piece);
		if (!items)
			continue;
		for (const auto& [id, n] : *items)
			takeFromGrids(party, id, n);
		progress.pieces.insert(piece.name);
		taken++;
	}
	if (taken == 0)
		return {quest.waiting, piecesText(party, quest)};
	const auto pieces = static_cast<int>(quest.goal.pieces.size());
	const int experience = quest.experience / pieces * taken;
	if (static_cast<int>(progress.pieces.size()) >= pieces)
		return {quest.done, reward(tables, partyTables, party, quest, experience, faction)};
	giveAll(partyTables, party, experience);
	return {quest.part, std::format("{} experience each. {}", experience, piecesText(party, quest))};
}

// The quest is taken, with those that go with it (takenTogether): what they give into the grids, their advance to the
// purse. No room for all they give: not taken.
QuestTalk takeQuest(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells,
	std::string_view faction
) {
	Party after = party;
	int advance = 0;
	for (const QuestRow* q : takenTogether(partyTables, quest)) {
		for (const std::string& id : q->gives)
			if (const ItemRow* item = tables.item(id);
				item != nullptr && putInGrids(tables, after, selected, *item, cells(*item)) < 0)
				return {quest.offer, "No room for the " + item->name + ": make room first"};
		QuestProgress& progress = after.quests[q->id];
		progress.given = true;
		progress.faction = faction;
		advance += q->advance;
	}
	after.gold += advance;
	party = std::move(after);
	return {
		quest.offer,
		"New quest: " + quest.log + (advance > 0 ? std::format(" ({} gold in advance)", advance) : "")
	};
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
	constexpr TsvColumn COLUMNS[] = {{"id", true},	  {"giver"}, // none: given at a new game (plan invitation-letter)
									 {"to"}, // none: the giver (plan kernave-duke)
									 {"title", true}, {"award", true}, {"goal", true},	{"gold"},
									 {"experience"},  {"item"},		   {"offer", true}, {"waiting", true},
									 {"done", true},  {"log", true},   {"needs"}, // plan quest-deliver
									 {"advance"},	  {"reputation"}, // plan reputation
									 {"promote"}, // plan promotion-quests
									 {"part"},		  {"with"}, // plan dukes-errand
									 {"gives"},		  {"during"}, // plan errand-gifts
									 {"path"}, // plan path-choice
									 {"joins"}, // plan fort-steward
									 {"pays"}}; // plan bandit-lair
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
		q.noReputation = r.cell("reputation") == "none";
		if (q.noReputation)
			q.reputation.clear();
		else if (const auto moved = parseReputation(r.cell("reputation"), why))
			q.reputation = *moved;
		else
			r.error("reputation", why);
		if (const std::vector<std::string> promote = r.ids("promote"); !promote.empty()) {
			q.promote = promote[0];
			q.promoteByPath = promote.size() == 2 && promote[1] == "path"; // plan path-choice
			if (promote.size() > 1 && !q.promoteByPath)
				r.error("promote", "CLASS or CLASS path");
		}
		q.path = static_cast<Path>(r.choice("path", PATH_WORDS, 0));
		q.part = r.text("part");
		if (const auto pieces = static_cast<int>(q.goal.pieces.size()); pieces > 0) {
			if (q.part.empty())
				r.error("part", "what is said when a piece is taken");
			if (q.experience % pieces != 0)
				r.error("experience", std::format("does not divide into {} pieces", pieces));
			if (!q.item.empty())
				r.error("item", "a quest in pieces gives none");
		}
		q.with = r.id("with");
		q.gives = r.ids("gives");
		q.during = r.id("during");
		q.joins = r.id("joins");
		q.pays = r.integer("pays", 0, 1'000'000, 0);
		if (q.pays > 0 && q.goal.kind != QuestGoal::Kind::Bring)
			r.error("pays", "with a goal `bring` alone");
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
		for (const QuestPiece& p : q.goal.pieces)
			for (const auto& [item, n] : p.items)
				if (tables.item(item) == nullptr)
					e.add(q.line, "goal: no item '" + item + "' in items/");
		if (!q.goal.map.empty() && !std::filesystem::is_directory(Paths::findDir(mapsDir, q.goal.map)))
			e.add(q.line, "goal: no map '" + q.goal.map + "' in " + mapsDir);
		if ((q.goal.kind == QuestGoal::Kind::Build || q.goal.kind == QuestGoal::Kind::Keeper) &&
			tables.plotBuilding(q.goal.building) == nullptr) // plan fort-church
			e.add(q.line, "goal: no building '" + q.goal.building + "' in plot_buildings.tsv");
		for (const std::vector<QuestBuilder>& trade : q.goal.by)
			for (const QuestBuilder& who : trade)
				if (const NpcRow* row = tables.npc(who.npc); row == nullptr || row->model.empty())
					e.add(q.line, "goal: no person '" + who.npc + "' with a model in npcs.tsv");
		for (const std::string& m : q.goal.monsters)
			if (tables.monster(m) == nullptr)
				e.add(q.line, "goal: no monster '" + m + "' in monsters.tsv");
		for (const std::string& need : q.needs)
			if (!partyTables.questOrTurn(need))
				e.add(q.line, "needs: no quest '" + need + "' in quests.tsv");
		for (const auto& [faction, by] : q.reputation)
			if (tables.faction(faction) == nullptr)
				e.add(q.line, "reputation: no faction '" + faction + "' in factions.tsv");
		for (const std::string& item : q.gives)
			if (tables.item(item) == nullptr)
				e.add(q.line, "gives: no item '" + item + "' in items/");
		if (!q.with.empty()) {
			const QuestRow* head = partyTables.quest(q.with);
			if (head == nullptr)
				e.add(q.line, "with: no quest '" + q.with + "' in quests.tsv");
			else if (!head->with.empty() || head->giver.empty() || head->giver != q.giver)
				e.add(q.line, "with: '" + q.with + "' is taken from this one's giver, on its own");
			if (!q.needs.empty())
				e.add(q.line, "needs: a quest taken with another asks what that one needs");
		}
		if (!q.during.empty() && (q.during == q.id || partyTables.quest(q.during) == nullptr))
			e.add(q.line, "during: no other quest '" + q.during + "' in quests.tsv");
		if (needsItself(partyTables, q))
			e.add(q.line, "needs: '" + q.id + "' needs itself, by way of its needs");
		if (!q.goal.npc.empty() && tables.npc(q.goal.npc) == nullptr)
			e.add(q.line, "goal: no person '" + q.goal.npc + "' in npcs.tsv");
		if (!q.joins.empty() && tables.npc(q.joins) == nullptr)
			e.add(q.line, "joins: no person '" + q.joins + "' in npcs.tsv");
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
		if (!edge.needs.empty() && !partyTables.questOrTurn(edge.needs))
			e.add(edge.line, "edge: needs: no quest '" + edge.needs + "' in quests.tsv");
	for (const RegionEdge& edge : region.text.edges) // plan fort-steward
		if (!edge.until.empty() && !partyTables.questOrTurn(edge.until))
			e.add(edge.line, "edge: until: no quest '" + edge.until + "' in quests.tsv");
	for (const PlacedPlot& p : region.text.plots)
		if (!p.camp.empty() && !partyTables.questOrTurn(p.campFrom))
			e.add(p.line, "plot " + p.id + ": from: no quest '" + p.campFrom + "' in quests.tsv");
	const HeaderValue& hostile = region.text.header.hostile; // plan food-as-days
	if (!hostile.value.empty() && !partyTables.questOrTurn(hostile.value))
		e.add(hostile.line, "hostile: until: no quest '" + hostile.value + "' in quests.tsv");
	for (const auto& [line, gate] : region.text.gates) // plan map-stages
		for (const std::string& quest : {gate.from, gate.until})
			if (!quest.empty() && !partyTables.questOrTurn(quest))
				e.add(line, "from/until: no quest '" + quest + "' in quests.tsv");
	MapErrors goals("quests.tsv");
	for (const QuestRow& q : partyTables.quests) { // plan fort-church
		if (q.goal.plot.empty() || q.goal.map != region.text.header.name.value)
			continue;
		const auto plot = std::ranges::find(region.text.plots, q.goal.plot, &PlacedPlot::id);
		if (plot == region.text.plots.end())
			goals.add(q.line, "goal: no plot '" + q.goal.plot + "' on the map " + q.goal.map);
		else if (!q.goal.building.empty() && plot->fixed != q.goal.building && !plot->fixed.empty())
			goals.add(q.line, "goal: the plot '" + q.goal.plot + "' takes only its own '" + plot->fixed + "'");
	}
	errors.insert(errors.end(), e.all().begin(), e.all().end());
	errors.insert(errors.end(), goals.all().begin(), goals.all().end());
}

void checkChestQuests(
	const PartyTables& partyTables,
	const IndoorMap& map,
	const std::string& dir,
	std::vector<std::string>& errors
) {
	MapErrors e(dir + "/indoor.map");
	for (const PlacedChest& c : map.chests)
		if (!c.from.empty() && !partyTables.questOrTurn(c.from))
			e.add(c.line, "chest " + c.id + ": from: no quest '" + c.from + "' in quests.tsv");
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
			if (!c.needs.empty() && !partyTables.questOrTurn(c.needs))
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
	if (!pathRefusal(party, quest).empty())
		return false;
	if (!quest.during.empty()) {
		const auto it = party.quests.find(quest.during);
		if (it == party.quests.end() || !it->second.given || it->second.done)
			return false;
	}
	return std::ranges::all_of(quest.needs, [&](const std::string& need) { return questDone(party, need); });
}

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

QuestStep questStep(const Party& party, const QuestRow& quest) {
	const auto it = party.quests.find(quest.id);
	if (it == party.quests.end() || !it->second.given)
		return QuestStep::Offer;
	if (it->second.done)
		return QuestStep::Done;
	bool met = it->second.met;
	if (quest.goal.kind == QuestGoal::Kind::Bring || quest.goal.kind == QuestGoal::Kind::Show)
		met = std::ranges::all_of(
				  quest.goal.items,
				  [&](const auto& want) { return countInGrids(party, want.first) >= want.second; }
			  ) &&
			  party.gold >= quest.pays;
	if (quest.goal.kind == QuestGoal::Kind::Escort)
		met = follows(party, quest.goal.npc);
	return met ? QuestStep::Ready : QuestStep::Waiting;
}

const std::string& questHolder(const Party& party, const QuestRow& quest) {
	return quest.to.empty() || questStep(party, quest) == QuestStep::Offer ? quest.giver : quest.to;
}

namespace {

// Plan fort-buildings: it comes with the order of its building (fort.h), no tile before.
bool openedByOrder(const PartyTables& tables, const QuestRow& quest) {
	return std::ranges::contains(tables.fort, quest.id, &FortRow::quest);
}

// Whom the quest would bring along is with the party or away already (plan bandit-lair: freed by the sword, no ransom
// to pay any more): nobody asks for it, given or not.
bool joinedElsewhere(const Party& party, const QuestRow& quest) {
	if (quest.joins.empty() || questDone(party, quest.id))
		return false;
	const auto during = party.quests.find(quest.during);
	return away(party, quest.joins) || (during != party.quests.end() && during->second.done);
}

} // namespace

std::vector<const QuestRow*> questsOf(const PartyTables& tables, const Party& party, std::string_view npc) {
	std::vector<const QuestRow*> out;
	for (const QuestRow& q : tables.quests)
		// None: the party's from the start (plan invitation-letter), its tile only at its `to` person.
		if (const std::string& at = questHolder(party, q);
			!at.empty() && at == npc && !joinedElsewhere(party, q) &&
			(questStep(party, q) != QuestStep::Offer ||
			 (q.with.empty() && questOpen(party, q) && !openedByOrder(tables, q))))
			out.push_back(&q);
	return out;
}

std::vector<const QuestRow*> takenTogether(const PartyTables& tables, const QuestRow& quest) {
	std::vector<const QuestRow*> out{&quest};
	for (const QuestRow& q : tables.quests)
		if (q.with == quest.id)
			out.push_back(&q);
	return out;
}

std::vector<const QuestRow*> currentQuests(const PartyTables& tables, const Party& party) {
	std::vector<const QuestRow*> out;
	for (const QuestRow& q : tables.quests)
		if (const QuestStep step = questStep(party, q);
			(step == QuestStep::Waiting || step == QuestStep::Ready) && !joinedElsewhere(party, q))
			out.push_back(&q);
	return out;
}

int questsDone(const Party& party) {
	return static_cast<int>(std::ranges::count_if(party.quests, [](const auto& q) { return q.second.done; }));
}

std::optional<std::vector<std::pair<std::string, int>>>
pieceHeld(const Tables& tables, const Party& party, const QuestPiece& piece) {
	switch (piece.kind) {
	case QuestPiece::Kind::Later:
		return std::nullopt;
	case QuestPiece::Kind::Items:
		for (const auto& [id, n] : piece.items)
			if (countInGrids(party, id) < n)
				return std::nullopt;
		return piece.items;
	case QuestPiece::Kind::Colours: {
		std::map<std::string, std::vector<std::string>> colours; // the basic potion: the reagents that make it
		for (const AlchemyRow& m : tables.alchemy)
			if (!m.rank)
				colours[m.result].push_back(m.input1);
		std::vector<std::vector<std::string>> wanted;
		wanted.reserve(colours.size());
		for (auto& [result, reagents] : colours)
			wanted.push_back(std::move(reagents));
		return oneOfEach(party, wanted, static_cast<size_t>(piece.count));
	}
	case QuestPiece::Kind::Mixes: {
		std::vector<std::vector<std::string>> wanted;
		for (const AlchemyRow& m : tables.alchemy)
			if (m.rank == piece.rank && !std::ranges::contains(wanted, std::vector{m.result}))
				wanted.push_back({m.result});
		if (wanted.empty()) // no such mix in the game yet
			return std::nullopt;
		return oneOfEach(party, wanted, piece.count > 0 ? static_cast<size_t>(piece.count) : wanted.size());
	}
	}
	return std::nullopt;
}

std::string piecesText(const Party& party, const QuestRow& quest) {
	if (quest.goal.pieces.empty())
		return {};
	const std::string brought = pieceNames(party, quest, true), missing = pieceNames(party, quest, false);
	return (brought.empty() ? "" : "Brought: " + brought + ". ") + (missing.empty() ? "" : "Missing: " + missing + ".");
}

std::string questLogLine(const Party& party, const QuestRow& quest) {
	const auto it = party.quests.find(quest.id);
	if (it != party.quests.end() && !quest.goal.by.empty()) // plan fort-church
		return quest.log + (it->second.met ? " (it stands)" : it->second.pieces.empty() ? "" : " (they are at work)");
	if (quest.goal.pieces.empty())
		return quest.log;
	return std::format(
		"{} ({} of {})",
		quest.log,
		it == party.quests.end() ? 0 : it->second.pieces.size(),
		quest.goal.pieces.size()
	);
}

const ClassRow* promotionOf(const PartyTables& tables, const QuestRow& quest, Path path) {
	if (!quest.promoteByPath)
		return tables.classRow(quest.promote);
	const auto row = std::ranges::find_if(tables.classes, [&](const ClassRow& c) {
		return c.from == quest.promote && c.path == path;
	});
	return row != tables.classes.end() ? &*row : nullptr;
}

std::string promoteParty(const PartyTables& tables, Party& party, const ClassRow& to) {
	const ClassRow& base = tables.baseClass(to);
	std::string names;
	int promoted = 0;
	bool ofClass = false;
	for (int m = 0; m < PARTY_SIZE; m++) {
		Character& c = party.members[static_cast<size_t>(m)];
		const ClassRow* row = tables.classRow(c.classId);
		if (row == nullptr || tables.baseClass(*row).id != base.id)
			continue;
		ofClass = true;
		if (c.classId != to.from) // promoted before
			continue;
		changeClass(tables, c, to);
		grant(tables, party, m, "promotion_" + to.id);
		names += (promoted++ == 0 ? "" : ", ") + c.name;
	}
	if (promoted > 0)
		return "Promoted to " + to.name + ": " + names;
	if (ofClass)
		return {};
	for (int m = 0; m < PARTY_SIZE; m++)
		grant(tables, party, m, "honorary_" + to.id);
	return "The party is now Honorary " + to.name;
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
	const QuestStep step = questStep(party, quest);
	if (step != QuestStep::Done) // plan path-choice: the other side's oath once one is sworn
		if (std::string why = pathRefusal(party, quest); !why.empty())
			return {quest.waiting, std::move(why)};
	switch (step) {
	case QuestStep::Offer:
		return takeQuest(tables, partyTables, party, selected, quest, cells, faction);
	case QuestStep::Waiting:
		if (quest.goal.kind == QuestGoal::Kind::Pieces)
			return talkPieces(tables, partyTables, party, quest, faction);
		return {quest.waiting, {}};
	case QuestStep::Done:
		return {quest.done, {}};
	case QuestStep::Ready:
		break;
	}
	// The reward: its item first, refused without room before anything is taken. What is only shown stays (plan
	// fort-steward).
	const bool takes = quest.goal.kind != QuestGoal::Kind::Show;
	const auto takeGoal = [&](Party& from) {
		for (const auto& [id, n] : quest.goal.items)
			if (takes)
				takeFromGrids(from, id, n);
	};
	if (const ItemRow* item = tables.item(quest.item)) {
		// The bring goal's items leave the grids first: their cells may be the item's room.
		Party after = party;
		takeGoal(after);
		if (putInGrids(tables, after, selected, *item, cells(*item)) < 0)
			return {quest.waiting, "No room for the " + item->name + ": make room first"};
		party = std::move(after);
	} else
		takeGoal(party);
	return {quest.done, reward(tables, partyTables, party, quest, quest.experience, faction)};
}

std::vector<const QuestRow*>
markKills(const PartyTables& tables, Party& party, std::string_view map, const Cleared& cleared) {
	std::vector<const QuestRow*> met;
	for (const QuestRow& q : tables.quests) {
		if (q.goal.kind != QuestGoal::Kind::Kill || q.goal.map != map)
			continue;
		const auto it = party.quests.find(q.id);
		if (it != party.quests.end() && it->second.met)
			continue;
		if (cleared(q.goal.monsters, q.goal.keys)) {
			party.quests[q.id].met = true;
			met.push_back(&q);
		}
	}
	return met;
}

bool questItemSpare(const PartyTables& tables, const Party& party, const ItemRow& item) {
	if (item.kind != ItemKind::Quest)
		return false;
	if (countInGrids(party, item.id) > 0)
		return true;
	bool asked = false;
	for (const QuestRow& q : tables.quests) {
		if (!std::ranges::contains(q.goal.items, item.id, &std::pair<std::string, int>::first))
			continue;
		if (!questDone(party, q.id))
			return false;
		asked = true;
	}
	return asked;
}
