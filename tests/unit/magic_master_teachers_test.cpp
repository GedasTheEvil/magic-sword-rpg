// The masters and grandmasters of magic (plan magic-master-teachers): one master a path for every school, the
// grandmasters on the school's own path, the refusals at each, and the master books in reach of either path. On the
// shipped tables and talk files.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/shop_row.h"
#include "../../src/rules/shops.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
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

constexpr std::array SCHOOLS =
	{Skill::Fire, Skill::Air, Skill::Water, Skill::Earth, Skill::Spirit, Skill::Mind, Skill::Body};

struct Teacher {
	const NpcRow* who = nullptr;
	RankTeaching lesson;
};
std::vector<Teacher> teachers(Skill school, Rank rank) {
	std::vector<Teacher> out;
	for (const NpcRow& person : shipped().tables.npcs)
		if (const auto talk = shipped().talk.find(person.talk); talk != shipped().talk.end())
			for (const RankTeaching& t : talk->second.ranks)
				if (t.skill == school && t.rank == rank)
					out.push_back({&person, t});
	return out;
}

// A third tier caster of the school one rank below, a member of every guild, rich.
Party pupil(Skill school, Rank below, Path path) {
	Party p = defaultParty(shipped().party);
	p.gold = 5000;
	p.path = path;
	Character& c = p.members[0];
	c.classId = school < Skill::Spirit ? "sorcerer_dark" : "missionary_light";
	c.skills[static_cast<size_t>(school)] = {10, below};
	c.awards.emplace_back("guild_earth");
	return p;
}

RankLesson learn(Party& p, const Teacher& t) {
	return learnRank(shipped().tables, shipped().party, p, 0, t.lesson, shopOf(shipped().party, t.who->id));
}

} // namespace

TEST_CASE("magic-master-teachers: a master on each path for every school; the other path and no path are refused") {
	for (const Skill school : SCHOOLS) {
		const std::string name = shipped().party.skill(school).name;
		CAPTURE(name);
		const std::vector<Teacher> all = teachers(school, Rank::Master);
		REQUIRE(all.size() == 2);
		CHECK(all[0].lesson.path != all[1].lesson.path);
		for (const Teacher& t : all) {
			CAPTURE(t.who->id);
			const Path own = t.lesson.path;
			Party none = pupil(school, Rank::Expert, Path::None);
			CHECK(learn(none, t).message == "Master " + name + ": not before the party chooses its path");
			Party other = pupil(school, Rank::Expert, own == Path::Dark ? Path::Light : Path::Dark);
			CHECK(
				learn(other, t).message ==
				"Master " + name + ": only on the " + (own == Path::Dark ? "Pagan" : "Christian") + " path"
			);
			CHECK(other.gold == 5000);
			Party sworn = pupil(school, Rank::Expert, own);
			CHECK(learn(sworn, t).check == RankLearnCheck::Ok);
			CHECK(sworn.members[0].skill(school).rank == Rank::Master);
			CHECK(sworn.gold == 3000);
		}
	}
}

TEST_CASE("magic-master-teachers: one grandmaster a school, the elements' Pagan, the self schools' Christian") {
	for (const Skill school : SCHOOLS) {
		const std::string name = shipped().party.skill(school).name;
		CAPTURE(name);
		const std::vector<Teacher> all = teachers(school, Rank::Grandmaster);
		REQUIRE(all.size() == 1);
		const Path own = school < Skill::Spirit ? Path::Dark : Path::Light;
		Party other = pupil(school, Rank::Master, own == Path::Dark ? Path::Light : Path::Dark);
		CHECK(
			learn(other, all[0]).message ==
			"Grandmaster " + name + ": only on the " + (own == Path::Dark ? "Pagan" : "Christian") + " path"
		);
		Party sworn = pupil(school, Rank::Master, own);
		CHECK(learn(sworn, all[0]).check == RankLearnCheck::Ok);
		CHECK(sworn.members[0].skill(school).rank == Rank::Grandmaster);
		CHECK(sworn.gold == 0);
	}
}

TEST_CASE(
	"magic-master-teachers: the master books at Ambrosius' and at Wendel's, no guild; the two without use nowhere"
) {
	const auto sells = [](const char* keeper, const std::string& id) {
		const ShopRow* shop = shopOf(shipped().party, keeper);
		REQUIRE(shop != nullptr);
		CHECK(shop->guild.empty());
		return std::ranges::any_of(shop->stock, [&](const auto& ware) { return ware.first == id && ware.second == 1; });
	};
	for (const SpellRow& s : shipped().tables.spells) {
		if (s.rank != Rank::Master)
			continue;
		CAPTURE(s.id);
		const bool useful = s.id != "soften_stone" && s.id != "clear_mind";
		CHECK(sells("ambrosius", "book_" + s.id) == useful);
		CHECK(sells("wendel", "book_" + s.id) == useful);
	}
}
