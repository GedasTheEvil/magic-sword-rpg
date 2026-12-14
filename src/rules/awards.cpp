#include "awards.h"

#include <algorithm>

namespace {

const std::vector<std::string>& listOf(const AwardRow& row, const Party& party, int member) {
	return row.kind == AwardKind::Knowledge ? party.knowledge : party.members[static_cast<size_t>(member)].awards;
}

} // namespace

bool grant(const PartyTables& tables, Party& party, int member, std::string_view id) {
	const AwardRow* row = tables.award(id);
	if (row == nullptr || member < 0 || member >= PARTY_SIZE || has(tables, party, member, id))
		return false;
	auto& list = row->kind == AwardKind::Knowledge ? party.knowledge
												   : party.members[static_cast<size_t>(member)].awards;
	list.emplace_back(id);
	return true;
}

bool has(const PartyTables& tables, const Party& party, int member, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr && member >= 0 && member < PARTY_SIZE &&
		   std::ranges::contains(listOf(*row, party, member), id);
}

std::vector<const AwardRow*> awardsOf(const PartyTables& tables, const Party& party, int member) {
	std::vector<const AwardRow*> out;
	if (member < 0 || member >= PARTY_SIZE)
		return out;
	for (size_t k = 0; k < AWARD_KIND_NAMES.size(); k++) {
		const auto kind = static_cast<AwardKind>(k);
		const std::vector<std::string>& list = kind == AwardKind::Knowledge
												   ? party.knowledge
												   : party.members[static_cast<size_t>(member)].awards;
		for (const std::string& id : list)
			if (const AwardRow* row = tables.award(id); row != nullptr && row->kind == kind)
				out.push_back(row);
	}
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
