// Rank trainers (plan rank-trainers): the `trains SKILL RANK` line, the prices of skill_ranks.tsv, the tiles by class,
// each refusal, the rank and gold after, the class's maximum, master of a magic school before the path. On the shipped
// tables and talk files.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include "../../src/rules/class_row.h"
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

Talker talker(const char* id) {
	const NpcRow* row = shipped().tables.npc(id);
	REQUIRE(row != nullptr);
	return {row, &shipped().talk.at(row->talk), shopOf(shipped().party, id)};
}

// The rank tiles member `selected` sees at `id`'s.
std::vector<TalkOption> tiles(const char* id, const Party& p, int selected) {
	std::vector<TalkOption> all = talkOptions(talker(id), p, shipped().tables, shipped().party, selected);
	std::erase_if(all, [](const TalkOption& o) { return o.kind != TalkOption::Kind::Rank; });
	return all;
}

TalkAct take(const TalkOption& option, const char* id, Party& p, int selected) {
	return act(option, talker(id), p, shipped().tables, shipped().party, selected, [](const ItemRow&) {
		return ItemCells{};
	});
}

// Darius the Fighter, Rūta the Herbalist, Bruno the Missionary, Eglė the Sorcerer.
Party party(int gold) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	return p;
}

void setSkill(Character& c, Skill skill, int level, Rank rank) { c.skills[static_cast<size_t>(skill)] = {level, rank}; }

constexpr RankTeaching FIRE_EXPERT{Skill::Fire, Rank::Expert, 0};

} // namespace

TEST_CASE("rank-trainers: a `trains SKILL RANK` line beside a training hall's `trains MAX`; bad ones are errors") {
	MapErrors errors("t.txt");
	const Talk t = parseTalk("greeting\nHi.\ntrains 10\ntrains fire expert\ntrains fire  master  pagan\n", errors);
	CHECK(errors.all().empty());
	CHECK(t.trains == 10);
	REQUIRE(t.ranks.size() == 2);
	CHECK(rankId(t.ranks[0]) == "fire:expert");
	CHECK(rankId(t.ranks[1]) == "fire:master");
	CHECK(t.ranks[1].line == 5);
	for (const char* bad :
		 {"trains fire",
		  "trains sorcery expert",
		  "trains fire normal",
		  "trains fire great",
		  "trains fire expert master",
		  "trains fire master", // plan path-choice: whose master?
		  "trains fire master light",
		  "trains fire expert pagan",
		  "trains fire grandmaster pagan",
		  "trains sword master pagan",
		  "trains air expert\ntrains air expert"}) {
		CAPTURE(bad);
		MapErrors found("t.txt");
		parseTalk(std::string("greeting\nHi.\n") + bad + "\n", found);
		CHECK(found.all().size() == 1);
	}
}

TEST_CASE("rank-trainers: skill_ranks.tsv prices each rank above the one before") {
	const PartyTables& t = shipped().party;
	CHECK(t.rankPrice == std::array<int, RANKS>{0, 500, 2000, 5000});
	PartyTables parsed;
	MapErrors errors("r.tsv");
	parseSkillRanks(
		"id\tname\tlevel\tprice\nnormal\tNormal\t1\t0\nexpert\tExpert\t4\t0\nmaster\tMaster\t7\t9\n"
		"grandmaster\tGrandmaster\t10\t10\n",
		parsed,
		errors
	);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("price: not above normal's") != std::string::npos);
}

TEST_CASE("rank-trainers: who teaches the ranks of the schools and of alchemy (plan magic-master-teachers)") {
	std::vector<std::string> all;
	for (const auto& [id, t] : shipped().talk)
		for (const RankTeaching& r : t.ranks)
			if (r.skill == Skill::Alchemy || shipped().party.skill(r.skill).group == SkillGroup::Magic)
				all.push_back(
					id + " " + rankId(r) + (r.path == Path::None ? "" : " ") + PATH_WORDS[static_cast<size_t>(r.path)]
				);
	std::ranges::sort(all);
	CHECK(
		all == std::vector<std::string>{
				   "almantas spirit:master pagan",
				   "almantas water:grandmaster",
				   "ambrosius earth:master christian",
				   "audrius air:expert",
				   "austeja mind:master pagan",
				   "austeja spirit:expert",
				   "dietmar body:grandmaster",
				   "dietmar body:master christian",
				   "gerold mind:master christian",
				   "gerold spirit:expert",
				   "gerold spirit:grandmaster",
				   "gerold spirit:master christian",
				   "gintare fire:expert",
				   "hedwig body:expert",
				   "ludger air:master christian",
				   "ludger fire:master christian",
				   "ludger mind:expert",
				   "ludger mind:grandmaster",
				   "milda alchemy:master",
				   "milda body:master pagan",
				   "rusne water:expert",
				   "savva water:master christian",
				   "tarvydas air:grandmaster",
				   "tarvydas air:master pagan",
				   "tarvydas fire:grandmaster",
				   "tarvydas fire:master pagan",
				   "tarvydas water:master pagan",
				   "ugne fire:expert",
				   "vejas air:expert",
				   "visvaldas earth:expert",
				   "visvaldas earth:grandmaster",
				   "visvaldas earth:master pagan",
				   "zieda alchemy:expert"
			   }
	);
}

