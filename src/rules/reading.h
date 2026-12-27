#ifndef READING_H
#define READING_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <string>

// Reading (plan letters-runes, game-lore.md Tongues and letters, Runes): a book or letter in letters needs the reader
// to know letters and its tongue; a rune staff, painted cloth or rune stone needs rune lore. Each reader's own
// knowledge (plan knowledge-per-person): another member who reads does not help. The right-click's info box shows the
// text only to one who can read it (itemInfoBox, character_screen.h); a spell is learned only from a book or stone its
// learner reads (canLearn, magic.h). GL-free; tests/unit/reading_test.cpp.

enum class ReadCheck : std::uint8_t { Ok, NoLetters, NoTongue, NoRuneLore };
// Script none: anyone reads it.
[[nodiscard]] ReadCheck canRead(const Character& c, const ItemRow& item);
// "Eglė cannot read this: it needs Letters and Latin" ("...: it needs Latin", "...: it needs Rune lore"); empty for Ok.
[[nodiscard]] std::string
readRefusal(const PartyTables& partyTables, const Character& c, const ItemRow& item, ReadCheck check);

#endif
