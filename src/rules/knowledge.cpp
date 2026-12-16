#include "knowledge.h"
#include "../core/paths.h"

#include "awards.h"
#include <algorithm>
#include <format>

namespace {

// Its award row's text ("Cartography"), or the id.
std::string nameOf(const PartyTables& tables, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr ? row->text : std::string(id);
}

} // namespace

bool knows(const Party& party, std::string_view id) { return std::ranges::contains(party.knowledge, id); }

LearnCheck canLearn(const PartyTables& tables, const Party& party, std::string_view id) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	if (row == nullptr)
		return LearnCheck::NotKnowledge;
	if (knows(party, id))
		return LearnCheck::Known;
	if (party.gold < row->price)
		return LearnCheck::Gold;
	return LearnCheck::Ok;
}

LearnCheck learn(const PartyTables& tables, Party& party, std::string_view id) {
	const LearnCheck check = canLearn(tables, party, id);
	if (check != LearnCheck::Ok)
		return check;
	party.gold -= tables.knowledgeRow(id)->price;
	grant(tables, party, 0, id);
	return check;
}

std::string learnText(const PartyTables& tables, const Party& party, std::string_view id, LearnCheck check) {
	const std::string name = nameOf(tables, id);
	const KnowledgeRow* row = tables.knowledgeRow(id);
	switch (check) {
	case LearnCheck::Ok:
		return std::format("The party learns {} for {} gold", name, row->price);
	case LearnCheck::Known:
		return std::format("The party knows {} already", name);
	case LearnCheck::Gold:
		return std::format("{} costs {} gold: the party has {}", name, row->price, party.gold);
	case LearnCheck::NotKnowledge:
		break;
	}
	return std::format("'{}' is not a knowledge", id);
}

std::string learnTitle(const PartyTables& tables, std::string_view id) { return "Learn " + nameOf(tables, id); }

std::string learnOffer(const PartyTables& tables, std::string_view id) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	return std::format("I can teach you {} for {} gold.", nameOf(tables, id), row != nullptr ? row->price : 0);
}

void giveStartKnowledge(const PartyTables& tables, Party& party) {
	for (const KnowledgeRow& k : tables.knowledge)
		if (k.start)
			grant(tables, party, 0, k.id);
}

void checkTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	for (const auto& [id, t] : talk)
		for (const Teaching& teach : t.teaches)
			if (tables.knowledgeRow(teach.id) == nullptr)
				errors.push_back(
					std::format(
						"{}:{}: teaches: no knowledge '{}' in knowledge.tsv",
						Paths::find(talkDir, id + ".txt"),
						teach.line,
						teach.id
					)
				);
}