TEST_CASE("rank-trainers: a tile for the selected one's class; the gold leaves, the rank comes, the level stays") {
	Party p = party(1100);
	Character& egle = p.members[3];
	egle.awards.emplace_back("guild_fire");
	setSkill(egle, Skill::Fire, 5, Rank::Normal);
	CHECK(tiles("ugne", p, 0).empty()); // a Fighter learns no fire at all
	const std::vector<TalkOption> shown = tiles("ugne", p, 3);
	REQUIRE(shown.size() == 1);
	CHECK(shown[0].title == "Expert Fire magic for 500");
	CHECK(shown[0].enabled);
	CHECK(shown[0].icon == TalkOption::Icon::Coin);
	const TalkAct done = take(shown[0], "ugne", p, 3);
	CHECK(done.then == TalkAct::Then::Stay);
	CHECK(done.message == egle.name + " becomes an expert in Fire magic for 500 gold");
	CHECK(egle.skill(Skill::Fire).rank == Rank::Expert);
	CHECK(egle.skill(Skill::Fire).level == 5);
	CHECK(p.gold == 600);
	const std::vector<TalkOption> after = tiles("ugne", p, 3);
	CHECK(after[0].title == egle.name + " is an expert in Fire magic");
	CHECK_FALSE(after[0].enabled);

	Character& ruta = p.members[1];
	setSkill(ruta, Skill::Alchemy, 4, Rank::Normal);
	take(tiles("zieda", p, 1).at(0), "zieda", p, 1);
	CHECK(ruta.skill(Skill::Alchemy).rank == Rank::Expert);
	CHECK(p.gold == 100);
}

TEST_CASE("rank-trainers: each refusal says why and changes nothing") {
	Party p = party(499);
	Character& egle = p.members[3];
	const ShopRow* guild = shopOf(shipped().party, "ugne");
	const auto refused = [&](int member, const RankTeaching& lesson, RankLearnCheck check, const std::string& says) {
		CAPTURE(says);
		const Party before = p;
		const RankLesson no = learnRank(shipped().tables, shipped().party, p, member, lesson, guild);
		CHECK(no.check == check);
		CHECK(no.message == says);
		CHECK(p.gold == before.gold);
		if (member >= 0)
			CHECK(
				p.members[static_cast<size_t>(member)].skill(lesson.skill).rank ==
				before.members[static_cast<size_t>(member)].skill(lesson.skill).rank
			);
	};
	setSkill(egle, Skill::Fire, 4, Rank::Normal);
	refused(3, FIRE_EXPERT, RankLearnCheck::NotMember, egle.name + " is not a member");
	egle.awards.emplace_back("guild_fire");
	refused(3, FIRE_EXPERT, RankLearnCheck::Gold, "Expert Fire magic for 500");
	const TalkOption dear = tiles("ugne", p, 3).at(0);
	CHECK_FALSE(dear.enabled);
	CHECK(dear.title.substr(dear.redFrom) == "500");
	setSkill(egle, Skill::Fire, 3, Rank::Normal);
	refused(3, FIRE_EXPERT, RankLearnCheck::Level, "Expert needs Fire magic level 4");
	CHECK(tiles("ugne", p, 3).at(0).icon == TalkOption::Icon::None);
	setSkill(egle, Skill::Fire, 0, Rank::Normal);
	refused(3, FIRE_EXPERT, RankLearnCheck::NotKnown, egle.name + " does not know Fire magic");
	setSkill(egle, Skill::Fire, 7, Rank::Normal);
	refused(
		3,
		{Skill::Fire, Rank::Grandmaster, 0},
		RankLearnCheck::ClassCannot,
		"No Sorcerer is a grandmaster in Fire magic"
	);
	refused(-1, FIRE_EXPERT, RankLearnCheck::NoOne, "No one to teach");
	egle.conditions.set(static_cast<size_t>(Condition::Unconscious));
	refused(3, FIRE_EXPERT, RankLearnCheck::Unable, egle.name + " cannot learn now");
}

