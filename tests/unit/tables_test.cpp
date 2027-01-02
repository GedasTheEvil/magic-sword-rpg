// The data tables (plan data-tables): monsters and their families, decor, the item kinds in one id space, the
// enchantments, the shipped tables and the files they name, and region.map's ids against them.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/body.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/people_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/item_row.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/collision_box.h"
#include "../../src/rules/shop_row.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>

namespace {

bool anyHas(const std::vector<std::string>& list, const std::string& part) {
	for (const std::string& s : list)
		if (s.find(part) != std::string::npos)
			return true;
	return false;
}

const std::string MONSTER_HEAD = "id\tname\tfamily\ttier\tmodel\ttexture\tsize\tclips\thp\tdamage\tresist_fire\n";

std::vector<std::string> monsterErrors(const std::string& rows) {
	MapErrors errors("m.tsv");
	parseMonsters(MONSTER_HEAD + rows, errors);
	return errors.all();
}

std::vector<std::string> itemErrors(const std::string& text, ItemKind kind) {
	MapErrors errors("i.tsv");
	parseItems(text, kind, errors);
	return errors.all();
}

} // namespace

TEST_CASE("monsters: a row's cells, the texture defaulting to the model's") {
	MapErrors errors("m.tsv");
	const std::vector<MonsterRow> rows = parseMonsters(
		MONSTER_HEAD + "rat\tRat\trat\t1\trat\t\t1.2\t\t6\t1d3\t\n"
					   "rat_giant\tGiant rat\trat\t2\trat\trat_giant\t1.8\tcoiled\t16\t1d6\t100\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].texture == "rat");
	CHECK(rows[0].clips == ClipSet::Monster);
	CHECK(rows[0].line == 2);
	CHECK(rows[1].texture == "rat_giant");
	CHECK(rows[1].size == 1.8f);
	CHECK(rows[1].clips == ClipSet::Coiled);
	CHECK(rows[1].damage == Dice{1, 6, 0});
	CHECK(rows[1].resist[std::to_underlying(DamageType::Fire)] == IMMUNE);
	CHECK(rows[0].resist[std::to_underlying(DamageType::Fire)] == 0);
}

TEST_CASE("kill-experience-minimum: a monster row with xp below 1 is an error") {
	MapErrors errors("m.tsv");
	parseMonsters(
		"id\tname\tfamily\ttier\tmodel\ttexture\tsize\tclips\thp\tdamage\tresist_fire\txp\n"
		"rat\tRat\trat\t1\trat\t\t1.2\t\t6\t1d3\t\t0\n",
		errors
	);
	CHECK(anyHas(errors.all(), "xp: '0' is not 1 to"));
}

TEST_CASE("monsters: families of three, the base tier named as the family") {
	CHECK(anyHas(
		monsterErrors("rat_big\tRat\trat\t1\trat\t\t1\t\t1\t1\t\n"),
		"m.tsv:2: id: 'rat_big' is tier 1 of family 'rat'"
	));
	CHECK(anyHas(
		monsterErrors("rat\tRat\trat\t1\trat\t\t1\t\t1\t1\t\nbig_rat\tR\trat\t2\trat\t\t1\t\t1\t1\t\n"),
		"m.tsv:3: id: 'big_rat' does not start with its family 'rat_'"
	));
	CHECK(anyHas(
		monsterErrors(
			"rat\tRat\trat\t1\trat\t\t1\t\t1\t1\t\nrat_a\tR\trat\t2\trat\t\t1\t\t1\t1\t\nrat_"
			"b\tR\trat\t2\trat\t\t1\t\t1\t1\t\n"
		),
		"m.tsv:4: tier: family 'rat' has tier 2 on line 3"
	));
	CHECK(
		anyHas(monsterErrors("bat_giant\tB\tbat\t2\tbat\t\t1\t\t1\t1\t\n"), "m.tsv:2: family: 'bat' has no tier 1 row")
	);
	CHECK(anyHas(monsterErrors("rat\tRat\trat\t4\trat\t\t1\t\t1\t1\t\n"), "tier: '4' is not 1 to 3"));
	CHECK(anyHas(
		monsterErrors("rat\tRat\trat\t1\trat\t\t1\tdancing\t1\t1\t\n"),
		"clips: 'dancing' is not one of monster,"
	));
	CHECK(anyHas(monsterErrors("rat\tRat\trat\t1\trat\t\t1\t\t1\t1d4-3\t\n"), "damage: can be below 0"));
	CHECK(anyHas(monsterErrors("rat\tRat\trat\t1\trat\t\t1\t\t1\t1\t101\n"), "resist_fire: '101' is not -100 to 100"));
	CHECK(anyHas(
		monsterErrors("rat\tRat\trat\t1\trat\t\t1\t\t1\t1\t\nrat\tRat\trat\t1\trat\t\t1\t\t1\t1\t\n"),
		"m.tsv:3: id: 'rat' again (first on line 2)"
	));
}

TEST_CASE("items: weapons, their slots and skills") {
	MapErrors errors("melee.tsv");
	const std::vector<ItemRow> rows = parseItems(
		"id\tname\tmodel\tvalue\tskill\tdamage\ttwo_handed\tdoll_offset\n"
		"sword\tSword\tsword\t100\tsword\t3d3\t\t\n"
		"spear\tSpear\t\t30\tspear\t1d10\tyes\t2 -3\n",
		ItemKind::Melee,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].picture == "sword"); // the id
	CHECK(rows[0].texture == "sword"); // the model's
	CHECK(rows[0].covers == std::vector<Slot>{Slot::MainHand});
	CHECK(rows[1].model.empty());
	CHECK(rows[1].twoHanded);
	CHECK(rows[1].covers == std::vector<Slot>{Slot::MainHand, Slot::OffHand});
	CHECK(rows[1].dollX == 2);
	CHECK(rows[1].dollY == -3);

	const std::string head = "id\tname\tskill\tdamage\n";
	CHECK(anyHas(itemErrors(head + "b\tB\tbow\t1d6\n", ItemKind::Melee), "skill: 'bow' is not one of sword, dagger,"));
	CHECK(
		anyHas(itemErrors(head + "b\tB\tsword\t1d6\n", ItemKind::Ranged), "skill: 'sword' is not one of bow, crossbow")
	);
	CHECK(itemErrors(head + "b\tB\tbow\t1d6\n", ItemKind::Ranged).empty());
	CHECK(anyHas(itemErrors("id\tname\ttexture\nb\tB\tx\n", ItemKind::Misc), "texture: without a model"));
	CHECK(anyHas(itemErrors("id\tname\tskill\nb\tB\tsword\n", ItemKind::Melee), "no column 'damage'"));
	CHECK(anyHas(itemErrors("id\tname\tdamage\nb\tB\t1d4\n", ItemKind::Misc), "unknown column 'damage'"));
}

