// The party's path (plan path-choice): chosen once, by a quest's `path` reward; the masters and grandmasters of magic
// it opens and closes; the third promotion's row by it; Light and Dark in the tier 3 rows alone; the Awards page's row;
// the save. On the shipped tables, with quests of the test's own.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/award_row.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_path.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/reputation.h"
#include "../../src/rules/save_game.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p};
	}();
	return s;
}

Party party() {
	Party p = defaultParty(shipped().party); // fighter, herbalist, missionary, sorcerer
	p.gold = 100000;
	return p;
}

// The shipped tables with the awards of the Fighter's and the Hunter's third promotions.
PartyTables withThirdAwards() {
	PartyTables t = shipped().party;
	for (const char* row : {"fighter_light", "fighter_dark", "hunter_light", "hunter_dark"})
		for (const char* kind : {"promotion_", "honorary_"}) {
			AwardRow a;
			a.id = std::string(kind) + row;
			a.kind = AwardKind::Promotion;
			a.text = "Promoted to {class}";
			a.classId = row;
			t.awards.push_back(a);
		}
	return t;
}

// A quest whose goal is met as soon as it is given: nothing to bring.
QuestRow freeQuest(const char* id) {
	QuestRow q;
	q.id = id;
	q.giver = "vytenis";
	q.offer = "offer";
	q.waiting = "waiting";
	q.done = "done";
	q.reputation = {{"duke", 1}};
	return q;
}

QuestTalk talk(const PartyTables& tables, Party& p, const QuestRow& quest) {
	return talkQuest(shipped().tables, tables, p, 0, quest, [](const ItemRow&) { return ItemCells{}; });
}

RankLearnCheck check(Party& p, int member, const RankTeaching& lesson) {
	return canLearnRank(shipped().party, p, member, lesson, nullptr);
}

} // namespace

TEST_CASE("path-choice: set once, the reputations with it; refused twice") {
	Party p = party();
	CHECK(p.path == Path::None);
	CHECK(choosePath(shipped().tables, p, Path::None).empty());
	const std::vector<std::string> said = choosePath(shipped().tables, p, Path::Dark);
	REQUIRE(said.size() == 3);
	CHECK(said[0] == "The party takes the Pagan path");
	CHECK(p.path == Path::Dark);
	CHECK(reputation(p, "baltic") == REPUTATION_PATH);
	CHECK(choosePath(shipped().tables, p, Path::Light).empty());
	CHECK(choosePath(shipped().tables, p, Path::Dark).empty());
	CHECK(p.path == Path::Dark);
	CHECK(reputation(p, "baltic") == REPUTATION_PATH);
}

TEST_CASE("path-choice: master of a school from a teacher of the party's path alone") {
	Party p = party();
	Character& c = p.members[3];
	c.classId = "sorcerer_elementalist";
	c.skills[static_cast<size_t>(Skill::Fire)] = {7, Rank::Expert};
	const RankTeaching pagan{Skill::Fire, Rank::Master, 0, Path::Dark};
	const RankTeaching christian{Skill::Fire, Rank::Master, 0, Path::Light};
	CHECK(check(p, 3, pagan) == RankLearnCheck::Path);
	CHECK(check(p, 3, christian) == RankLearnCheck::Path);
	p.path = Path::Dark;
	CHECK(check(p, 3, pagan) == RankLearnCheck::Ok);
	CHECK(check(p, 3, christian) == RankLearnCheck::OtherPath);
	const RankLesson no = learnRank(shipped().tables, shipped().party, p, 3, christian, nullptr);
	CHECK(no.message == "Master Fire magic: only on the Christian path");
	CHECK(p.gold == 100000);
	p.path = Path::Light;
	CHECK(check(p, 3, pagan) == RankLearnCheck::OtherPath);
	CHECK(learnRank(shipped().tables, shipped().party, p, 3, christian, nullptr).check == RankLearnCheck::Ok);
	CHECK(c.skill(Skill::Fire).rank == Rank::Master);
}

TEST_CASE("path-choice: grandmaster of the elements Pagan only, of the self schools Christian only") {
	Party p = party();
	Character& mage = p.members[3];
	Character& priest = p.members[2];
	mage.classId = "sorcerer_dark";
	priest.classId = "missionary_dark";
	for (const Skill s : {Skill::Fire, Skill::Air, Skill::Water, Skill::Earth})
		mage.skills[static_cast<size_t>(s)] = {10, Rank::Master};
	for (const Skill s : {Skill::Spirit, Skill::Mind, Skill::Body})
		priest.skills[static_cast<size_t>(s)] = {10, Rank::Master};
	const auto expect = [&](RankLearnCheck elements, RankLearnCheck self) {
		for (const Skill s : {Skill::Fire, Skill::Air, Skill::Water, Skill::Earth})
			CHECK(check(p, 3, {s, Rank::Grandmaster, 0}) == elements);
		for (const Skill s : {Skill::Spirit, Skill::Mind, Skill::Body})
			CHECK(check(p, 2, {s, Rank::Grandmaster, 0}) == self);
	};
	expect(RankLearnCheck::Path, RankLearnCheck::Path);
	p.path = Path::Dark;
	expect(RankLearnCheck::Ok, RankLearnCheck::OtherPath);
	p.path = Path::Light;
	expect(RankLearnCheck::OtherPath, RankLearnCheck::Ok);
}

