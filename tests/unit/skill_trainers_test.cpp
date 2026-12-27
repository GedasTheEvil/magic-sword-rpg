// A teacher for every rank a class can reach (plan skill-trainers), on the shipped tables and talk files: a skill or a
// class's rank added later needs its teacher too.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/skill_teachers.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

const Talk& talkOf(const NpcRow& person) { return shipped().talk.at(person.talk); }

// The people who teach the skill's rank (normal: the skill itself).
std::vector<const NpcRow*> teachers(Skill skill, Rank rank) {
	std::vector<const NpcRow*> out;
	for (const NpcRow& person : shipped().tables.npcs) {
		const auto talk = shipped().talk.find(person.talk);
		if (talk == shipped().talk.end())
			continue;
		const ShopRow* shop = shopOf(shipped().party, person.id);
		const bool teaches = rank == Rank::Normal
								 ? std::ranges::contains(skillsTaught(shipped().tables, &talk->second, shop), skill)
								 : std::ranges::any_of(talk->second.ranks, [&](const RankTeaching& t) {
									   return t.skill == skill && t.rank == rank;
								   });
		if (teaches)
			out.push_back(&person);
	}
	return out;
}

bool isMagic(Skill s) { return shipped().party.skill(s).group == SkillGroup::Magic; }

// Whether some class before the last promotion reaches the rank.
bool reached(Skill skill, Rank rank) {
	return std::ranges::any_of(shipped().party.classes, [&](const ClassRow& row) {
		const std::optional<Rank> max = row.maxRank[static_cast<size_t>(skill)];
		return row.tier <= 2 && max && *max >= rank;
	});
}

} // namespace

TEST_CASE("skill-trainers: every skill and every rank up to master that a class reaches has a teacher") {
	for (int i = 1; i < SKILLS; i++) {
		const auto skill = static_cast<Skill>(i);
		if (skill == Skill::Light || skill == Skill::Dark) // the path's
			continue;
		CAPTURE(SKILL_NAMES[static_cast<size_t>(i)]);
		CHECK_FALSE(teachers(skill, Rank::Normal).empty());
		REQUIRE(reached(skill, Rank::Expert));
		CHECK_FALSE(teachers(skill, Rank::Expert).empty());
		if (reached(skill, Rank::Master) && !isMagic(skill)) // a school's master waits for the path
			CHECK_FALSE(teachers(skill, Rank::Master).empty());
	}
}

TEST_CASE("skill-trainers: a teacher of a rank stays in their house: no walker, no one for hire") {
	for (const NpcRow& person : shipped().tables.npcs) {
		const auto talk = shipped().talk.find(person.talk);
		if (talk == shipped().talk.end() || talk->second.ranks.empty())
			continue;
		CAPTURE(person.id);
		CHECK_FALSE(person.building.empty());
		CHECK(talkOf(person).hire.empty());
	}
}

TEST_CASE("skill-trainers: a guild's keeper teaches no rank above the guild's") {
	for (const NpcRow& person : shipped().tables.npcs) {
		const ShopRow* shop = shopOf(shipped().party, person.id);
		if (shop == nullptr || shop->guild.empty())
			continue;
		CAPTURE(person.id);
		for (const RankTeaching& t : talkOf(person).ranks)
			if (isMagic(t.skill))
				CHECK(t.rank <= shop->rank);
	}
}