TEST_CASE("items: armour covers its slots, a shield goes in the off hand") {
	MapErrors errors("armour.tsv");
	const std::string head = "id\tname\tslot\tcovers\tskill\tarmour\n";
	const std::vector<ItemRow> rows = parseItems(
		head + "mail\tMail\tbody\tbody feet\tmedium_armour\t20\nbuckler\tBuckler\toff_hand\t\tshield\t4\n",
		ItemKind::Armour,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].covers == std::vector<Slot>{Slot::Body, Slot::Feet});
	CHECK(rows[0].armour == 20);
	CHECK(rows[1].slot == Slot::OffHand);
	CHECK(rows[1].covers == std::vector<Slot>{Slot::OffHand});

	const auto errorsOf = [&head](const std::string& row) { return itemErrors(head + row + "\n", ItemKind::Armour); };
	CHECK(anyHas(errorsOf("a\tA\tbody\tfeet\tlight_armour\t1"), "covers: does not list the slot 'body'"));
	CHECK(anyHas(errorsOf("a\tA\tbody\tbody ring\tlight_armour\t1"), "covers: armour does not cover 'ring'"));
	CHECK(anyHas(errorsOf("a\tA\tbody\tbody feet feet\tlight_armour\t1"), "covers: 'feet' twice"));
	CHECK(anyHas(errorsOf("a\tA\tbody\tbody tail\tlight_armour\t1"), "covers: 'tail' is not a slot"));
	CHECK(anyHas(errorsOf("a\tA\tring\t\tlight_armour\t1"), "slot: 'ring' is not one of head, body,"));
	CHECK(anyHas(errorsOf("a\tA\toff_hand\t\tlight_armour\t1"), "a shield goes in the off hand, and only a shield"));
	CHECK(anyHas(errorsOf("a\tA\tbody\t\tshield\t1"), "a shield goes in the off hand, and only a shield"));
	CHECK(
		anyHas(itemErrors("id\tname\tslot\nr\tR\thead\n", ItemKind::Jewellery), "slot: 'head' is not one of neck, ring")
	);
}

