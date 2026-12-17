#ifndef AWARDS_H
#define AWARDS_H

#include "character.h"
#include "party_tables.h"
#include <string>
#include <string_view>
#include <vector>

// Awards (plan awards-page, MM's Awards page; design.md UI): what a character has done and earned, rows of
// awards.tsv. Each is the character's own (Character::awards): the quest code grants a quest to all four, the
// promotion to the one promoted, a knowledge to the one who learned it or was born to it (plan knowledge-per-person).
// GL-free; tests/unit/awards_test.cpp.

// Grants award `id` to character `member`. Once: a second grant does nothing. False when it was had already or `id`
// is not an award.
bool grant(const PartyTables& tables, Party& party, int member, std::string_view id);
// Whether character `member` has it.
[[nodiscard]] bool has(const PartyTables& tables, const Party& party, int member, std::string_view id);
// The awards on character `member`'s page, grouped by kind in AwardKind's order (knowledge, promotions, quests), each
// group in the order earned.
[[nodiscard]] std::vector<const AwardRow*> awardsOf(const PartyTables& tables, const Party& party, int member);
// Its row's text, or with `info` its right-click text, for character c: `{class}` the class's name for its sex.
[[nodiscard]] std::string
awardText(const PartyTables& tables, const Character& c, const AwardRow& row, bool info = false);

#endif
