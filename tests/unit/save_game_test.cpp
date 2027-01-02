// Save games (plan save-load): the file's round trip (save, load, the same party and world), an older save lacking a
// tag loads with its default, a newer tag is skipped, a broken file is refused cleanly, the slots' list and names, the
// file written whole or not at all, the unsaved-progress rule. The shipped first-format save (tests/saves/v1.sav)
// keeps loading: AGENTS.md, Save games.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/model_info.h"
#include "../../src/rules/afflictions.h"
#include "../../src/rules/character.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/monster_row.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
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
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

SaveTables saveTables() { return {shipped().tables, shipped().party, MEDIA_DIR}; }

// A game with something in every part a save holds.
GameState playedGame() {
	const Shipped& s = shipped();
	Party party = defaultParty(s.party);
	std::vector<std::string> errors;
	giveStartingItems(s.tables, s.party, TABLES_DIR, MEDIA_DIR, party, errors);
	REQUIRE(errors.empty());
	NewGameStart start{.mapDir = "pagirys"};
	start.camera.body.x = 120.5f;
	start.camera.body.z = 88.25f;
	start.camera.body.feet = 3.125f;
	start.camera.yawDeg = 47.f;
	start.camera.pitchDeg = -10.f;
	GameState g = newGameState(s.party, std::move(party), start);
	g.time.passDays(2);
	g.played = 3723.5;
	g.selected = 2;
	g.party.gold = 1234;
	g.party.food = 5;
	g.party.quests["granary_rats"] = {.given = true, .met = true, .done = false};
	g.party.quests["four_proofs"] = {.given = true, .met = false, .done = false, .faction = "", .pieces = {"fire"}};
	g.party.bought["smith"]["dagger"] = 2;
	g.party.stockWeeks["smith"] = 3;
	g.party.buffs.push_back(
		{.spell = "torchlight",
		 .effect = SpellEffect::Light,
		 .school = Skill::Fire,
		 .amount = 8,
		 .until = g.time.minutes + 60.0}
	);
	Bounty bounty; // plan monthly-bounties
	bounty.month = 15005;
	bounty.monster = "wolf";
	bounty.step = BountyStep::Taken;
	bounty.x = 201.5f;
	bounty.z = 88.f;
	bounty.lastDay = 30;
	bounty.land = "Pagirys";
	bounty.place = "in the woods, some 250 paces to the north-east";
	g.party.bounties.regions["pagirys"] = bounty;
	bounty.step = BountyStep::Killed;
	g.party.bounties.regions["kernave"] = bounty;
	g.party.bounties.collected = 7;
	g.party.bounties.gold = 3450;
	g.party.bounties.rng.next();
	Character& c = g.party.members[1];
	c.experience = 4321;
	c.level = 3;
	c.skillPoints = 7;
	c.health = 5;
	setCondition(c, Condition::Weak, g.time.minutes - 30.0);
	c.doll[static_cast<size_t>(Slot::Ring) + 2] =
		{.id = "ring_gem", .enchantment = "of_might", .amount = 3, .identified = false};
	const auto free = c.inventory.freeCell({1, 2}); // a brewed potion's power (plan alchemy-base)
	REQUIRE(free);
	REQUIRE(c.inventory.place({.id = "potion_mana", .power = 7}, free->first, free->second, {1, 2}));
	c.awards.emplace_back("baltic");
	c.spells.emplace_back("torchlight");
	c.quickSpell = "torchlight";
	c.buffs.push_back(
		{.spell = "fire_resistance",
		 .effect = SpellEffect::Resist,
		 .school = Skill::Fire,
		 .rank = Rank::Expert,
		 .amount = 6,
		 .until = g.time.minutes + 90.0}
	);
	MapState& here = g.maps["pagirys"];
	here.firstVisit = 3;
	here.lastVisit = 11;
	here.provoked = true;
	here.kills["rat:2#0"] = {.x = 10.5f, .y = 1.f, .z = 20.f, .yawDeg = 90.f, .looted = true};
	here.picked.insert("chanterelle:1#0");
	here.fruit["butvile"] = {1250, 3, 101}; // plan map-items
	ExploredGrid grid;
	grid.area = {.x = 256.f, .z = 256.f, .metres = 512.f, .cells = 4};
	grid.seen = {0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
	here.explored = grid;
	g.maps["test-dungeon"].movers["gate:ceil"] = {.height = 2.5f, .phase = MoverPhase::AtTo, .waited = 1.25f};
	g.talkRng.next();
	g.talkRng.next();
	g.maps["pagirys"].plots = {
		{"a", {"smith", "vaidotas", 12, false}},
		{"b", {"tavern", "", 4, true}}
	}; // plan map-stages
	return g;
}

SaveHead headOf(const GameState& g) {
	SaveHead head;
	head.name = "Before the granary";
	head.map = g.mapDir;
	head.title = "Pagirys";
	head.savedAt = 1'766'250'000;
	head.played = g.played;
	head.minutes = g.time.minutes;
	for (size_t i = 0; i < head.portraits.size(); i++)
		head.portraits[i] = g.party.members[i].portrait;
	return head;
}

std::unique_ptr<GameState> load(const std::string& text, std::vector<std::string>& warnings, std::string& error) {
	SaveHead head;
	return readSave(text, saveTables(), head, warnings, error);
}

std::string without(std::string text, const std::string& tag) {
	for (size_t at = 0; (at = text.find("\n" + tag + "\t", at)) != std::string::npos;)
		text.erase(at + 1, text.find('\n', at + 1) - at);
	return text;
}

std::filesystem::path freshDir(const char* name) {
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / name;
	std::filesystem::remove_all(dir);
	std::filesystem::create_directories(dir);
	return dir;
}

} // namespace