TEST_CASE("items: an optional skill rank, normal by default (plan item-skill-ranks)") {
	MapErrors errors("armour.tsv");
	const std::string head = "id\tname\tslot\tskill\trank\n";
	const std::vector<ItemRow> rows = parseItems(
		head + "a\tA\tbody\theavy_armour\t\nb\tB\tbody\theavy_armour\texpert\n",
		ItemKind::Armour,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].rank == Rank::Normal);
	CHECK(rows[1].rank == Rank::Expert);
	CHECK(
		anyHas(itemErrors(head + "a\tA\tbody\theavy_armour\tguru\n", ItemKind::Armour), "rank: 'guru' is not one of")
	);
	const std::vector<ItemRow> sword = parseItems(
		"id\tname\tskill\trank\tdamage\ns\tS\tsword\tmaster\t1d6\n",
		ItemKind::Melee,
		errors
	);
	REQUIRE(sword.size() == 1);
	CHECK(sword[0].rank == Rank::Master);
}

// Plan inventory-ux: what drinking a potion does.
TEST_CASE("items: a potion's effect and amount; a heal needs an amount") {
	MapErrors errors("potions.tsv");
	const std::string head = "id\tname\teffect\tamount\n";
	const std::vector<ItemRow> rows = parseItems(
		head + "h\tH\theal\t10\nc\tC\tcure_poison\t\nn\tN\t\t\n",
		ItemKind::Potion,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 3);
	CHECK(rows[0].potion == PotionEffect::Heal);
	CHECK(rows[0].potionAmount == 10);
	CHECK(rows[1].potion == PotionEffect::CurePoison);
	CHECK(rows[2].potion == PotionEffect::None);
	CHECK(anyHas(itemErrors(head + "h\tH\theal\t\n", ItemKind::Potion), "a heal needs an amount"));
	CHECK(anyHas(itemErrors(head + "h\tH\tfly\t1\n", ItemKind::Potion), "effect: 'fly' is not one of"));
}

// Plan alchemy-base: mana, poison, the power columns and what the drinker notices.
TEST_CASE("items: a potion's per_power, power and says; mana needs an amount") {
	MapErrors errors("potions.tsv");
	const std::string head = "id\tname\teffect\tamount\tper_power\tpower\tsays\n";
	const std::vector<ItemRow> rows = parseItems(
		head + "m\tM\tmana\t5\t2\t10\t\np\tP\tpoison\t\t\t\tit is poison\n",
		ItemKind::Potion,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].potion == PotionEffect::Mana);
	CHECK(rows[0].perPower == 2);
	CHECK(rows[0].power == 10);
	CHECK(rows[1].potion == PotionEffect::Poison);
	CHECK(rows[1].says == "it is poison");
	CHECK(anyHas(itemErrors(head + "m\tM\tmana\t\t\t\t\n", ItemKind::Potion), "a mana needs an amount"));
}

