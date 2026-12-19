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

// A guild's membership (plan magic-guilds): joined, not learned.
bool isGuild(const PartyTables& tables, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr && row->kind == AwardKind::Guild;
}

} // namespace

bool knows(const Character& c, std::string_view id) { return std::ranges::contains(c.awards, id); }

bool knows(const Party& party, std::string_view id) {
	return std::ranges::any_of(party.members, [&](const Character& c) { return conscious(c) && knows(c, id); });
}

LearnCheck canLearn(const PartyTables& tables, const Party& party, int member, std::string_view id) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	if (row == nullptr || member < 0 || member >= PARTY_SIZE)
		return LearnCheck::NotKnowledge;
	if (knows(party.members[static_cast<size_t>(member)], id))
		return LearnCheck::Known;
	if (party.gold < row->price)
		return LearnCheck::Gold;
	return LearnCheck::Ok;
}

LearnCheck learn(const PartyTables& tables, Party& party, int member, std::string_view id) {
	const LearnCheck check = canLearn(tables, party, member, id);
	if (check != LearnCheck::Ok)
		return check;
	party.gold -= tables.knowledgeRow(id)->price;
	grant(tables, party, member, id);
	return check;
}

std::string
learnText(const PartyTables& tables, const Party& party, int member, std::string_view id, LearnCheck check) {
	const std::string name = nameOf(tables, id);
	const KnowledgeRow* row = tables.knowledgeRow(id);
	const std::string who = member >= 0 && member < PARTY_SIZE ? party.members[static_cast<size_t>(member)].name
															   : "No one";
	const bool guild = isGuild(tables, id);
	switch (check) {
	case LearnCheck::Ok:
		return std::format("{} {} {} for {} gold", who, guild ? "joins the" : "learns", name, row->price);
	case LearnCheck::Known:
		return guild ? std::format("{} is a member of the {} already", who, name)
					 : std::format("{} knows {} already", who, name);
	case LearnCheck::Gold:
		return std::format("{} costs {} gold: the party has {}", name, row->price, party.gold);
	case LearnCheck::NotKnowledge:
		break;
	}
	return std::format("'{}' is not a knowledge", id);
}

std::string learnTitle(const PartyTables& tables, std::string_view id) {
	return (isGuild(tables, id) ? "Join the " : "Learn ") + nameOf(tables, id);
}

std::string learnOffer(const PartyTables& tables, std::string_view id) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	const int price = row != nullptr ? row->price : 0;
	if (isGuild(tables, id))
		return std::format("I can make you a member of the {} for {} gold.", nameOf(tables, id), price);
	return std::format("I can teach you {} for {} gold.", nameOf(tables, id), price);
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
