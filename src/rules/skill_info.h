#ifndef SKILL_INFO_H
#define SKILL_INFO_H

#include "party_names.h"
#include "talk_options.h"
#include "../world/rule_names.h"
#include "../world/tables_fwd.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>

struct Character;

// A skill's info box (plan skill-info-box, MM8's layout), on the Skills page and on a teacher's or trainer's tile: what
// the skill is, what each rank does, coloured by whether the character can ever reach it, and the bonus on its level.
// GL-free; drawn by game/skill_info_view.h; tests/unit/skill_info_test.cpp.

// Whether a character can reach a rank of a skill, learned already or not.
enum class RankReach : std::uint8_t {
	Open, // its class reaches it
	Promotion, // a class it can still be promoted to does
	Never,
};
// `path`: the party's. Once chosen, only its third tier counts; before, either.
[[nodiscard]] RankReach rankReach(const PartyTables& tables, const Character& c, Skill skill, Rank rank, Path path);

struct SkillInfoBox {
	struct Line {
		std::string label, text; // "Expert", "Each level takes 2% off the recovery"
		RankReach reach = RankReach::Open;
	};
	std::string name, description;
	std::array<Line, RANKS> ranks; // by Rank
	std::string bonus; // "Bonus: +5", the class's, the hired help's and the items' in one sum; empty: none
};
[[nodiscard]] SkillInfoBox skillInfoBox(const PartyTables& tables, const Character& c, Skill skill, Path path);

// The box of a Learn or rank tile (a right-click) for the selected character `c`; none for another tile.
[[nodiscard]] std::optional<SkillInfoBox>
lessonInfo(const PartyTables& tables, const Character& c, const TalkOption& option, Path path);

#endif
