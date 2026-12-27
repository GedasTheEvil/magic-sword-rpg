#include "awards.h"
#include "award_row.h"
#include "class_row.h"
#include "party_tables.h"

#include <algorithm>

bool grant(const PartyTables& tables, Party& party, int member, std::string_view id) {
	if (tables.award(id) == nullptr || member < 0 || member >= PARTY_SIZE || has(tables, party, member, id))
		return false;
	party.members[static_cast<size_t>(member)].awards.emplace_back(id);
	return true;
}

bool has(const PartyTables& tables, const Party& party, int member, std::string_view id) {
	return tables.award(id) != nullptr && member >= 0 && member < PARTY_SIZE &&
		   std::ranges::contains(party.members[static_cast<size_t>(member)].awards, id);
}

std::vector<const AwardRow*> awardsOf(const PartyTables& tables, const Party& party, int member) {
	std::vector<const AwardRow*> out;
	if (member < 0 || member >= PARTY_SIZE)
		return out;
	const std::vector<std::string>& list = party.members[static_cast<size_t>(member)].awards;
	for (size_t k = 0; k < AWARD_KIND_NAMES.size(); k++)
		for (const std::string& id : list)
			if (const AwardRow* row = tables.award(id); row != nullptr && row->kind == static_cast<AwardKind>(k))
				out.push_back(row);
	return out;
}
std::string awardText(const PartyTables& tables, const Character& c, const AwardRow& row, bool info) {
	std::string text = info ? row.info : row.text;
	if (const size_t at = text.find("{class}"); at != std::string::npos) {
		const ClassRow* cls = tables.classRow(row.classId);
		text.replace(at, 7, cls != nullptr ? className(*cls, c.sex) : row.classId);
	}
	return text;
}