TEST_CASE("path-choice: before the choice normal and expert magic, and every rank of the other skills, stay open") {
	for (int s = 1; s < SKILLS; s++)
		for (int r = 1; r < RANKS; r++) {
			const auto skill = static_cast<Skill>(s);
			const auto rank = static_cast<Rank>(r);
			CAPTURE(SKILL_NAMES[static_cast<size_t>(s)]);
			CAPTURE(r);
			const bool school = skill >= Skill::Fire && skill <= Skill::Body;
			if (skill == Skill::Light)
				CHECK(lessonPath({skill, rank, 0}) == Path::Light);
			else if (skill == Skill::Dark)
				CHECK(lessonPath({skill, rank, 0}) == Path::Dark);
			else if (!school || rank == Rank::Expert)
				CHECK(lessonPath({skill, rank, 0}) == Path::None);
			CHECK(taughtByPath(skill, rank) == (school && rank == Rank::Master));
		}
}

TEST_CASE("path-choice: Light and Dark are learned in the tier 3 rows of their path alone") {
	for (const ClassRow& c : shipped().party.classes) {
		CAPTURE(c.id);
		CHECK((!c.maxRank[static_cast<size_t>(Skill::Light)] || c.path == Path::Light));
		CHECK((!c.maxRank[static_cast<size_t>(Skill::Dark)] || c.path == Path::Dark));
	}
}

TEST_CASE("path-choice: a quest's `path` reward sets it; the other side's is refused after") {
	const PartyTables& t = shipped().party;
	QuestRow order = freeQuest("oath_order"), balts = freeQuest("oath_balts");
	order.path = Path::Light;
	balts.path = Path::Dark;
	Party p = party();
	CHECK(questOpen(p, order));
	talk(t, p, order); // both are taken, one is sworn
	talk(t, p, balts);
	const QuestTalk sworn = talk(t, p, order);
	CHECK(sworn.said == "done");
	CHECK(sworn.message.contains("The party takes the Christian path"));
	CHECK(p.path == Path::Light);
	const int gold = p.gold;
	const QuestTalk late = talk(t, p, balts);
	CHECK(late.said == "waiting");
	CHECK(late.message == "The party has chosen the Christian path already");
	CHECK(p.path == Path::Light);
	CHECK(p.gold == gold);
	CHECK_FALSE(questDone(p, "oath_balts"));
	CHECK_FALSE(questOpen(p, balts));
	CHECK(talk(t, p, order).said == "done"); // the thanks after, no refusal
}

TEST_CASE("path-choice: `promote CLASS path` moves the class on to the row of the party's path") {
	const PartyTables t = withThirdAwards();
	QuestRow third = freeQuest("third");
	third.promote = "fighter_champion";
	third.promoteByPath = true;
	CHECK(promotionOf(t, third, Path::None) == nullptr);
	CHECK(promotionOf(t, third, Path::Light)->id == "fighter_light");
	CHECK(promotionOf(t, third, Path::Dark)->id == "fighter_dark");
	for (const Path path : {Path::Light, Path::Dark}) {
		Party p = party();
		p.members[0].classId = "fighter_champion";
		CHECK_FALSE(questOpen(p, third)); // not before the path
		CHECK(talk(t, p, third).message == "Not before the party chooses its path");
		choosePath(shipped().tables, p, path);
		CHECK(questOpen(p, third));
		talk(t, p, third);
		const QuestTalk done = talk(t, p, third);
		const ClassRow& to = *promotionOf(t, third, path);
		CHECK(done.message.contains("Promoted to " + to.name));
		CHECK(p.members[0].classId == to.id);
		CHECK(has(t, p, 0, "promotion_" + to.id));
		CHECK(p.members[3].classId == "sorcerer");
	}
	Party p = party(); // no Hunter in it
	choosePath(shipped().tables, p, Path::Dark);
	third.promote = "hunter_tracker";
	talk(t, p, third);
	talk(t, p, third);
	CHECK(has(t, p, 3, "honorary_hunter_dark"));

	QuestRow second = freeQuest("second"); // a tier 2 row is the same on every path
	second.promote = "fighter_champion";
	CHECK(promotionOf(t, second, Path::None)->id == "fighter_champion");
	CHECK(promotionOf(t, second, Path::Dark)->id == "fighter_champion");
}