// Plan alchemy-elements: a resistance potion, a draining oil, a reagent's power.
TEST_CASE("items: a resist potion's element, an oil's coat_drain; a reagent's power is 1 unless it says") {
	MapErrors errors("potions.tsv");
	const std::string head = "id\tname\teffect\tamount\tresist\tcoat\tcoat_damage\tcoat_drain\n";
	const std::vector<ItemRow> rows = parseItems(
		head + "r\tR\tresist\t5\tair\t\t\t\nw\tW\t\t\t\tpoison\t1\tyes\n",
		ItemKind::Potion,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].potion == PotionEffect::Resist);
	CHECK(rows[0].resist == DamageType::Air);
	CHECK_FALSE(rows[0].coatDrain);
	CHECK(rows[1].coatDrain);
	CHECK(anyHas(itemErrors(head + "r\tR\tresist\t\tair\t\t\t\n", ItemKind::Potion), "a resist needs an amount"));
	CHECK(anyHas(itemErrors(head + "r\tR\tresist\t5\t\t\t\t\n", ItemKind::Potion), "a resist potion alone"));
	CHECK(anyHas(itemErrors(head + "r\tR\theal\t5\tair\t\t\t\n", ItemKind::Potion), "a resist potion alone"));
	CHECK(anyHas(itemErrors(head + "r\tR\tresist\t5\tpoison\t\t\t\n", ItemKind::Potion), "'poison' has no resistance"));
	MapErrors more("reagents.tsv");
	const std::vector<ItemRow> herbs = parseItems("id\tname\tpower\na\tA\t\nb\tB\t4\n", ItemKind::Reagent, more);
	CHECK(more.empty());
	REQUIRE(herbs.size() == 2);
	CHECK(herbs[0].power == 1);
	CHECK(herbs[1].power == 4);
}

TEST_CASE("items: one id space over the kinds") {
	Tables tables;
	MapErrors first("melee.tsv"), second("misc.tsv");
	addItems(tables, parseItems("id\tname\tskill\tdamage\nknife\tKnife\tdagger\t1d3\n", ItemKind::Melee, first), first);
	addItems(tables, parseItems("id\tname\n\nknife\tKnife\n", ItemKind::Misc, second), second);
	CHECK(first.empty());
	CHECK(second.all() == std::vector<std::string>{"misc.tsv:3: id: 'knife' again (first in items/melee.tsv line 2)"});
	CHECK(tables.items.size() == 1);
	CHECK(tables.item("knife")->kind == ItemKind::Melee);
	CHECK(tables.item("spoon") == nullptr);
}

