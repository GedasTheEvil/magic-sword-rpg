#ifndef AWARD_ROW_H
#define AWARD_ROW_H

#include "party_names.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The rows of awards.tsv and knowledge.tsv (party_tables.h).

// An award (plan awards-page, MM's Awards page): a quest done, a promotion, a knowledge (plan knowledge), a guild's
// membership (plan magic-guilds: bought as a knowledge is). Its kind's order is the page's: knowledge first.
enum class AwardKind : std::uint8_t { Knowledge, Guild, Promotion, Quest };
constexpr std::array<const char*, 4> AWARD_KIND_NAMES = {"knowledge", "guild", "promotion", "quest"};
struct AwardRow {
	std::string id;
	AwardKind kind = AwardKind::Quest;
	std::string text; // its row on the page; `{class}`: the class's name for the character's sex (awardText)
	std::string info; // the right-click's longer text, `{class}` as text's
	std::string classId; // a promotion: the class row it promotes to
	int line = 0;
};

// A knowledge (plans knowledge, knowledge-per-person; design.md Party): the kind that prices it, the homelands that
// know it from birth. Its name and right-click text are its award row's (kind knowledge, or guild: a guild's
// membership, plan magic-guilds): every knowledge has one, every knowledge or guild award a row here.
struct KnowledgeRow {
	std::string id;
	std::optional<LessonKind> kind; // what a teacher asks for it (plan lesson-prices); none: never taught (Olden)
	std::array<bool, HOMELANDS> start{}; // by Homeland: a new character of it knows it (all: the Olden tongue)
	std::vector<std::string> startClasses; // tier 1 class ids: a new character of it knows it (plan foraging-knowledge)
	int line = 0;
};

#endif
