#include "reading.h"
#include "knowledge.h"
#include "../world/item_row.h"
#include "award_row.h"
#include "party_tables.h"
#include <format>

namespace {

constexpr const char* LETTERS = "letters";
constexpr const char* RUNE_LORE = "rune_lore";

// Its award row's text ("Letters", "Latin"), or the id.
std::string nameOf(const PartyTables& tables, std::string_view id) {
	const AwardRow* row = tables.award(id);
	return row != nullptr ? row->text : std::string(id);
}

} // namespace

ReadCheck canRead(const Character& c, const ItemRow& item) {
	switch (item.script) {
	case Script::None:
		return ReadCheck::Ok;
	case Script::Letters:
		if (!knows(c, LETTERS))
			return ReadCheck::NoLetters;
		return knows(c, item.tongue) ? ReadCheck::Ok : ReadCheck::NoTongue;
	case Script::Runes:
		return knows(c, RUNE_LORE) ? ReadCheck::Ok : ReadCheck::NoRuneLore;
	}
	return ReadCheck::Ok;
}

std::string readRefusal(const PartyTables& partyTables, const Character& c, const ItemRow& item, ReadCheck check) {
	std::string needs;
	switch (check) {
	case ReadCheck::Ok:
		return {};
	case ReadCheck::NoLetters:
		needs = nameOf(partyTables, LETTERS);
		if (!knows(c, item.tongue))
			needs += " and " + nameOf(partyTables, item.tongue);
		break;
	case ReadCheck::NoTongue:
		needs = nameOf(partyTables, item.tongue);
		break;
	case ReadCheck::NoRuneLore:
		needs = nameOf(partyTables, RUNE_LORE);
		break;
	}
	return std::format("{} cannot read this: it needs {}", c.name, needs);
}
