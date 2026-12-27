// Bow and crossbow, two skills (plan crossbow-skill): each weapon reads its own, the Hunter's path favours one, the
// classes' ranks and picks, no slings left; a save from before with a sling and its skill. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <memory>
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
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

const Tables& T() { return shipped().tables; }
const PartyTables& P() { return shipped().party; }

void know(Character& c, Skill s, int level) { c.skills[static_cast<size_t>(s)] = {level, Rank::Normal}; }

// The attack the skill gives with `weapon` worn in the ranged slot.
int shotSkill(Character& c, const char* weapon) {
	c.doll[static_cast<size_t>(Slot::Ranged)] = foundItem(T(), weapon);
	const Attack a = rangedAttack(T(), P(), c);
	REQUIRE(a.possible);
	return a.skill;
}

} // namespace

TEST_CASE("crossbow-skill: a crossbow reads crossbow and not bow, a bow the other way round") {
	Character c = defaultParty(P()).members[0];
	know(c, Skill::Bow, 3);
	know(c, Skill::Crossbow, 7);
	CHECK(shotSkill(c, "bow") == 3);
	CHECK(shotSkill(c, "composite_bow") == 3);
	CHECK(shotSkill(c, "crossbow") == 7);
	CHECK(shotSkill(c, "steel_crossbow") == 7);
	const auto mean = [](const Dice& d) {
		return static_cast<float>(d.count * (d.sides + 1)) / 2.f + static_cast<float>(d.bonus);
	};
	const ItemRow &bow = *T().item("bow"), &crossbow = *T().item("crossbow");
	CHECK(mean(crossbow.damage) > mean(bow.damage)); // harder...
	CHECK(crossbow.recovery > bow.recovery); // ...and slower
}

TEST_CASE("crossbow-skill: the Warden of the Order's crossbow +5, the Girinis' bow +5") {
	Character c = defaultParty(P()).members[0];
	know(c, Skill::Bow, 4);
	know(c, Skill::Crossbow, 4);
	changeClass(P(), c, *P().classRow("hunter_light"));
	CHECK(c.skill(Skill::Crossbow).level == 9);
	CHECK(c.skill(Skill::Bow).level == 4);
	changeClass(P(), c, *P().classRow("hunter_dark"));
	CHECK(c.skill(Skill::Crossbow).level == 4);
	CHECK(c.skill(Skill::Bow).level == 9);
}

TEST_CASE("crossbow-skill: each class's ranks, and who picks one at the creation") {
	struct Row {
		const char* id;
		Rank bow, crossbow;
	};
	using enum Rank;
	for (const Row& r : std::vector<Row>{
			 {"hunter", Expert, Expert},
			 {"hunter_tracker", Master, Master},
			 {"hunter_light", Grandmaster, Grandmaster},
			 {"hunter_dark", Grandmaster, Grandmaster},
			 {"fighter", Normal, Normal},
			 {"fighter_champion", Expert, Expert},
			 {"fighter_light", Master, Master},
			 {"fighter_dark", Master, Master},
			 {"missionary", Normal, Normal},
			 {"missionary_cleric", Normal, Expert},
			 {"missionary_light", Normal, Expert},
			 {"missionary_dark", Normal, Expert},
			 {"sorcerer", Normal, Normal},
			 {"sorcerer_elementalist", Normal, Normal},
			 {"sorcerer_light", Expert, Normal},
			 {"herbalist_alchemist", Normal, Normal},
			 {"herbalist_dark", Expert, Normal},
		 }) {
		CAPTURE(r.id);
		const ClassRow& row = *P().classRow(r.id);
		CHECK(row.maxRank[static_cast<size_t>(Skill::Bow)] == r.bow);
		CHECK(row.maxRank[static_cast<size_t>(Skill::Crossbow)] == r.crossbow);
	}
	const auto picks = [](const char* id, Skill s) { return std::ranges::contains(P().classRow(id)->pickSkills, s); };
	CHECK(picks("hunter", Skill::Crossbow));
	CHECK(picks("fighter", Skill::Bow));
	CHECK(picks("fighter", Skill::Crossbow));
	for (const char* id : {"missionary", "sorcerer", "herbalist"})
		CHECK((!picks(id, Skill::Bow) && !picks(id, Skill::Crossbow)));
}

TEST_CASE("crossbow-skill: no shop of the Baltic lands sells a crossbow; nothing is a sling any more") {
	CHECK(T().item("sling") == nullptr);
	for (const ShopRow& shop : P().shops) {
		if (shop.keeper == "reinhold") // the Order town's armourer (plan order-shops)
			continue;
		for (const auto& [id, n] : shop.stock) {
			CAPTURE(shop.id);
			CHECK(T().item(id)->skill != Skill::Crossbow);
		}
	}
}

TEST_CASE("crossbow-skill: an old save's sling is dropped, in the grid and worn, its skill's points given back") {
	Party party = defaultParty(P());
	Character& c = party.members[0];
	c.skillPoints = 2;
	NewGameStart start{.mapDir = "pagirys"};
	const GameState g = newGameState(P(), std::move(party), start);
	SaveHead head;
	head.map = g.mapDir;
	std::string text = writeSave(g, head);
	const size_t at = text.find("\nskill-points\t2\n");
	REQUIRE(at != std::string::npos);
	// Level 4: 2 + 3 + 4 points spent.
	text.insert(at + 16, "skill\tsling\t4\tnormal\nitem\t13\t8\tsling\t\t0\t1\nworn\tranged\tsling\t\t0\t1\n");
	std::vector<std::string> warnings;
	std::string error;
	const std::unique_ptr<GameState> old = readSave(text, {T(), P(), MEDIA_DIR}, head, warnings, error);
	REQUIRE_MESSAGE(old, error);
	const Character& back = old->party.members[0];
	CHECK(back.skillPoints == 11);
	CHECK(back.baseSkill(Skill::Crossbow).level == 0);
	CHECK(back.doll[static_cast<size_t>(Slot::Ranged)].id.empty());
	CHECK(std::ranges::none_of(back.inventory.items(), [](const PlacedItem& i) { return i.item.id == "sling"; }));
}