TEST_CASE("save-load: a save loads back the same party and world, and writes the same file again") {
	const GameState g = playedGame();
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(writeSave(*back, head) == text); // every saved field read back as it was

	CHECK(head.name == "Before the granary");
	CHECK(back->mapDir == "pagirys");
	CHECK(back->cam.body.x == 120.5f);
	CHECK(back->cam.yawDeg == 47.f);
	CHECK(back->time.minutes == g.time.minutes);
	CHECK(back->played == 3723.5);
	CHECK(back->selected == 2);
	CHECK(back->party.gold == 1234);
	CHECK(back->party.quests.at("granary_rats").met);
	CHECK(back->party.quests.at("four_proofs").pieces == std::set<std::string>{"fire"});
	CHECK(back->party.bought.at("smith").at("dagger") == 2);
	CHECK(back->party.stockWeeks.at("smith") == 3);
	const Character& c = back->party.members[1];
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Weak)));
	CHECK(c.conditionSince[static_cast<size_t>(Condition::Weak)] == g.time.minutes - 30.0);
	CHECK(c.doll[static_cast<size_t>(Slot::Ring) + 2] == g.party.members[1].doll[static_cast<size_t>(Slot::Ring) + 2]);
	CHECK(std::ranges::any_of(c.inventory.items(), [](const PlacedItem& p) {
		return p.item == Item{.id = "potion_mana", .power = 7};
	}));
	for (size_t i = 0; i < g.party.members.size(); i++) {
		CHECK(back->party.members[i].inventory.items().size() == g.party.members[i].inventory.items().size());
		CHECK(
			back->party.members[i].skills[static_cast<size_t>(Skill::Sword)].level ==
			g.party.members[i].skills[static_cast<size_t>(Skill::Sword)].level
		);
	}
	const MapState& here = back->maps.at("pagirys");
	CHECK(here.kills.at("rat:2#0").looted);
	CHECK(here.picked.contains("chanterelle:1#0"));
	CHECK(here.fruit == g.maps.at("pagirys").fruit);
	REQUIRE(here.explored);
	CHECK(here.explored->seen == g.maps.at("pagirys").explored->seen);
	CHECK(back->maps.at("test-dungeon").movers.at("gate:ceil").phase == MoverPhase::AtTo);
	Rng talk = g.talkRng; // the same stream on
	CHECK(back->talkRng.next() == talk.next());
}

