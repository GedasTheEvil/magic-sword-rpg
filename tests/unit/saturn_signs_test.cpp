// The link to Saturn opens (plan saturn-signs) on the shipped tables, maps and talk: the story turns (turns.tsv)
// reached by the quests that make them, for good, saved and found again in an older save; nothing of the signs before
// the basic fort, the taverns' missing, the burnt cart and the bands after it; the cube in the yard only once the fort
// has its guard and the mine's trade is known; the devil worshippers' rows and model.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/talk_options.h"
#include "../../src/rules/turns.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/region.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include "../../src/world/talk.h"
#include "../../src/world/tsv.h"
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr const char* REGIONS[] = {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk"};
constexpr const char* WORSHIPPERS[] = {"worshipper", "worshipper_archer", "worshipper_priest"};

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
	std::map<std::string, Region> regions;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables);
		REQUIRE(party);
		Shipped out{std::move(*tables), std::move(*party), {}, {}};
		out.talk = loadTalk(TALK_DIR, out.tables, TABLES_DIR, errors);
		for (const char* name : {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk", "vilkakalnis"}) {
			std::optional<Region> r = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), out.tables, errors);
			REQUIRE(r);
			out.regions.emplace(name, std::move(*r));
		}
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

void done(Party& p, const std::string& id) { p.quests[id] = {.given = true, .met = true, .done = true}; }

ItemCells cells(const ItemRow& /*item*/) { return {.w = 6, .h = 3}; }

// What of the region stands for the party: its decor and monsters of those ids.
struct Seen {
	long decor = 0, monsters = 0;
};
Seen staged(const char* region, const Party& p, std::string_view decor) {
	RegionText now = shipped().regions.at(region).text;
	stageRegion(now, shipped().tables, {}, {.day = 30, .done = [&p](const std::string& id) {
												return questDone(p, id);
											}});
	Seen seen;
	seen.decor = std::ranges::count(now.decor, decor, &PlacedDecor::id);
	for (const PlacedMonster& m : now.monsters)
		if (std::ranges::contains(WORSHIPPERS, std::string_view(m.id)))
			seen.monsters += m.count;
	return seen;
}

bool topicShown(const char* who, const char* topic, const Party& p) {
	const Talk& t = shipped().talk.at(who);
	const auto it = std::ranges::find(t.topics, std::string_view(topic), &Topic::id);
	REQUIRE(it != t.topics.end());
	return holds(it->needs, p);
}

// The fort with its dwelling, its cook won and its reward taken: the quest's own way, by its talk.
Party basicFort() {
	Party p = defaultParty(shipped().party);
	for (const char* q : {"answer_call", "dukes_errand", "fort_engineers", "fort_dwelling"})
		done(p, q);
	p.quests["fort_tavern"] = {.given = true, .met = true, .done = false};
	const QuestRow* tavern = shipped().party.quest("fort_tavern");
	REQUIRE(tavern != nullptr);
	talkQuest(shipped().tables, shipped().party, p, 0, *tavern, cells);
	REQUIRE(questDone(p, "fort_tavern"));
	return p;
}

} // namespace

TEST_CASE("saturn-signs: the turns, reached by the quests that make them, for good") {
	const PartyTables& t = shipped().party;
	REQUIRE(t.questOrTurn("basic_fort"));
	REQUIRE(t.questOrTurn("fort_cube"));
	CHECK(t.quest("basic_fort") == nullptr);
	Party p = defaultParty(t);
	done(p, "fort_dwelling");
	reachTurns(t, p);
	CHECK_FALSE(questDone(p, "basic_fort"));
	CHECK(questDone(basicFort(), "basic_fort")); // the tavern's reward reaches it
	p = basicFort();
	CHECK_FALSE(questDone(p, "fort_cube"));
	done(p, "fort_mine_trade");
	reachTurns(t, p);
	CHECK_FALSE(questDone(p, "fort_cube")); // no guard yet
	done(p, "fort_guardhouse");
	reachTurns(t, p);
	CHECK(questDone(p, "fort_cube"));
	CHECK(currentQuests(t, p).empty()); // never in the log
}