TEST_CASE("enchantments: groups, effects, amounts and levels") {
	MapErrors errors("e.tsv");
	const std::string head = "id\tname\tapplies\teffect\tamount\tlevels\tprice_factor\n";
	const std::vector<EnchantmentRow> rows = parseEnchantments(
		head + "of_fire\tof Fire\tweapon\tdamage_fire\t1d6\t2-6\t2\nof_might\tof Might\tany\tmight\t3\t\t\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].effect == Effect::DamageFire);
	CHECK(rows[0].levelMin == 2);
	CHECK(rows[0].priceFactor == 2.f);
	CHECK(rows[1].amount == Dice{0, 0, 3});
	CHECK(rows[1].levelMax == MAX_TREASURE_LEVEL);

	MapErrors bad("e.tsv");
	parseEnchantments(head + "of_x\tof X\tworn\tdamage_air\t1d6\t\t\nof_y\tof Y\tall\tluck\t1\t0-3\t\n", bad);
	CHECK(anyHas(bad.all(), "e.tsv:2: applies: damage_air is a weapon's alone"));
	CHECK(anyHas(bad.all(), "e.tsv:3: applies: 'all' is not one of weapon, worn, any"));
	CHECK(anyHas(bad.all(), "e.tsv:3: levels: '0-3' is not a range LO-HI in 1 to 6"));
}

TEST_CASE("the shipped tables load, and every file they name exists") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	checkTableFiles(*tables, TABLES_DIR, MEDIA_DIR, errors);
	CHECK(errors.empty());
	for (const char* id : {"rat", "rat_giant", "rat_plague", "bat", "bat_giant", "bat_vampire"})
		CHECK_MESSAGE(tables->monster(id) != nullptr, id);
	CHECK(tables->monster("rat_giant")->size > tables->monster("rat")->size);
	CHECK(tables->decorRow("tree_oak") != nullptr);
	// Plan forest-flora: the trees' trunks block (the old oak's 2.4 m), the hazel low enough to jump; reeds and ferns
	// are walked through.
	for (const char* id : {"tree_oak_old", "tree_birch", "tree_spruce", "tree_linden", "tree_dead", "bush_hazel"}) {
		CAPTURE(id);
		const DecorRow* row = tables->decorRow(id);
		REQUIRE(row != nullptr);
		CHECK(row->box.solid);
	}
	CHECK(tables->decorRow("tree_oak_old")->box.boxes.at(0).halfX == doctest::Approx(1.2f));
	CHECK(tables->decorRow("bush_hazel")->box.boxes.at(0).height < 1.f);
	for (const char* id : {"reeds", "fern"}) {
		CAPTURE(id);
		REQUIRE(tables->decorRow(id) != nullptr);
		CHECK_FALSE(tables->decorRow(id)->box.solid);
	}
	// Plan village-buildings: the buildings block, their first box too tall to jump; the forge's and the altar's fires;
	// the pier's deck and the elder's porch floor a step up; the gate's way between its towers free.
	for (const char* id :
		 {"log_house",
		  "log_house_small",
		  "log_house_shingle",
		  "log_house_elder",
		  "smithy",
		  "tavern",
		  "granary",
		  "barn",
		  "palisade",
		  "palisade_gate",
		  "altar"}) {
		CAPTURE(id);
		const DecorRow* row = tables->decorRow(id);
		REQUIRE(row != nullptr);
		REQUIRE_FALSE(row->box.boxes.empty());
		CHECK(row->box.boxes[0].height > BodyTuning::JUMP_UP);
	}
	CHECK(tables->decorRow("smithy")->fire == FlameKind::Brazier);
	CHECK(tables->decorRow("altar")->fire == FlameKind::Brazier);
	CHECK(tables->decorRow("pier")->box.boxes.at(0).height <= BodyTuning::STEP);
	CHECK(tables->decorRow("log_house_elder")->box.boxes.at(1).height <= BodyTuning::STEP);
	// Plan peoples-houses: the other peoples' houses block like the village's; the izba's porch is climbed by its step.
	for (const char* id : {"timber_frame_house", "izba", "wooden_church"}) {
		CAPTURE(id);
		const DecorRow* row = tables->decorRow(id);
		REQUIRE(row != nullptr);
		REQUIRE_FALSE(row->box.boxes.empty());
		CHECK(row->box.boxes[0].height > BodyTuning::JUMP_UP);
	}
	// Plan stone-church: the Order's church blocks with its tower (the door in it), its nave and its chancel.
	const DecorRow* stoneChurch = tables->decorRow("stone_church");
	REQUIRE(stoneChurch != nullptr);
	REQUIRE(stoneChurch->box.boxes.size() == 5);
	for (const CollisionBox& b : stoneChurch->box.boxes)
		CHECK(b.height > BodyTuning::JUMP_UP);
	const std::vector<CollisionBox>& izba = tables->decorRow("izba")->box.boxes;
	CHECK(izba.at(2).height <= BodyTuning::STEP);
	CHECK(izba.at(1).height - izba.at(2).height <= BodyTuning::STEP);
	// Plan guild-houses: a house per school, too high to climb, and the screen behind its door.
	for (const char* school : {"fire", "air", "water", "earth", "body", "spirit", "mind"}) {
		CAPTURE(school);
		const DecorRow* row = tables->decorRow(std::string("guild_") + school);
		REQUIRE(row != nullptr);
		REQUIRE_FALSE(row->box.boxes.empty());
		CHECK(row->box.boxes[0].height > BodyTuning::JUMP_UP);
		CHECK(tables->building(std::string(school) + "_guild") != nullptr);
	}
	const std::vector<CollisionBox>& gate = tables->decorRow("palisade_gate")->box.boxes;
	float gapLeft = -100.f, gapRight = 100.f; // the free way round X 0
	for (const CollisionBox& b : gate)
		if (b.offX < 0.f)
			gapLeft = std::max(gapLeft, b.offX + b.halfX);
		else
			gapRight = std::min(gapRight, b.offX - b.halfX);
	CHECK(gapRight - gapLeft > 3.f);
	for (int k = 0; k < ITEM_KINDS; k++)
		CHECK_MESSAGE(
			std::ranges::any_of(tables->items, [k](const ItemRow& i) { return std::to_underlying(i.kind) == k; }),
			ITEM_KIND_FILES[static_cast<size_t>(k)]
		);
	CHECK(tables->enchantments.size() >= 3);

	Tables none;
	none.monsters.push_back({.id = "ghost", .model = "no_such_model", .texture = "no_such_texture", .line = 4});
	std::vector<std::string> missing;
	checkTableFiles(none, "t", MEDIA_DIR, missing);
	CHECK(anyHas(missing, "t/monsters.tsv:4: model: no file media/models/monsters/no_such_model.md3"));
	CHECK(anyHas(missing, "t/monsters.tsv:4: model: no file media/models/monsters/no_such_model_att.md3"));
	CHECK(anyHas(missing, "t/monsters.tsv:4: texture: no file media/textures/monsters/no_such_texture.png"));
}