TEST_CASE(
	"monthly-bounties: a taken and a killed bounty, the sum and the draws to come are saved; an older save has none"
) {
	const GameState g = playedGame();
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	const BountyBook& book = back->party.bounties;
	REQUIRE(book.regions.size() == 2);
	const Bounty& b = book.regions.at("pagirys");
	CHECK(b.month == 15005);
	CHECK(b.monster == "wolf");
	CHECK(b.step == BountyStep::Taken);
	CHECK(b.x == 201.5f);
	CHECK(b.z == 88.f);
	CHECK(b.lastDay == 30);
	CHECK(b.land == "Pagirys");
	CHECK(b.place == "in the woods, some 250 paces to the north-east");
	CHECK(book.regions.at("kernave").step == BountyStep::Killed);
	CHECK(book.collected == 7);
	CHECK(book.gold == 3450);
	CHECK(book.rng.raw() == g.party.bounties.rng.raw());

	const std::unique_ptr<GameState> old = load(without(without(text, "bounty"), "bounties"), warnings, error);
	REQUIRE_MESSAGE(old, error);
	CHECK(warnings.empty());
	CHECK(old->party.bounties.regions.empty());
	CHECK(old->party.bounties.collected == 0);

	std::string gone = text; // a monster the tables no longer have: that bounty is dropped
	gone.replace(gone.find("\twolf\ttaken\t"), 5, "\tyeti");
	const std::unique_ptr<GameState> read = load(gone, warnings, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(warnings.size() == 1);
	CHECK(read->party.bounties.regions.size() == 1);
}

TEST_CASE("fall-damage: a save in the air falls only from where it was saved") {
	GameState g = playedGame();
	g.cam.body.grounded = false;
	g.cam.body.feet = 3.f;
	g.cam.body.fallTop = 40.f;
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(writeSave(g, headOf(g)), warnings, error);
	REQUIRE(back);
	CHECK_FALSE(back->cam.body.grounded);
	CHECK(back->cam.body.fallTop == back->cam.body.feet);
}

TEST_CASE("save-load: the head alone, and what is no save game") {
	const GameState g = playedGame();
	SaveHead head;
	REQUIRE(readSaveHead(writeSave(g, headOf(g)), head));
	CHECK(head.title == "Pagirys");
	CHECK(head.savedAt == 1'766'250'000);
	CHECK(head.portraits[3] == g.party.members[3].portrait);
	CHECK_FALSE(readSaveHead("", head));
	CHECK_FALSE(readSaveHead("[display]\nwidth=1280\n", head));
}

TEST_CASE("save-load: an older save lacking a tag loads with its default; a newer tag is skipped") {
	const GameState g = playedGame();
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> old = load(without(without(text, "food"), "talk-rng"), warnings, error);
	REQUIRE_MESSAGE(old, error);
	CHECK(old->party.food == START_FOOD);
	CHECK(old->talkRng.raw() == Rng{7}.raw());
	CHECK(warnings.empty());

	// A save before the shops restocked (plan quest-goods-sold-out): what it bought counts in the first week's stock.
	const std::unique_ptr<GameState> noWeeks = load(without(text, "stock-week"), warnings, error);
	REQUIRE_MESSAGE(noWeeks, error);
	CHECK(noWeeks->party.stockWeeks.empty());
	CHECK(noWeeks->party.bought.at("smith").at("dagger") == 2);
	CHECK(warnings.empty());

	// A save before the quests in pieces: none brought; a piece the quest does not have (plan promotion-quests).
	const std::unique_ptr<GameState> noPieces = load(without(text, "quest-piece"), warnings, error);
	REQUIRE_MESSAGE(noPieces, error);
	CHECK(noPieces->party.quests.at("four_proofs").given);
	CHECK(noPieces->party.quests.at("four_proofs").pieces.empty());
	CHECK(warnings.empty());
	std::string odd = text;
	odd.insert(odd.find("quest-piece\tfour_proofs"), "quest-piece\tfour_proofs\tcheese\n");
	const std::unique_ptr<GameState> oddOne = load(odd, warnings, error);
	REQUIRE_MESSAGE(oddOne, error);
	CHECK(oddOne->party.quests.at("four_proofs").pieces == std::set<std::string>{"fire"});
	CHECK(warnings.size() == 1);
	warnings.clear();

	std::string newer = text;
	newer.insert(newer.find("\ngold\t") + 1, "weather-memory\train\t3\n");
	newer.insert(newer.find("\nage\t") + 1, "reputation\t12\n");
	const std::unique_ptr<GameState> read = load(newer, warnings, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->party.gold == 1234);
	CHECK(warnings.size() == 2);
}

TEST_CASE("save-load: what the tables no longer have is dropped, not a failure") {
	const GameState g = playedGame();
	std::string text = writeSave(g, headOf(g));
	const size_t at = text.find("\naward\tbaltic\n");
	REQUIRE(at != std::string::npos);
	text.insert(
		at + 1,
		"award\tlost_award\nspell\tlost_spell\nitem\t13\t8\tlost_item\t\t0\t1\nskill\tjuggling\t3\tnormal\n"
	);
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.size() == 4);
	for (size_t i = 0; i < g.party.members.size(); i++)
		CHECK(back->party.members[i].awards == g.party.members[i].awards);
}

// Plan dungeon-crawl-cleanup: a save of the test region with the monsters that went from it, one of them carrying a
// weapon that is no more, and the same weapon in a pack.
TEST_CASE("dungeon-crawl-cleanup: the first save format loads with the kills of removed monsters and a removed item") {
	std::string text;
	REQUIRE(readWholeFile("tests/saves/v1-dungeons.sav", text));
	const auto put = [&text](const std::string& before, const std::string& lines) {
		const size_t at = text.find(before);
		REQUIRE(at != std::string::npos);
		text.insert(at + 1, lines);
	};
	put("\nitem\t0\t0\tdagger\t", "item\t8\t6\tkhopesh\t\t0\t1\n");
	put("\nmap-state\tpagirys\n",
		"map-state\ttest-region\nprovoked\t0\nkill\tmummy:1#0\t120\t1\t160\t0\t0\nkill-item\tmummy:1#0\t0\tkhopesh\n"
		"kill\tcrocodile:1#0\t311\t1\t263\t0\t1\nkill\trat:1#0\t150\t1\t245\t0\t0\nwasting\tushabti:1#0\t2\t9\n");
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.size() == 2); // the weapon in the pack, the one on the corpse
	CHECK(back->maps.at("test-region").kills.size() == 3);
	CHECK(back->maps.at("test-region").kills.at("mummy:1#0").item.empty());
	CHECK(back->maps.contains("bog-cave"));
}