TEST_CASE("path-choice: quests.tsv's `path` column and `promote CLASS path`") {
	const std::string head = "id\ttitle\taward\tgoal\toffer\twaiting\tdone\tlog\tpromote\tpath\n";
	const std::string row = "q\tT\tquest_bat_cave\tbring dagger 1\to\tw\td\tl\t";
	MapErrors errors("quests.tsv");
	const std::vector<QuestRow> rows = parseQuests(
		head + row + "fighter_champion path\tpagan\nr" + row.substr(1) + "fighter_champion\t\n",
		errors
	);
	CHECK(errors.all().empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].promote == "fighter_champion");
	CHECK(rows[0].promoteByPath);
	CHECK(rows[0].path == Path::Dark);
	CHECK_FALSE(rows[1].promoteByPath);
	CHECK(rows[1].path == Path::None);
	for (const char* bad : {"fighter_champion road\t", "a path b\t", "\tdark"}) {
		CAPTURE(bad);
		MapErrors found("quests.tsv");
		(void)parseQuests(head + row + bad + "\n", found);
		CHECK(found.all().size() == 1);
	}
}

TEST_CASE("path-choice: a third promotion without its awards or its class rows is a table error") {
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / "msr-path-choice-tables";
	std::filesystem::remove_all(dir);
	std::filesystem::copy(TABLES_DIR, dir, std::filesystem::copy_options::recursive);
	const auto errorsWith = [&](const std::string& promote) {
		std::filesystem::copy_file(
			std::string(TABLES_DIR) + "/quests.tsv",
			dir / "quests.tsv",
			std::filesystem::copy_options::overwrite_existing
		);
		std::ofstream(dir / "quests.tsv", std::ios::app)
			<< "third\t\t\tT\tquest_bat_cave\tbring dagger 1\t\t\t\to\tw\td\tl\t\t\t\t" << promote << "\n";
		std::vector<std::string> errors;
		(void)loadPartyTables(dir.string(), errors);
		return errors;
	};
	const std::vector<std::string> noAwards = errorsWith("fighter_champion path");
	CHECK(noAwards.size() == 4); // promotion_ and honorary_ of both paths
	CHECK(std::ranges::all_of(noAwards, [](const std::string& e) { return e.contains("no promotion award"); }));
	CHECK(errorsWith("fighter path").size() == 3); // tier 1, and no tier 3 row after it
	CHECK(errorsWith("fighter_champion").empty());
	std::filesystem::remove_all(dir);
}

TEST_CASE("path-choice: the Awards page shows the path first under Promotions, for everyone") {
	const CharacterScreenLayout layout = characterScreen(CharacterPage::Awards);
	Party p = party();
	for (Character& c : p.members)
		c.awards.clear();
	CHECK(awardsPage(layout, shipped().party, p, 0).empty);
	p.path = Path::Dark;
	const AwardsPageLayout alone = awardsPage(layout, shipped().party, p, 3);
	REQUIRE(alone.lines.size() == 2);
	CHECK_FALSE(alone.lines[0].isRow());
	CHECK(alone.lines[0].kind == AwardKind::Promotion);
	CHECK(alone.lines[1].text == "The Pagan path");
	const ui::Rect& r = alone.lines[1].rect;
	const AwardLine* pointed = awardLineAt(alone, r.x + 1.f, r.cy());
	REQUIRE(pointed != nullptr);
	CHECK(pointed->path == Path::Dark);

	p.members[0].awards = {"quest_bat_cave", "promotion_fighter_champion", "baltic"};
	const AwardsPageLayout all = awardsPage(layout, shipped().party, p, 0);
	// Knowledge, Baltic; Promotions, the path, Champion; Quests, the bat cave
	REQUIRE(all.lines.size() == 7);
	CHECK(all.lines[2].kind == AwardKind::Promotion);
	CHECK(all.lines[3].path == Path::Dark);
	CHECK(all.lines[4].award->id == "promotion_fighter_champion");
	CHECK_FALSE(all.lines[5].isRow());
	CHECK(all.lines[5].kind == AwardKind::Quest);
}

TEST_CASE("path-choice: the path saves and loads; an older save has none") {
	const SaveTables tables{shipped().tables, shipped().party, MEDIA_DIR};
	GameState g;
	g.mapDir = CONTENT_DIR "maps/regions/pagirys";
	g.party = party();
	SaveHead head;
	head.map = "pagirys";
	std::vector<std::string> warnings;
	std::string error;
	const auto load = [&](const std::string& text) {
		SaveHead read;
		return readSave(text, tables, read, warnings, error);
	};
	const std::string without = writeSave(g, head);
	CHECK_FALSE(without.contains("\npath\t"));
	const std::unique_ptr<GameState> old = load(without);
	REQUIRE_MESSAGE(old, error);
	CHECK(old->party.path == Path::None);
	for (const Path path : {Path::Light, Path::Dark}) {
		g.party.path = path;
		const std::string text = writeSave(g, head);
		CHECK(text.contains(path == Path::Light ? "\npath\tchristian\n" : "\npath\tpagan\n"));
		const std::unique_ptr<GameState> back = load(text);
		REQUIRE_MESSAGE(back, error);
		CHECK(back->party.path == path);
	}
	CHECK(warnings.empty());
	std::string fixture;
	{
		std::ifstream in("tests/saves/v1.sav", std::ios::binary);
		fixture.assign(std::istreambuf_iterator<char>(in), {});
	}
	const std::unique_ptr<GameState> first = load(fixture);
	REQUIRE_MESSAGE(first, error);
	CHECK(first->party.path == Path::None);
}
