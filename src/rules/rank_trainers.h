#ifndef RANK_TRAINERS_H
#define RANK_TRAINERS_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include "../world/talk.h"
#include <cstdint>
#include <string>
#include <vector>

// Rank trainers (plan rank-trainers; design.md Party, Skills), MM's way: a person whose talk file has `trains SKILL
// RANK` lines (talk.h) teaches a character the skill's next rank for gold, once its level reaches the rank's, up to
// the class's maximum (canRaiseRank, character.h). The price: the rank's in skill_ranks.tsv, fixed (the user,
// 2026-12-22): no Merchant haggle, no tongue, nothing makes it cheaper or dearer. A guild teaches its members alone.
// Master and above of a magic school only on the lesson's path (lessonPath, plan path-choice). GL-free;
// tests/unit/rank_trainers_test.cpp, path_choice_test.cpp.

// The talk's rank lessons (null: none) in skills the character's class can learn at all (skills.tsv), whatever its
// highest rank: a tile each, the others are not listed.
[[nodiscard]] std::vector<RankTeaching> ranksOffered(const PartyTables& tables, const Character& c, const Talk* talk);
// A lesson's tile id: "fire:expert".
[[nodiscard]] std::string rankId(const RankTeaching& lesson);
// What the rank costs: its price in skill_ranks.tsv, the same for everyone.
[[nodiscard]] int rankPrice(const PartyTables& tables, Rank rank);

// The path a party must be on for the lesson (plan path-choice; design.md, The path): master of an elemental or a self
// school its teacher's, their grandmaster the Pagan and the Christian, Light and Dark their own at any rank; none: open
// to all.
[[nodiscard]] Path lessonPath(const RankTeaching& lesson);

// Why member `member` can or cannot learn the rank: NoOne (no such member), Unable (not conscious), ClassCannot (above
// the class's maximum), Has (at that rank or above), NotMember (`shop` is a guild's and the member not in it),
// NotKnown (the skill itself), RankBefore (the rank below it is missing), Path (the lesson is a
// path's and the party has chosen none), OtherPath (it chose the other one), Level (the skill's too low), Gold. Checked
// in that order.
enum class RankLearnCheck : std::uint8_t {
	Ok,
	NoOne,
	Unable,
	ClassCannot,
	Has,
	NotMember,
	NotKnown,
	RankBefore,
	Path,
	OtherPath,
	Level,
	Gold
};
[[nodiscard]] RankLearnCheck canLearnRank(
	const PartyTables& tables,
	const Party& party,
	int member,
	const RankTeaching& lesson,
	const ShopRow* shop
);
// Learns it if canLearnRank allows it: the price leaves the purse, the rank is set, the maxima follow (Bodybuilding,
// Meditation; the current health and mana stay). What it did, for the message line: "Egle becomes an expert in Fire
// magic for 500 gold"; a refusal: the tile's title.
struct RankLesson {
	RankLearnCheck check = RankLearnCheck::NoOne;
	std::string message;
};
RankLesson learnRank(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const RankTeaching& lesson,
	const ShopRow* shop
);
// The character's tile, after canLearnRank: "Expert Fire magic for 500" (Ok, Gold), else why not: "Expert needs Fire
// magic level 4", "No Hunter is an expert in Air magic", "Egle is an expert in Fire magic", "Egle does not know Fire
// magic", "Egle is no expert in Fire magic", "Master Fire magic: not before the party chooses its path", "Master Fire
// magic: only on the Pagan path", "Egle is not a member", "Egle cannot learn now".
[[nodiscard]] std::string
learnRankTitle(const PartyTables& tables, const Character& c, const RankTeaching& lesson, RankLearnCheck check);

#endif