// Plan building-pictures: a home's inside only behind a home's door.
TEST_CASE("building-pictures: no trade, church, bath, guild or hall shows a home") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
	REQUIRE(party.has_value());
	const auto isHome = [&](const std::string& id) {
		const BuildingRow* b = tables->building(id);
		REQUIRE_MESSAGE(b != nullptr, id);
		return b->picture.starts_with("home_");
	};
	for (const BuildingRow& b : tables->buildings) {
		CAPTURE(b.id);
		if (!b.coaches.empty() || b.heal > 0 || b.donate > 0 || b.cure > 0 || b.steam > 0 || b.id.ends_with("_guild") ||
			b.id.ends_with("_hall") || b.id.ends_with("_church"))
			CHECK_FALSE(isHome(b.id));
	}
	for (const ShopRow& shop : party->shops) {
		CAPTURE(shop.id);
		const NpcRow* keeper = tables->npc(shop.keeper);
		REQUIRE(keeper != nullptr);
		// A walker trades in the street, the fisherman sells his catch at home (plan map-items).
		if (!keeper->building.empty() && shop.id != "fisherman")
			CHECK_FALSE(isHome(keeper->building));
	}
	for (const char* id : {"granary", "prince_terem", "grove_sanctuary", "scriptorium"})
		CHECK_FALSE(isHome(id));
	CHECK(isHome("elder"));
}

TEST_CASE("cows-from-set: the herds' cow (id kept for maps and saves) is the ready-made set's, the trial row gone") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const MonsterRow* cow = tables->monster("cow");
	REQUIRE(cow != nullptr);
	CHECK(cow->model == "cow");
	CHECK(cow->size == doctest::Approx(2.69f)); // the set's model; the old procedural one was 2.8
	CHECK(tables->monster("cow_set") == nullptr);
}

TEST_CASE("region.map names decor and monster rows") {
	Tables tables;
	tables.decor.push_back({.id = "tree_oak"});
	tables.monsters.push_back({.id = "rat"});
	MapErrors errors("r");
	const RegionText text = parseRegionText(
		"region r\nheights h.png scale 1 base 0\nsurfaces s.png\n"
		"decor tree_oak 1 1\ndecor tree_palm 1 1\nmonster rat 1 1\nmonster dragon 1 1\nmodel tree_oak 1 1\n",
		errors
	);
	checkRegionIds(text, tables, errors);
	const std::vector<std::string> expected = {
		"r:8: unknown keyword 'model'",
		"r:5: unknown decor 'tree_palm' (not in decor.tsv)",
		"r:7: unknown monster 'dragon' (not in monsters.tsv)",
	};
	CHECK(errors.all() == expected);
}