TEST_CASE("rank-trainers: up to the class's maximum; the rank before first; no master of magic before the path") {
	Party p = party(100000);
	Character& c = p.members[0];
	const auto check = [&](Skill skill, Rank rank, Path path = Path::None) {
		return canLearnRank(shipped().party, p, 0, {skill, rank, 0, path}, nullptr);
	};
	setSkill(c, Skill::Sword, 10, Rank::Normal);
	CHECK(check(Skill::Sword, Rank::Expert) == RankLearnCheck::Ok);
	CHECK(check(Skill::Sword, Rank::Master) == RankLearnCheck::ClassCannot); // a Fighter's sword: expert
	c.classId = "fighter_champion";
	CHECK(check(Skill::Sword, Rank::Master) == RankLearnCheck::RankBefore);
	CHECK(
		learnRankTitle(shipped().party, c, {Skill::Sword, Rank::Master, 0}, RankLearnCheck::RankBefore) ==
		c.name + " is no expert in Sword"
	);
	setSkill(c, Skill::Sword, 6, Rank::Expert);
	CHECK(check(Skill::Sword, Rank::Master) == RankLearnCheck::Level);
	setSkill(c, Skill::Sword, 7, Rank::Expert);
	CHECK(check(Skill::Sword, Rank::Master) == RankLearnCheck::Ok);
	setSkill(c, Skill::Sword, 7, Rank::Master);
	CHECK(check(Skill::Sword, Rank::Expert) == RankLearnCheck::Has);

	c.classId = "sorcerer_elementalist";
	setSkill(c, Skill::Fire, 7, Rank::Expert);
	CHECK(check(Skill::Fire, Rank::Master, Path::Dark) == RankLearnCheck::Path);
	CHECK(
		learnRankTitle(shipped().party, c, {Skill::Fire, Rank::Master, 0, Path::Dark}, RankLearnCheck::Path) ==
		"Master Fire magic: not before the party chooses its path"
	);
}

TEST_CASE("rank-trainers: the price is fixed, Merchant or not; Meditation's rank raises the maximum mana") {
	Party p = party(499);
	Character& egle = p.members[3];
	setSkill(egle, Skill::Merchant, 10, Rank::Grandmaster); // haggles in any shop
	setSkill(egle, Skill::Meditation, 4, Rank::Normal);
	updateMaxima(shipped().tables, shipped().party, egle);
	const int manaMax = egle.manaMax, mana = egle.mana;
	const RankTeaching lesson{Skill::Meditation, Rank::Expert, 0};
	CHECK(learnRank(shipped().tables, shipped().party, p, 3, lesson, nullptr).check == RankLearnCheck::Gold);
	CHECK(p.gold == 499);
	p.gold = 500;
	CHECK(learnRankTitle(shipped().party, egle, lesson, RankLearnCheck::Ok) == "Expert Meditation for 500");
	CHECK(learnRank(shipped().tables, shipped().party, p, 3, lesson, nullptr).check == RankLearnCheck::Ok);
	CHECK(p.gold == 0);
	CHECK(egle.manaMax > manaMax);
	CHECK(egle.mana == mana);
}

TEST_CASE("weapon-armour-ranks: a lesson's info box says what the ranks do and where the learner stands") {
	Party p = party(0);
	Character& c = p.members[0];
	setSkill(c, Skill::Sword, 4, Rank::Normal);
	setSkill(c, Skill::Axe, 0, Rank::Normal);
	const auto info = [&](TalkOption::Kind kind, const char* id) {
		return lessonInfo(shipped().party, c, {kind, id, "a tile"});
	};
	const std::string sword = info(TalkOption::Kind::Rank, "sword:expert");
	CHECK(sword.starts_with("Sword\n"));
	CHECK(sword.contains("\nExpert: each level takes 2% off the recovery."));
	CHECK(sword.ends_with(": level 4, Normal"));
	CHECK(info(TalkOption::Kind::Skill, "axe").ends_with(" does not know it"));
	CHECK(info(TalkOption::Kind::Topic, "sword").empty());
}
