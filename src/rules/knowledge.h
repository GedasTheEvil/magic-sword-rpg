#ifndef KNOWLEDGE_H
#define KNOWLEDGE_H

#include "character.h"
#include "lesson_prices.h"
#include "party_names.h"
#include "../world/talk.h"
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Knowledge (plans knowledge, knowledge-per-person; design.md Party): what a character knows without a level or rank
// (a tongue, letters, rune lore, cartography), from birth by its homeland or learned once from a teacher for gold, no
// skill points, no class limit. Each character's own (an award of Character::awards, on its Awards page); the party
// can use it while a conscious member knows it. Its rows: knowledge.tsv. GL-free; tests/unit/knowledge_test.cpp.

[[nodiscard]] bool knows(const Character& c, std::string_view id);
// Whether a conscious member (conscious, character.h) knows it: talk and maps (plan knowledge-per-person).
[[nodiscard]] bool knows(const Party& party, std::string_view id);

// Whether `id` is a guild's membership (plan magic-guilds): joined, not learned.
[[nodiscard]] bool isGuild(const PartyTables& tables, std::string_view id);

enum class LearnCheck : std::uint8_t { Ok, NotKnowledge, Unable, Known, Gold };
// Whether character `member` can learn `id` now: a knowledge row with a kind, the character conscious (plan
// talk-tile-icons), not known to it yet, its price in the purse. Checked in that order. The price here and below: the
// member's own of the row's kind on `terms` (lessonPrice, plan lesson-prices).
[[nodiscard]] LearnCheck
canLearn(const PartyTables& tables, const Party& party, int member, std::string_view id, const LessonTerms& terms = {});
// Learns it if canLearn allows it: the price leaves the purse, the knowledge is the character's (its award). What
// canLearn said.
LearnCheck
learn(const PartyTables& tables, Party& party, int member, std::string_view id, const LessonTerms& terms = {});
// The message line's text: "Eglė learns Cartography for 500 gold", "Eglė knows Cartography already", "Cartography
// costs 500 gold: the party has 120". A guild's membership (plan magic-guilds): "Eglė joins the Guild of Fire for 50
// gold", "Eglė is a member of the Guild of Fire already". Not conscious: "Eglė cannot learn now", "... join now".
[[nodiscard]] std::string learnText(
	const PartyTables& tables,
	const Party& party,
	int member,
	std::string_view id,
	LearnCheck check,
	const LessonTerms& terms = {}
);
// A teacher's tile for the member (plan talk-tile-icons), after canLearn: "Learn Cartography for 500", a tongue's
// "Learn Germanic for 200", a guild's "Join the Guild of Fire for 50" (Ok, Gold); "Eglė knows Cartography", "Eglė is a
// member"; "Eglė cannot learn now".
[[nodiscard]] std::string learnTitle(
	const PartyTables& tables,
	const Party& party,
	int member,
	std::string_view id,
	LearnCheck check,
	const LessonTerms& terms = {}
);
// Their offer under the greeting, at the member's price as on its tile: "I can teach you Cartography for 500 gold.", "I
// can teach you the Germanic tongue for 200 gold."; a guild's "I can make you a member of the Guild of Fire for 50
// gold.".
[[nodiscard]] std::string learnOffer(
	const PartyTables& tables,
	const Party& party,
	int member,
	std::string_view id,
	const LessonTerms& terms = {}
);
// Tongues (plan languages, game-lore.md Tongues and letters): a person speaks the tongues of npcs.tsv's `speaks`
// (default Baltic). The party talks with them while a conscious member knows one; else they say only
// notUnderstood's line (no topics, no quests, no teaching), and trade costs FOREIGN_MARKUP percent more (shops.h).
[[nodiscard]] bool understands(const Party& party, const NpcRow& person);
// "You don't understand Baltic.": the person's first tongue, its award row's text without " tongue".
[[nodiscard]] std::string notUnderstood(const PartyTables& tables, const NpcRow& person);
// Every person's tongues are knowledge rows: errors as `<tablesDir>/npcs.tsv:12: speaks: ...`; so is every book's
// tongue (plan letters-runes): `<tablesDir>/items/books.tsv:12: tongue: ...`.
void checkTongues(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
);

// Every `teaches ID` names a knowledge row that has a kind (Olden has none): errors as `<talkDir>/eitvilas.txt:12:
// teaches: ...`.
void checkTeachers(
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

#endif