TEST_CASE("save-load: a broken file is refused with its reason, nothing half loaded") {
	const GameState g = playedGame();
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	CHECK_FALSE(load("", warnings, error));
	CHECK_FALSE(load("hello\nworld\n", warnings, error));
	CHECK(error == "not a save game");
	CHECK_FALSE(load(text.substr(0, text.size() / 2), warnings, error)); // cut mid-line: a crash while writing
	CHECK_FALSE(load(text.substr(0, text.rfind("\nmap-state\t") + 1), warnings, error)); // cut at a line's end
	CHECK(error.find("cut short") != std::string::npos);
	std::string badNumber = text;
	badNumber.replace(badNumber.find("\ngold\t1234") + 6, 4, "lots");
	CHECK_FALSE(load(badNumber, warnings, error));
	CHECK(error.find("bad gold") != std::string::npos);
	std::string noMember = text;
	noMember.replace(noMember.find("\nmember\t3\n") + 8, 1, "2"); // member 3 twice, member 4 missing
	CHECK_FALSE(load(noMember, warnings, error));
	std::string noClass = text;
	const size_t cls = noClass.find("\nclass\t") + 7;
	noClass.replace(cls, noClass.find('\n', cls) - cls, "jester");
	CHECK_FALSE(load(noClass, warnings, error));
	CHECK(error.find("unknown class 'jester'") != std::string::npos);
	CHECK_FALSE(load(without(text, "map"), warnings, error));
}

// MSR_WRITE_SAVE_FIXTURE=tests/saves/vN.sav bin/unit -tc='*fixture*': a new format version's fixture (its loading
// test beside the one below; docs/development.md, Save games).
TEST_CASE("save-load: write the save fixture") {
	const char* path = std::getenv("MSR_WRITE_SAVE_FIXTURE");
	if (path == nullptr)
		return;
	const GameState g = playedGame();
	REQUIRE(writeFileSafely(path, writeSave(g, headOf(g))));
}

TEST_CASE("save-load: the first format's save keeps loading (AGENTS.md, Save games)") {
	std::string text;
	REQUIRE(readWholeFile("tests/saves/v1.sav", text));
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->mapDir == "pagirys");
	CHECK(back->party.gold == 1234);
	CHECK(back->party.members[1].quickSpell == "torchlight");
	CHECK(back->maps.at("pagirys").kills.size() == 1);
	// Plan alchemy-base: a potion of a save before the power field has its row's fixed power.
	bool potion = false;
	for (const Character& c : back->party.members)
		for (const PlacedItem& p : c.inventory.items())
			if (p.item.id == "potion_healing") {
				CHECK(p.item.power == 10);
				potion = true;
			}
	CHECK(potion);
}