TEST_CASE("decor.tsv: a model's flame and where it burns (plan map-indoor)") {
	MapErrors errors("d");
	const std::vector<DecorRow> rows = parseDecor(
		"id\tname\tmodel\ttexture\tfire\tfire_at\n"
		"torch\tTorch\ttorch\t\ttorch\t0 1.7 0.245\n"
		"oak\tOak\toak\t\t\t\n"
		"bad1\tB\tb\t\ttorch\t\n"
		"bad2\tB\tb\t\t\t0 1 0\n"
		"bad3\tB\tb\t\tlamp\t0 1\n"
		"bad4\tB\tb\t\tcandle\t0 1 0\n",
		errors
	);
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].fire == FlameKind::Torch);
	CHECK(rows[0].fireY == doctest::Approx(1.7f));
	CHECK(rows[0].fireZ == doctest::Approx(0.245f));
	CHECK(rows[1].fire == FlameKind::None);
	const std::vector<std::string>& all = errors.all();
	REQUIRE(all.size() == 4);
	CHECK(all[0].find("d:4:") == 0);
	CHECK(all[0].find("a fire needs its place") != std::string::npos);
	CHECK(all[1].find("without a fire") != std::string::npos);
	CHECK(all[2].find("'0 1' is not X Y Z") != std::string::npos);
	CHECK(all[3].find("'candle' is not one of torch, brazier, lamp") != std::string::npos);
}

TEST_CASE("texts (plan invitation-letter): paragraphs of joined lines, comments left out; a missing one is an error") {
	CHECK(
		parseText("# a comment\n\nFirst line\n  and its next.\n\n\nSecond.\n") == "First line and its next.\nSecond."
	);
	CHECK(parseText("").empty());
	std::vector<std::string> errors;
	const std::optional<Tables> shipped = loadTables(TABLES_DIR, errors, "no/such/dir");
	CHECK_FALSE(shipped);
	REQUIRE_FALSE(errors.empty());
	CHECK(std::ranges::any_of(errors, [](const std::string& e) {
		return e.find("items/quest.tsv:") != std::string::npos &&
			   e.find("text: no file no/such/dir/") != std::string::npos;
	}));
}

TEST_CASE("npcs.tsv: `speaks` (plan languages): the tongues apart by spaces, Baltic when empty") {
	MapErrors errors("n");
	const std::vector<NpcRow> rows = parseNpcs(
		"id\tname\trole\tinfo\tbuilding\tspeaks\n"
		"a\tA\tx\ty\thall\t\n"
		"b\tB\tx\ty\thall\tgermanic latin\n",
		{BuildingRow{.id = "hall", .name = "Hall", .picture = "house"}},
		errors
	);
	REQUIRE(errors.all().empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].speaks == std::vector<std::string>{"baltic"});
	CHECK(rows[1].speaks == std::vector<std::string>{"germanic", "latin"});
}

TEST_CASE("bog-dead: rise only with the rising clips, hover only on a flyer, a weakness down to -100") {
	const std::string head =
		"id\tname\tfamily\ttier\tmodel\tsize\tclips\thp\tdamage\tflies\trise\thover\topacity\tresist_fire\n";
	auto errorsOf = [&](const std::string& row) {
		MapErrors errors("m.tsv");
		parseMonsters(head + row, errors);
		return errors.all();
	};
	CHECK(errorsOf("a\tA\ta\t1\ta\t1\trising\t5\t1\t\t9\t\t\t-50\n").empty());
	CHECK(errorsOf("a\tA\ta\t1\ta\t1\tmonster\t5\t1\tyes\t\t0.4\t0.5\t\n").empty());
	CHECK(anyHas(errorsOf("a\tA\ta\t1\ta\t1\tmonster\t5\t1\t\t9\t\t\t\n"), "rises"));
	CHECK(anyHas(errorsOf("a\tA\ta\t1\ta\t1\trising\t5\t1\t\t\t\t\t\n"), "rises"));
	CHECK(anyHas(errorsOf("a\tA\ta\t1\ta\t1\t\t5\t1\t\t\t0.4\t\t\n"), "flyer"));
	CHECK(!errorsOf("a\tA\ta\t1\ta\t1\t\t5\t1\t\t\t\t\t-101\n").empty());
}