TEST_CASE(
	"saturn-signs: nothing before the basic fort; the taverns' talk, the burnt cart and a band in every region after"
) {
	Party before = defaultParty(shipped().party);
	for (const char* q : {"answer_call", "dukes_errand", "fort_dwelling"})
		done(before, q);
	const Party after = basicFort();
	for (const char* region : REGIONS) {
		CAPTURE(region);
		CHECK(staged(region, before, "cart_burnt").monsters == 0);
		CHECK(staged(region, after, "cart_burnt").monsters >= 2);
	}
	CHECK(staged("kernave", before, "cart_burnt").decor == 0);
	CHECK(staged("kernave", after, "cart_burnt").decor == 1);
	const std::pair<const char*, const char*> said[] = {
		{"lyubava", "missing"},
		{"lyubava", "singing"},
		{"aldona", "missing"},
		{"kunigunde", "missing"},
		{"ringaile", "singing"},
		{"rimgaile", "strangers"},
		{"fort_cook", "carters"}
	};
	for (const auto& [who, topic] : said) {
		CAPTURE(who);
		CHECK_FALSE(topicShown(who, topic, before));
		CHECK(topicShown(who, topic, after));
	}
	// The cube in the yard and the steward's word of it wait for the second turn.
	CHECK(staged("vilkakalnis", after, "cube_stone").decor == 0);
	CHECK_FALSE(topicShown("mantrimas", "black_cube", after));
	Party guarded = after;
	done(guarded, "fort_mine_trade");
	done(guarded, "fort_guardhouse");
	reachTurns(shipped().party, guarded);
	CHECK(staged("vilkakalnis", guarded, "cube_stone").decor == 1);
	CHECK(topicShown("mantrimas", "black_cube", guarded));
}

TEST_CASE("saturn-signs: a turn is saved; an older save past the basic fort reaches it as it loads") {
	const Shipped& s = shipped();
	std::vector<std::string> warnings;
	std::string error, old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const SaveTables tables{s.tables, s.party};
	SaveHead head;
	std::unique_ptr<GameState> g = readSave(old, tables, head, warnings, error);
	REQUIRE_MESSAGE(g, error);
	CHECK_FALSE(questDone(g->party, "basic_fort"));
	done(g->party, "fort_dwelling");
	done(g->party, "fort_tavern"); // as an older game wrote it: the quests, no turn
	const std::unique_ptr<GameState> back = readSave(writeSave(*g, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(questDone(back->party, "basic_fort"));
	warnings.clear();
	const std::unique_ptr<GameState> again = readSave(writeSave(*back, head), tables, head, warnings, error);
	REQUIRE_MESSAGE(again, error);
	CHECK(warnings.empty()); // the turn's line is known
	CHECK(questDone(again->party, "basic_fort"));
}

TEST_CASE("saturn-signs: turns.tsv's errors") {
	MapErrors errors("turns.tsv");
	const std::string header = "turn\tneeds\ttext\n";
	parseTurns(header + "a\tq\tx\na\tq\tx\nb\tb\tx\n", errors);
	REQUIRE(errors.all().size() == 2);
	CHECK(errors.all()[0].find("'a' again") != std::string::npos);
	CHECK(errors.all()[1].find("'b' needs itself") != std::string::npos);
	PartyTables t = shipped().party;
	MapErrors cross("turns.tsv");
	t.turns = parseTurns(header + "early\tlater\tx\nlater\tfort_tavern\tx\nfort_tavern\tfort_dwelling\tx\n", cross);
	REQUIRE(cross.all().empty());
	checkTurns(t, cross);
	REQUIRE(cross.all().size() == 2);
	CHECK(cross.all()[0].find("'later' is no quest of quests.tsv and no turn above") != std::string::npos);
	CHECK(cross.all()[1].find("'fort_tavern' is a quest of quests.tsv") != std::string::npos);
}

TEST_CASE(
	"saturn-signs: the devil worshippers, three tiers of one model; fanatics of no land; the priest's dark spell"
) {
	const Tables& t = shipped().tables;
	for (const char* id : WORSHIPPERS) {
		CAPTURE(id);
		const MonsterRow* row = t.monster(id);
		REQUIRE(row != nullptr);
		CHECK(row->family == "worshipper");
		CHECK(row->model == "worshipper");
		CHECK(row->nerve == Nerve::Reckless); // never flees
		CHECK(row->temper == Temper::Hostile);
		CHECK(row->resist[static_cast<size_t>(DamageType::Mind)] > 0);
	}
	const MonsterRow* archer = t.monster("worshipper_archer");
	const MonsterRow* priest = t.monster("worshipper_priest");
	CHECK(archer->shotType == DamageType::Physical);
	CHECK(archer->shot.count > 0);
	CHECK(priest->shotType == DamageType::Dark);
	CHECK(priest->shotName == "Dark moon");
	CHECK(t.monster("worshipper")->shot.count == 0);
}
