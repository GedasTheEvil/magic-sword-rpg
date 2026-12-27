#ifndef SCROLLS_H
#define SCROLLS_H

#include "character.h"
#include "magic.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include <string>
#include <string_view>

// Spell scrolls (plan spell-scrolls, design.md Magic): an item (items/scrolls.tsv) that casts its spell once, for
// anyone who reads it (canRead, reading.h: a scroll's letters and tongue, a rune stick's rune lore): at the item's
// level and rank, no mana, the spell not known, no skill. Dropped on the reader's paper doll (character_screen.h's
// drop); an aimed spell is aimed as a cast one, FightState::cast casts it and takes the item. GL-free;
// tests/unit/scrolls_test.cpp.

// The skill the scroll casts at.
[[nodiscard]] SkillLevel scrollSkill(const ItemRow& scroll);
// Whether `c` can cast from it now: it is in their pack, they are able to act and sane, they read it, not recovering.
[[nodiscard]] CastCheck
canCastScroll(const PartyTables& partyTables, const Character& c, const ItemRow& scroll, bool recovering);
// The message line's why; empty for Ok.
[[nodiscard]] std::string scrollRefusal(
	const PartyTables& partyTables,
	const Character& c,
	const ItemRow& scroll,
	const SpellRow& spell,
	CastCheck check
);
[[nodiscard]] bool hasItem(const Character& c, std::string_view id);
// Takes one item `id` out of the pack; false: none there.
bool useUp(Character& c, std::string_view id);

#endif
