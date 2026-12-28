#include "knowledge.h"
#include "../core/paths.h"

#include "awards.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "award_row.h"
#include "party_tables.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>

namespace {

// Its award row's text ("Cartography"), or the id.
std::string nameOf(const PartyTables& tables, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr ? row->text : std::string(id);
}

// A tongue's short name (plan languages): its award row's text without " tongue" ("Baltic"); else the whole text.
std::string shortName(const PartyTables& tables, std::string_view id) {
	std::string name = nameOf(tables, id);
	if (constexpr std::string_view TONGUE = " tongue"; name.ends_with(TONGUE))
		name.resize(name.size() - TONGUE.size());
	return name;
}

// What the member pays; 0: no such knowledge or member, or one never taught.
int priceOf(const PartyTables& tables, const Party& party, int member, std::string_view id, const LessonTerms& terms) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	if (row == nullptr || !row->kind || member < 0 || member >= PARTY_SIZE)
		return 0;
	return lessonPrice(tables, *row->kind, party.members[static_cast<size_t>(member)], terms);
}

} // namespace

bool isGuild(const PartyTables& tables, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr && row->kind == AwardKind::Guild;
}

bool knows(const Character& c, std::string_view id) { return std::ranges::contains(c.awards, id); }

bool knows(const Party& party, std::string_view id) {
	return std::ranges::any_of(party.members, [&](const Character& c) { return conscious(c) && knows(c, id); });
}

LearnCheck
canLearn(const PartyTables& tables, const Party& party, int member, std::string_view id, const LessonTerms& terms) {
	const KnowledgeRow* row = tables.knowledgeRow(id);
	if (row == nullptr || !row->kind || member < 0 || member >= PARTY_SIZE)
		return LearnCheck::NotKnowledge;
	if (!conscious(party.members[static_cast<size_t>(member)]))
		return LearnCheck::Unable;
	if (knows(party.members[static_cast<size_t>(member)], id))
		return LearnCheck::Known;
	if (party.gold < priceOf(tables, party, member, id, terms))
		return LearnCheck::Gold;
	return LearnCheck::Ok;
}

LearnCheck learn(const PartyTables& tables, Party& party, int member, std::string_view id, const LessonTerms& terms) {
	const LearnCheck check = canLearn(tables, party, member, id, terms);
	if (check != LearnCheck::Ok)
		return check;
	party.gold -= priceOf(tables, party, member, id, terms);
	grant(tables, party, member, id);
	return check;
}

std::string learnText(
	const PartyTables& tables,
	const Party& party,
	int member,
	std::string_view id,
	LearnCheck check,
	const LessonTerms& terms
) {
	const std::string name = nameOf(tables, id);
	const int price = priceOf(tables, party, member, id, terms);
	const std::string who = member >= 0 && member < PARTY_SIZE ? party.members[static_cast<size_t>(member)].name
															   : "No one";
	const bool guild = isGuild(tables, id);
	switch (check) {
	case LearnCheck::Ok:
		return std::format(
			"{} {} {} for {} gold",
			who,
			guild						? "joins the"
			: name.ends_with(" tongue") ? "learns the" // plan languages
										: "learns",
			name,
			price
		);
	case LearnCheck::Unable:
		return std::format("{} cannot {} now", who, guild ? "join" : "learn");
	case LearnCheck::Known:
		return guild ? std::format("{} is a member of the {} already", who, name)
					 : std::format("{} knows {} already", who, name);
	case LearnCheck::Gold:
		return std::format("{} costs {} gold: the party has {}", name, price, party.gold);
	case LearnCheck::NotKnowledge:
		break;
	}
	return std::format("'{}' is not a knowledge", id);
}

bool understands(const Party& party, const NpcRow& person) {
	return std::ranges::any_of(person.speaks, [&](const std::string& tongue) { return knows(party, tongue); });
}

std::string notUnderstood(const PartyTables& tables, const NpcRow& person) {
	return std::format(
		"You don't understand {}.",
		shortName(tables, person.speaks.empty() ? "baltic" : person.speaks.front())
	);
}

void checkTongues(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
) {
	for (const NpcRow& person : tables.npcs)
		for (const std::string& tongue : person.speaks)
			if (partyTables.knowledgeRow(tongue) == nullptr)
				errors.push_back(
					std::format(
						"{}/npcs.tsv:{}: speaks: no knowledge '{}' in knowledge.tsv",
						tablesDir,
						person.line,
						tongue
					)
				);
	for (const ItemRow& item : tables.items) // a book's tongue (plan letters-runes)
		if (!item.tongue.empty() && partyTables.knowledgeRow(item.tongue) == nullptr)
			errors.push_back(
				std::format(
					"{}/{}:{}: tongue: no knowledge '{}' in knowledge.tsv",
					tablesDir,
					itemFile(item.kind),
					item.line,
					item.tongue
				)
			);
}

std::string learnTitle(
	const PartyTables& tables,
	const Party& party,
	int member,
	std::string_view id,
	LearnCheck check,
	const LessonTerms& terms
) {
	const bool guild = isGuild(tables, id);
	switch (check) {
	case LearnCheck::Ok:
	case LearnCheck::Gold:
		return std::format(
			"{} {} for {}",
			guild ? "Join the" : "Learn",
			shortName(tables, id),
			priceOf(tables, party, member, id, terms)
		);
	case LearnCheck::Known: {
		const std::string& who = party.members[static_cast<size_t>(member)].name;
		return guild ? who + " is a member" : std::format("{} knows {}", who, shortName(tables, id));
	}
	case LearnCheck::Unable:
	case LearnCheck::NotKnowledge:
		break;
	}
	return learnText(tables, party, member, id, check, terms);
}

std::string
learnOffer(const PartyTables& tables, const Party& party, int member, std::string_view id, const LessonTerms& terms) {
	const int price = priceOf(tables, party, member, id, terms);
	if (isGuild(tables, id))
		return std::format("I can make you a member of the {} for {} gold.", nameOf(tables, id), price);
	const std::string name = nameOf(tables, id); // a tongue: "the Baltic tongue" (plan languages)
	return std::format("I can teach you {}{} for {} gold.", name.ends_with(" tongue") ? "the " : "", name, price);
}

void checkTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	for (const auto& [id, t] : talk)
		for (const Teaching& teach : t.teaches) {
			const KnowledgeRow* row = tables.knowledgeRow(teach.id);
			if (row != nullptr && row->kind)
				continue;
			errors.push_back(
				std::format(
					"{}:{}: teaches: {} '{}' in knowledge.tsv",
					Paths::find(talkDir, id + ".txt"),
					teach.line,
					row == nullptr ? "no knowledge" : "no kind, so never taught:",
					teach.id
				)
			);
		}
}