TEST_CASE("monster-spells: the shot's type, name, condition and break, and their errors") {
	const auto errorsOf = [](const std::string& cells) {
		MapErrors errors("m.tsv");
		const std::vector<MonsterRow> rows = parseMonsters(
			"id\tname\tfamily\ttier\tmodel\tsize\thp\tdamage\tshot\tshot_range\tshot_type\tshot_name\t"
			"shot_inflicts\tshot_break\nghost\tGhost\tghost\t1\tghost\t1\t5\t1d3\t" +
				cells + "\n",
			errors
		);
		if (errors.empty()) {
			CHECK(rows.at(0).casts() == (rows.at(0).shotType != DamageType::Physical));
			CHECK(rows.at(0).shotInflicts.condition == Condition::Paralysed);
			CHECK(rows.at(0).shotInflicts.percent == 10);
			CHECK(rows.at(0).shotBreaks == 5);
		}
		return errors.all();
	};
	CHECK(errorsOf("3d4\t12\twater\tCold breath\tparalysed 10%\t5").empty());
	CHECK(errorsOf("3d4\t12\t\t\tparalysed 10%\t5").empty()); // an arrow may give a condition too
	CHECK(anyHas(errorsOf("3d4\t12\twater\t\t\t"), "needs its name"));
	CHECK(anyHas(errorsOf("3d4\t12\t\tCold breath\t\t"), "needs its name"));
	CHECK(anyHas(errorsOf("\t\twater\tCold breath\t\t"), "only with a shot"));
	CHECK(anyHas(errorsOf("3d4\t12\twater\tCold breath\tparalysed\t"), "shot_inflicts"));
	CHECK(anyHas(errorsOf("3d4\t12\tcold\tCold breath\t\t"), "shot_type"));
}

TEST_CASE("monster-spells: each type a character resists has a caster on a shipped map") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	std::string maps;
	for (const char* group : {"content/maps/regions", "content/maps/dungeons"})
		for (const auto& entry : std::filesystem::recursive_directory_iterator(group))
			if (entry.path().extension() == ".map") {
				std::ifstream in(entry.path());
				maps += "\n" + std::string(std::istreambuf_iterator<char>(in), {});
			}
	for (const DamageType type :
		 {DamageType::Fire,
		  DamageType::Air,
		  DamageType::Water,
		  DamageType::Earth,
		  DamageType::Poison,
		  DamageType::Body}) {
		CAPTURE(DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]);
		CHECK(std::ranges::any_of(tables->monsters, [&](const MonsterRow& m) {
			return m.casts() && m.shotType == type && maps.find("\nmonster " + m.id + " ") != std::string::npos;
		}));
	}
}

// .gitattributes merges content/tables by union: an edit of one row in two lanes leaves it twice.
TEST_CASE("tables (plan append-conflicts): every table refuses a row that is there twice") {
	Paths::enterRootDir();
	namespace fs = std::filesystem;
	const fs::path copy = fs::temp_directory_path() / ("tables_twice_" + std::to_string(getpid()));
	fs::remove_all(copy);
	fs::copy(TABLES_DIR, copy, fs::copy_options::recursive);
	std::vector<fs::path> files;
	for (const fs::directory_entry& entry : fs::recursive_directory_iterator(copy))
		if (entry.path().extension() == ".tsv")
			files.push_back(entry.path());
	CHECK(files.size() > 30);
	for (const fs::path& file : files) {
		std::ifstream in(file);
		const std::string text{std::istreambuf_iterator<char>(in), {}};
		std::string last;
		std::istringstream lines(text);
		for (std::string line; std::getline(lines, line);)
			if (!line.empty() && line.front() != '#')
				last = line;
		std::ofstream(file, std::ios::app) << '\n' << last << '\n';
		std::vector<std::string> errors;
		loadTables(copy.string(), errors);
		loadPartyTables(copy.string(), errors);
		CHECK_MESSAGE(anyHas(errors, file.filename().string()), file.string(), " takes a row twice: ", last);
		std::ofstream(file, std::ios::trunc) << text;
	}
	fs::remove_all(copy);
}
