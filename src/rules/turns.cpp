#include "turns.h"

#include "party_tables.h"
#include "quests.h"
#include "../world/tsv.h"
#include <algorithm>

std::vector<TurnRow> parseTurns(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"turn", true}, {"needs", true}, {"text", true}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<TurnRow> rows;
	for (const TsvRow& line : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(line);
		TurnRow t;
		t.line = line.line;
		t.id = r.id("turn");
		t.needs = r.ids("needs");
		t.text = r.text("text");
		if (r.rowOk() && std::ranges::contains(rows, t.id, &TurnRow::id))
			r.error("turn", "'" + t.id + "' again");
		for (const std::string& need : t.needs)
			if (need == t.id)
				r.error("needs", "'" + t.id + "' needs itself");
		if (r.rowOk())
			rows.push_back(std::move(t));
	}
	return rows;
}

void checkTurns(const PartyTables& tables, MapErrors& errors) {
	for (auto row = tables.turns.begin(); row != tables.turns.end(); ++row) {
		if (tables.quest(row->id) != nullptr)
			errors.add(row->line, "turn: '" + row->id + "' is a quest of quests.tsv");
		for (const std::string& need : row->needs)
			if (tables.quest(need) == nullptr && !std::ranges::contains(tables.turns.begin(), row, need, &TurnRow::id))
				errors.add(row->line, "needs: '" + need + "' is no quest of quests.tsv and no turn above");
	}
}

void reachTurns(const PartyTables& tables, Party& party) {
	for (const TurnRow& t : tables.turns)
		if (!questDone(party, t.id) &&
			std::ranges::all_of(t.needs, [&](const std::string& need) { return questDone(party, need); }))
			party.quests[t.id] = {.given = true, .met = true, .done = true};
}