TEST_CASE("repair-skill: a broken item saves and loads broken; a save before the field loads it whole") {
	GameState g = playedGame();
	Character& c = g.party.members[0];
	const int worn = static_cast<int>(Slot::MainHand); // a doll position by its slot
	c.doll[static_cast<size_t>(worn)] = Item{"sword"};
	c.doll[static_cast<size_t>(worn)].broken = true;
	REQUIRE_FALSE(c.inventory.items().empty());
	const PlacedItem first = c.inventory.items().front();
	c.inventory.at(first.x, first.y)->item.broken = true;
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const Character& b = back->party.members[0];
	CHECK(b.doll[static_cast<size_t>(worn)].broken);
	const PlacedItem* again = b.inventory.at(first.x, first.y);
	REQUIRE(again != nullptr);
	CHECK(again->item.broken);
	// The first format's fixture has no broken field: every item whole.
	std::string old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const std::unique_ptr<GameState> v1 = load(old, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	for (const Character& m : v1->party.members) {
		for (const Item& item : m.doll)
			CHECK_FALSE(item.broken);
		for (const PlacedItem& p : m.inventory.items())
			CHECK_FALSE(p.item.broken);
	}
}

TEST_CASE("weapon-oils: a weapon's coat saves and loads; a save before the fields loads it bare") {
	GameState g = playedGame();
	Character& c = g.party.members[0];
	const auto hand = static_cast<size_t>(Slot::MainHand);
	c.doll[hand] = Item{"sword"};
	c.doll[hand].coat = {DamageType::Poison, 4, 1234.5};
	const PlacedItem first = c.inventory.items().front();
	c.inventory.at(first.x, first.y)->item.coat = {DamageType::Fire, 2, 99.25};
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const Character& b = back->party.members[0];
	CHECK(b.doll[hand] == c.doll[hand]);
	CHECK(b.inventory.at(first.x, first.y)->item.coat == Coat{DamageType::Fire, 2, 99.25});
	CHECK_FALSE(back->party.members[1].inventory.items().front().item.coat.on());
	std::string old; // the first format's fixture has no coat fields
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const std::unique_ptr<GameState> v1 = load(old, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	for (const Character& m : v1->party.members)
		CHECK(std::ranges::none_of(m.doll, [](const Item& item) { return item.coat.on(); }));
}

TEST_CASE(
	"alchemy-elements: a potion's buff, a draining coat and a monster's drain save and load; an old save has none"
) {
	GameState g = playedGame();
	Character& c = g.party.members[0];
	c.buffs = potionBuffs(*shipped().tables.item("potion_resist_air"), 8, 1000.0);
	const auto hand = static_cast<size_t>(Slot::MainHand);
	c.doll[hand] = Item{"sword"};
	c.doll[hand].coat = {DamageType::Poison, 2, 1234.5, true};
	g.maps["pagirys"].wasting["rat:1#3"] = {.amount = 2, .seconds = 13.5f};
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::string text = writeSave(g, headOf(g));
	const std::unique_ptr<GameState> back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const Character& b = back->party.members[0];
	REQUIRE(b.buffs.size() == 1);
	CHECK(b.buffs[0].spell == "potion_resist_air");
	CHECK(b.buffs[0].effect == SpellEffect::Resist);
	CHECK(b.buffs[0].school == Skill::Air);
	CHECK(b.buffs[0].amount == 9);
	CHECK(b.buffs[0].until == doctest::Approx(1240.0));
	CHECK(b.doll[hand] == c.doll[hand]);
	const std::map<std::string, Wasting>& wasting = back->maps["pagirys"].wasting;
	REQUIRE(wasting.contains("rat:1#3"));
	CHECK(wasting.at("rat:1#3").amount == 2);
	CHECK(wasting.at("rat:1#3").seconds == doctest::Approx(13.5f));

	// A coat of before this plan, without the drain's field: it stays a damaging one.
	std::string older = text;
	const std::string with = "poison\t2\t1234.5\t1";
	REQUIRE(older.find(with) != std::string::npos);
	older.replace(older.find(with), with.size(), "poison\t2\t1234.5");
	const std::unique_ptr<GameState> before = readSave(older, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(before, error);
	CHECK(before->party.members[0].doll[hand].coat == Coat{DamageType::Poison, 2, 1234.5});
	std::string v1;
	REQUIRE(readWholeFile("tests/saves/v1.sav", v1));
	const std::unique_ptr<GameState> old = load(v1, warnings, error);
	REQUIRE_MESSAGE(old, error);
	for (const auto& [name, state] : old->maps)
		CHECK(state.wasting.empty());
}

TEST_CASE(
	"alchemy-master: a hardened item and a potion of two resistances save and load; an old item is not hardened"
) {
	GameState g = playedGame();
	Character& c = g.party.members[0];
	const auto hand = static_cast<size_t>(Slot::MainHand);
	c.doll[hand] = Item{"sword"};
	c.doll[hand].hardened = true;
	const PlacedItem first = c.inventory.items().front();
	c.inventory.at(first.x, first.y)->item.hardened = true;
	c.buffs = potionBuffs(*shipped().tables.item("potion_resist_fire_water"), 8, 1000.0);
	c.buffs.append_range(potionBuffs(*shipped().tables.item("potion_damage"), 8, 1000.0));
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const Character& b = back->party.members[0];
	CHECK(b.doll[hand] == c.doll[hand]);
	CHECK(b.inventory.at(first.x, first.y)->item.hardened);
	REQUIRE(b.buffs.size() == 3);
	CHECK(b.buffs[0].school == Skill::Fire);
	CHECK(b.buffs[1].school == Skill::Water);
	CHECK(b.buffs[2].effect == SpellEffect::Damage);
	std::string old; // the first format's fixture has no such field
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const std::unique_ptr<GameState> v1 = load(old, warnings, error);
	REQUIRE_MESSAGE(v1, error);
	for (const Character& m : v1->party.members)
		for (const PlacedItem& p : m.inventory.items())
			CHECK_FALSE(p.item.hardened);
}

TEST_CASE("monster-loot: a corpse's item saves and loads; a save before it has none, an unknown one is dropped") {
	GameState g = playedGame();
	std::map<std::string, DeadMonster>& kills = g.maps["pagirys"].kills;
	kills["rat:1#0"] = {1.f, 2.f, 3.f, 4.f, false, "ring_gem+of_might=3", false};
	kills["rat:1#1"] = {1.f, 2.f, 3.f, 4.f, false, "", true};
	kills["rat:1#2"] = {1.f, 2.f, 3.f, 4.f, false, "sword", true};
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::string text = writeSave(g, headOf(g));
	const std::unique_ptr<GameState> back = readSave(text, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const std::map<std::string, DeadMonster>& read = back->maps["pagirys"].kills;
	CHECK(read.at("rat:1#0").item == "ring_gem+of_might=3");
	CHECK_FALSE(read.at("rat:1#0").emptied);
	CHECK(read.at("rat:1#1").item.empty());
	CHECK(read.at("rat:1#1").emptied);
	CHECK(read.at("rat:1#2").item == "sword");
	CHECK(read.at("rat:1#2").emptied);

	std::string gone = text;
	gone.replace(gone.find("ring_gem+of_might=3"), 8, "ring_old");
	const std::unique_ptr<GameState> dropped = readSave(gone, saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(dropped, error);
	CHECK(warnings.size() == 1);
	CHECK(dropped->maps["pagirys"].kills.at("rat:1#0").item.empty());

	std::string v1;
	REQUIRE(readWholeFile("tests/saves/v1.sav", v1));
	const std::unique_ptr<GameState> old = load(v1, warnings, error);
	REQUIRE_MESSAGE(old, error);
	for (const auto& [name, state] : old->maps)
		for (const auto& [key, dead] : state.kills)
			CHECK(dead.item.empty());
}

TEST_CASE("save-load: the slots, newest first for Load, in order for Save; a broken one can't load") {
	const std::filesystem::path dir = freshDir("msr-save-slots-test");
	const GameState g = playedGame();
	SaveHead head = headOf(g);
	for (const auto& [slot, at] : std::to_array<std::pair<int, int>>({{0, 100}, {4, 300}, {QUICK_SLOT, 200}})) {
		head.savedAt = at;
		REQUIRE(writeFileSafely(slotFile(dir.string(), slot), writeSave(g, head)));
	}
	std::ofstream(slotFile(dir.string(), 7)) << "garbage\n";
	const std::vector<SlotInfo> load = listSlots(dir.string(), false);
	REQUIRE(load.size() == 4);
	CHECK(load[0].slot == 4);
	CHECK(load[1].slot == QUICK_SLOT);
	CHECK(load[2].slot == 0);
	CHECK(load[3].broken);
	CHECK(slotName(load[3]) == "Can't load");
	const std::vector<SlotInfo> save = listSlots(dir.string(), true);
	REQUIRE(save.size() == SAVE_SLOTS);
	CHECK(save[0].used);
	CHECK_FALSE(save[1].used);
	CHECK(slotName(save[1]) == "Empty");
	CHECK(slotName(save[4]) == "Before the granary");
	CHECK(slotPlace(head) == "Pagirys, day 3 09:00");
	CHECK(slotTimes(head).starts_with("played 1:02, saved "));
	CHECK(slotFile("/s", 0) == "/s/slot1.sav");
	CHECK(slotPicture("/s", QUICK_SLOT) == "/s/quicksave.png");
	CHECK_FALSE(std::filesystem::exists(slotFile(dir.string(), 0) + ".tmp"));
	CHECK(savesPath("/x", "/home/a") == "/x/magic-sword-rpg/saves");
	CHECK(savesPath("", "/home/a") == "/home/a/.local/share/magic-sword-rpg/saves");
	CHECK(savesPath(nullptr, nullptr).empty());
	CHECK(defaultSaveName("Pagirys", 0).starts_with("Pagirys 19"));
}

TEST_CASE("save-load: a file is written whole or not at all") {
	const std::filesystem::path dir = freshDir("msr-save-safe-test");
	const std::string path = (dir / "a" / "slot1.sav").string(); // its folder made
	REQUIRE(writeFileSafely(path, "first"));
	std::filesystem::create_directory(path + ".tmp"); // the temp file can't be written
	CHECK_FALSE(writeFileSafely(path, "second"));
	std::string text;
	REQUIRE(readWholeFile(path, text));
	CHECK(text == "first");
}

TEST_CASE("save-load: unsaved progress only after some play since the last save or load") {
	CHECK_FALSE(unsavedProgress(0.0, 0.0));
	CHECK_FALSE(unsavedProgress(102.0, 100.0));
	CHECK(unsavedProgress(104.0, 100.0));
}

TEST_CASE("monster-spells: an old save of a paralysed character wears off; its visited map takes the new monsters") {
	std::string old;
	REQUIRE(readWholeFile("tests/saves/v1.sav", old));
	const std::string weak = "condition\tweak\t3390\n";
	const size_t at = old.find(weak);
	REQUIRE(at != std::string::npos);
	old.insert(at + weak.size(), "condition\tparalysed\t3390\n");
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> g = load(old, warnings, error);
	REQUIRE_MESSAGE(g, error);
	CHECK(warnings.empty());
	const auto paralysed = [&] {
		return std::ranges::count_if(g->party.members, [](const Character& c) {
			return c.conditions.test(static_cast<size_t>(Condition::Paralysed));
		});
	};
	CHECK(paralysed() == 1);
	drainParty(shipped().party, *g); // the first update only sets the clock's mark
	g->time.minutes = std::max(g->time.minutes, 3390.0 + 120.0);
	drainParty(shipped().party, *g);
	CHECK(paralysed() == 0);

	std::vector<std::string> errors;
	const std::optional<Region> pagirys = loadRegion("content/maps/regions/pagirys", shipped().tables, errors);
	REQUIRE(pagirys);
	const ModelInfo info;
	FightState fight{1};
	fight.enter(
		MonsterGround(*pagirys),
		shipped().tables,
		{},
		g->maps.at("pagirys"),
		[&](const MonsterRow&, std::vector<std::string>&) { return &info; },
		errors
	);
	CHECK(errors.empty());
	int bushes = 0;
	for (const Monster& m : fight.monsters()) {
		if (m.row->id == "plant") {
			bushes++;
			CHECK(m.alive());
		}
		if (!m.alive())
			CHECK(m.key == "rat:2#0"); // the save's one kill, still the same rat
	}
	CHECK(bushes == 2);
	CHECK(fight.corpses() <= 1);
}

TEST_CASE("magic-expert-effects: its buffs and a spell's coat save and load, the mending goes on where it was") {
	GameState g = playedGame();
	g.time.minutes = 1005.0;
	Character& c = g.party.members[0];
	c.healthMax = 100;
	c.health = 10;
	c.buffs = {
		{"slow_mending", SpellEffect::Regen, Skill::Body, Rank::Expert, 2, 1300.0},
		{"quickening", SpellEffect::Haste, Skill::Fire, Rank::Expert, 10, 1010.0},
		{"held_soul", SpellEffect::HoldSoul, Skill::Spirit, Rank::Expert, 0, 1300.0},
	};
	c.doll[static_cast<size_t>(Slot::MainHand)] = Item{"sword"};
	c.doll[static_cast<size_t>(Slot::MainHand)].coat = {DamageType::Fire, 3, 1300.0};
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	Character& b = back->party.members[0];
	REQUIRE(b.buffs.size() == 3);
	CHECK(b.buffs[0].effect == SpellEffect::Regen);
	CHECK(b.buffs[1].effect == SpellEffect::Haste);
	CHECK(b.buffs[2].effect == SpellEffect::HoldSoul);
	CHECK(b.doll[static_cast<size_t>(Slot::MainHand)].coat == Coat{DamageType::Fire, 3, 1300.0});
	regenerate(back->party, back->time.minutes, 1030.0); // 1010, 1020, 1030
	CHECK(b.health == 16);
	CHECK_FALSE(tireHasted(back->party, 1010.0).empty());
}

TEST_CASE("alchemy-grey: a slow healing and a deep well save and load, and go on where they were") {
	GameState g = playedGame();
	g.time.minutes = 1005.0;
	Character& c = g.party.members[0];
	c.healthMax = c.manaMax = 100;
	c.health = 10;
	c.mana = 0;
	c.buffs = potionBuffs(*shipped().tables.item("potion_health_regen"), 20, 1000.0);
	c.buffs.append_range(potionBuffs(*shipped().tables.item("potion_mana_regen"), 10, 1000.0));
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	const Character& b = back->party.members[0];
	REQUIRE(b.buffs.size() == 2);
	CHECK(b.buffs[0].effect == SpellEffect::Regen);
	CHECK(b.buffs[1].effect == SpellEffect::RegenMana);
	regenerate(back->party, back->time.minutes, 1500.0);
	CHECK(b.health == 10 + 20 * 3);
	CHECK(b.mana == 10 * 2);
}

TEST_CASE("magic-master: Unseen and Burning Cloak on the party save and load") {
	GameState g = playedGame();
	g.time.minutes = 1005.0;
	g.party.buffs = {
		{"unseen", SpellEffect::Unseen, Skill::Air, Rank::Master, 0, 1075.0},
		{"burning_cloak", SpellEffect::Cloak, Skill::Fire, Rank::Master, 11, 1026.0},
	};
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	REQUIRE(back->party.buffs.size() == 2);
	CHECK(back->party.buffs[0].effect == SpellEffect::Unseen);
	CHECK(back->party.buffs[1].effect == SpellEffect::Cloak);
	CHECK(back->party.buffs[1].amount == 11);
	CHECK(back->party.buffs[1].until == 1026.0);
}

TEST_CASE("magic-master-self: a ward half used and the minute of a death save and load") {
	GameState g = playedGame();
	g.time.minutes = 1005.0;
	Character& c = g.party.members[1];
	c.buffs = {{"ward_of_flesh", SpellEffect::Ward, Skill::Body, Rank::Master, 3, 1405.0}};
	loseHealth(g.party.members[0], 1000);
	stampDeaths(g.party, 1003.0);
	std::vector<std::string> warnings;
	std::string error;
	SaveHead head;
	const std::unique_ptr<GameState> back = readSave(writeSave(g, headOf(g)), saveTables(), head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	REQUIRE(back->party.members[1].buffs.size() == 1);
	CHECK(back->party.members[1].buffs[0].effect == SpellEffect::Ward);
	CHECK(back->party.members[1].buffs[0].amount == 3);
	CHECK(back->party.members[0].conditionSince[static_cast<size_t>(Condition::Dead)] == 1003.0);
}

TEST_CASE("water-walk: the shore kept saves and loads; an older save has none") {
	GameState g = playedGame();
	g.shore = GameState::Shore{"belozersk", 100.25f, 210.5f};
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	REQUIRE(back->shore);
	CHECK(back->shore->map == "belozersk");
	CHECK(back->shore->x == 100.25f);
	CHECK(back->shore->z == 210.5f);
	const std::unique_ptr<GameState> old = load(without(text, "shore"), warnings, error);
	REQUIRE_MESSAGE(old, error);
	CHECK_FALSE(old->shore);
	CHECK(warnings.empty());
}

TEST_CASE("region-monster-reset: a map's visits save and load, a load brings nothing back; an older save starts anew") {
	GameState g = playedGame();
	g.time.minutes = (3 + RESET_DAYS - 1) * static_cast<double>(MINUTES_PER_DAY); // the day the period ends
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	MapState& here = back->maps.at("pagirys");
	CHECK(here.firstVisit == 3);
	CHECK(here.lastVisit == 11);
	CHECK(here.kills.contains("rat:2#0")); // no arrival yet
	CHECK(resetDue(here.firstVisit, here.lastVisit, back->time.day())); // the next one is due

	const std::unique_ptr<GameState> old = load(without(text, "visits"), warnings, error);
	REQUIRE_MESSAGE(old, error);
	CHECK(warnings.empty());
	MapState& before = old->maps.at("pagirys");
	CHECK(before.firstVisit == 0);
	RegionText region;
	region.monsters = {{.id = "rat"}, {.id = "rat"}};
	arrive(before, &region, 5000); // its first visit from now on: nothing comes back at once
	CHECK(before.kills.contains("rat:2#0"));
	CHECK(before.firstVisit == 5000);
	arrive(before, &region, 5000 + RESET_DAYS);
	CHECK_FALSE(before.kills.contains("rat:2#0"));
}

TEST_CASE(
	"map-stages: a plot's building saves and loads on its way; an older save has ruins, an unknown one is a ruin"
) {
	const GameState g = playedGame();
	const std::string text = writeSave(g, headOf(g));
	std::vector<std::string> warnings;
	std::string error;
	std::unique_ptr<GameState> back = load(text, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->maps.at("pagirys").plots == g.maps.at("pagirys").plots);
	CHECK(plotState(back->maps.at("pagirys").plots.at("a"), 11) == PlotState::Scaffold);
	CHECK(plotState(back->maps.at("pagirys").plots.at("a"), 12) == PlotState::Built);
	back = load(without(text, "plot"), warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(back->maps.at("pagirys").plots.empty());
	std::string gone = text;
	gone.replace(gone.find("plot\ta\tsmith") + 7, 5, "kiosk");
	back = load(gone, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.size() == 1);
	CHECK(back->maps.at("pagirys").plots.size() == 1);
	// The first format's save, and the one written with this plan: tests/saves/.
	for (const auto& [path, plots] : {std::pair{"tests/saves/v1.sav", 0U}, std::pair{"tests/saves/v1-plots.sav", 2U}}) {
		CAPTURE(path);
		std::string file;
		REQUIRE(readWholeFile(path, file));
		back = load(file, warnings, error);
		REQUIRE_MESSAGE(back, error);
		CHECK(back->maps.at("pagirys").plots.size() == plots);
	}
}
