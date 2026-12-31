// Spell scrolls (plan spell-scrolls, src/rules/scrolls.h, FightState::cast): the shipped rows; a cast at the scroll's
// level by one with no skill and no mana, the scroll gone; refused and kept without the letters or the runes, unable,
// insane, recovering, no target; the drop on the doll and the info box.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/scrolls.h"
#include "../../src/rules/shops.h"
#include "../../src/world/region.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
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

const ItemRow& item(std::string_view id) {
	const ItemRow* row = shipped().tables.item(id);
	REQUIRE_MESSAGE(row != nullptr, std::string(id));
	return *row;
}

const SpellRow& spell(std::string_view id) {
	const SpellRow* row = shipped().tables.spell(id);
	REQUIRE(row != nullptr);
	return *row;
}

constexpr int DARIUS = 0; // a Baltic Fighter: rune lore, no letters, no magic
constexpr int BRUNO = 2; // the Germanic Missionary: letters and Latin, no rune lore

// `id` alone in the member's pack, `n` of it.
void pack(Party& p, int member, const char* id, int n = 1) {
	ItemPictures pictures{MEDIA_DIR};
	Character& c = p.members[static_cast<size_t>(member)];
	c.inventory = {};
	const ItemCells cells = pictures.cells(item(id));
	for (int i = 0; i < n; i++) {
		const auto at = c.inventory.freeCell(cells);
		REQUIRE(at);
		REQUIRE(c.inventory.place(Item{id}, at->first, at->second, cells));
	}
}

// A flat region, one monster of 100 health 1.5 m north of the default party.
struct Field {
	Region region;
	Tables tables = shipped().tables;
	Party party = defaultParty(shipped().party);
	Body body;
	std::vector<Obstacle> decor;
	ModelInfo info;
	FightState fight{1};
	std::vector<std::string> errors;
	MapState state;

	explicit Field(bool monster = true) {
		region.width = region.depth = 64;
		region.heights.assign(64 * 64, 0.f);
		region.surfaces.assign(64 * 64, SurfaceKind::Grass);
		MonsterRow rat;
		rat.id = "test-rat";
		rat.name = "Rat";
		rat.hp = 100;
		rat.size = 1.f;
		rat.temper = Temper::Peaceful;
		tables.monsters = {rat};
		if (monster)
			region.text.monsters = {{.id = "test-rat", .x = 64.f, .z = 62.5f}};
		body.x = body.z = 64.f;
		fight.enter(
			MonsterGround(region),
			tables,
			decor,
			state,
			[this](const MonsterRow&, std::vector<std::string>&) { return &info; },
			errors
		);
	}
	FightParty who() { return {&tables, &shipped().party, &party, &body, 0.f}; }
	bool read(int member, const char* id, int character = -1) {
		const ItemRow& scroll = item(id);
		return fight.cast(who(), member, spell(scroll.casts), -1, character, 0, &scroll);
	}
	bool says(const std::string& text) {
		return std::ranges::any_of(fight.takeEvents(), [&](const FightEvent& e) { return e.text == text; });
	}
};

} // namespace

TEST_CASE("spell-scrolls: a scroll and a rune stick for every spell, 2 x 1 and 1 x 2 cells, level 5 at normal") {
	ItemPictures pictures{MEDIA_DIR};
	for (const SpellRow& s : shipped().tables.spells) {
		if (s.rank != Rank::Normal)
			continue;
		CAPTURE(s.id);
		const ItemRow& scroll = item("scroll_" + s.id);
		const ItemRow& stick = item("rune_stick_" + s.id);
		CHECK(scroll.script == Script::Letters);
		CHECK(stick.script == Script::Runes);
		CHECK(itemType(scroll) == "Scroll");
		CHECK(itemType(stick) == "Rune stick");
		const ItemCells wide = pictures.cells(scroll), tall = pictures.cells(stick);
		CHECK(wide.w == 2);
		CHECK(wide.h == 1);
		CHECK(tall.w == 1);
		CHECK(tall.h == 2);
		for (const ItemRow* row : {&scroll, &stick}) {
			CHECK(row->kind == ItemKind::Scroll);
			CHECK(row->casts == s.id);
			CHECK(row->teaches.empty());
			CHECK(scrollSkill(*row).level == 5);
			CHECK(scrollSkill(*row).rank == Rank::Normal);
		}
	}
}

TEST_CASE("magic-expert: a scroll casts an expert spell at expert; every trader of magic's wares fit on the shelf") {
	Field f;
	pack(f.party, DARIUS, "rune_stick_thunderbolt");
	REQUIRE(f.read(DARIUS, "rune_stick_thunderbolt"));
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].damage >= 5); // 1d8 a level, level 5
	CHECK(f.fight.missiles()[0].type == DamageType::Air);
	ItemPictures pictures{MEDIA_DIR};
	const auto cells = [&](const ItemRow& row) { return pictures.cells(row); };
	for (const ShopRow& s : shipped().party.shops) {
		CAPTURE(s.keeper);
		const auto magic = [](const auto& ware) {
			return !item(ware.first).teaches.empty() || !item(ware.first).casts.empty();
		};
		if (std::ranges::any_of(s.stock, magic))
			CHECK(
				shelf(shipped().tables, s, f.party, cells).size() == s.stock.size() + static_cast<size_t>(s.enchanted)
			);
	}
}

TEST_CASE("spell-scroll-looks, rune-stick-looks: a picture per school and rank, 2 x 1 cells a scroll, 1 x 2 a stick") {
	ItemPictures pictures{MEDIA_DIR};
	for (const ItemRow& row : shipped().tables.items) {
		if (row.kind != ItemKind::Scroll)
			continue;
		CAPTURE(row.id);
		const bool stick = row.script == Script::Runes;
		const std::string school = SKILL_NAMES[static_cast<size_t>(spell(row.casts).school)];
		const std::string rank = row.castRank == Rank::Normal
									 ? ""
									 : "_" + std::string(RANK_NAMES[static_cast<size_t>(row.castRank)]);
		CHECK(row.picture == (stick ? "rune_stick_" : "scroll_") + school + rank);
		const ItemCells cells = pictures.cells(row);
		CHECK(cells.w == (stick ? 1 : 2));
		CHECK(cells.h == (stick ? 2 : 1));
	}
}

TEST_CASE("spell-scrolls: the table's errors") {
	MapErrors e("scrolls.tsv");
	const std::string head = "id\tname\tspell\tlevel\tscript\ttongue\tsigns\n";
	CHECK(parseItems(head + "a\tA\tfire_bolt\t\tletters\tlatin\t\n", ItemKind::Scroll, e)[0].castLevel == 5);
	CHECK(e.all().empty());
	for (const char* bad :
		 {"b\tB\tfire_bolt\t0\tletters\tlatin\t\n",
		  "b\tB\tfire_bolt\t5\tletters\t\t\n",
		  "b\tB\tfire_bolt\t5\tnone\t\t\n",
		  "b\tB\tfire_bolt\t5\trunes\t\t\n"}) {
		CAPTURE(bad);
		MapErrors one("scrolls.tsv");
		(void)parseItems(head + bad, ItemKind::Scroll, one);
		CHECK(one.all().size() == 1);
	}
}

TEST_CASE("spell-scrolls: a Fighter without mana or magic casts Fire Bolt at the stick's level; one stick is gone") {
	Field f;
	pack(f.party, DARIUS, "rune_stick_fire_bolt", 2);
	Character& darius = f.party.members[DARIUS];
	darius.mana = 0;
	REQUIRE(schoolSkill(darius, Skill::Fire).level == 0);
	REQUIRE(f.read(DARIUS, "rune_stick_fire_bolt"));
	CHECK(darius.mana == 0);
	CHECK(darius.inventory.items().size() == 1);
	CHECK(f.fight.recovering(DARIUS) > 0.f);
	REQUIRE(f.fight.missiles().size() == 1);
	CHECK(f.fight.missiles()[0].damage == 9); // 4 + 1 a level
	// Not ready yet: the second is kept.
	CHECK_FALSE(f.read(DARIUS, "rune_stick_fire_bolt"));
	CHECK(f.says("Darius is not ready yet"));
	CHECK(darius.inventory.items().size() == 1);
}

TEST_CASE("spell-scrolls: refused and kept: not read, insane, unconscious, no monster, no target, none in the pack") {
	Field f;
	pack(f.party, DARIUS, "scroll_fire_bolt");
	pack(f.party, BRUNO, "rune_stick_fire_bolt");
	Character& darius = f.party.members[DARIUS];
	Character& bruno = f.party.members[BRUNO];
	CHECK_FALSE(f.read(DARIUS, "scroll_fire_bolt"));
	CHECK(f.says("Darius cannot read this: it needs Letters and Latin"));
	CHECK_FALSE(f.read(BRUNO, "rune_stick_fire_bolt"));
	CHECK(f.says("Bruno cannot read this: it needs Rune lore"));
	CHECK(darius.inventory.items().size() == 1);
	CHECK(bruno.inventory.items().size() == 1);
	CHECK_FALSE(f.read(BRUNO, "scroll_fire_bolt")); // Darius's
	CHECK(f.says("Bruno has no Fire Bolt scroll any more"));

	pack(f.party, BRUNO, "scroll_first_aid");
	CHECK_FALSE(f.read(BRUNO, "scroll_first_aid"));
	CHECK(f.says("First Aid: on whom?"));
	for (const Condition c : {Condition::Insane, Condition::Unconscious}) {
		bruno.conditions.set(static_cast<size_t>(c));
		CHECK_FALSE(f.read(BRUNO, "scroll_first_aid", DARIUS));
		bruno.conditions.reset(static_cast<size_t>(c));
	}
	CHECK(bruno.inventory.items().size() == 1);
	darius.health = 1;
	CHECK(f.read(BRUNO, "scroll_first_aid", DARIUS));
	CHECK(darius.health > 1);
	CHECK(bruno.inventory.items().empty());

	Field away(false);
	pack(away.party, BRUNO, "scroll_fire_bolt");
	CHECK_FALSE(away.read(BRUNO, "scroll_fire_bolt"));
	CHECK(away.says("Fire Bolt: no monster in view"));
	CHECK(away.party.members[BRUNO].inventory.items().size() == 1);
}

TEST_CASE("spell-scrolls: a buff lasts by the scroll's level, not the caster's") {
	Field f;
	pack(f.party, BRUNO, "scroll_fire_resistance");
	REQUIRE(f.read(BRUNO, "scroll_fire_resistance"));
	REQUIRE(f.party.members[DARIUS].buffs.size() == 1);
	CHECK(f.party.members[DARIUS].buffs[0].amount == 5); // 1 a level
	CHECK(f.party.members[DARIUS].buffs[0].until == doctest::Approx(5 * 60.0));
}

TEST_CASE("spell-scrolls: dropped on the doll it is handed to the game and stays packed; unread it says why") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	ItemPictures pictures{MEDIA_DIR};
	Party p = defaultParty(pt);
	Rng rng{1};
	const auto onDoll = [&](int member, const char* id) {
		pack(p, member, id);
		const PlacedItem placed = p.members[static_cast<size_t>(member)].inventory.items()[0];
		const HeldItem held{
			.item = placed.item,
			.cells = pictures.cells(item(id)),
			.member = member,
			.cell = std::pair{placed.x, placed.y}
		};
		p.members[static_cast<size_t>(member)].inventory.take(placed.x, placed.y);
		return drop(t, pt, p, member, held, {.on = DropOn::Doll}, pictures, rng, 0.0);
	};
	const Dropped read = onDoll(DARIUS, "rune_stick_fire_bolt");
	CHECK(read.scroll == &item("rune_stick_fire_bolt"));
	CHECK(read.text.empty());
	CHECK(hasItem(p.members[DARIUS], "rune_stick_fire_bolt"));
	const Dropped unread = onDoll(DARIUS, "scroll_fire_bolt");
	CHECK(unread.scroll == nullptr);
	CHECK(unread.text == "Darius cannot read this: it needs Letters and Latin");
	CHECK(unread.event.kind == ActionEvent::Kind::Refused);
	CHECK(hasItem(p.members[DARIUS], "scroll_fire_bolt"));
}

TEST_CASE("spell-scrolls: the info box tells the spell to one who reads it") {
	const Tables& t = shipped().tables;
	const Party p = defaultParty(shipped().party);
	const std::string line = "Casts once: Fire Bolt at level 5, Normal";
	const auto lines = [&](int reader) {
		return itemInfoBox(t, shipped().party, Item{"rune_stick_fire_bolt"}, &p.members[static_cast<size_t>(reader)])
			.lines;
	};
	CHECK(std::ranges::contains(lines(DARIUS), line));
	CHECK_FALSE(std::ranges::contains(lines(BRUNO), line));
}

TEST_CASE("spell-scrolls: Laumkiemis' Guilds of Fire and Air sell their rune sticks, Fire Bolt's for the proofs") {
	const auto sells = [](const char* keeper, std::string_view id) {
		const ShopRow* shop = shopOf(shipped().party, keeper);
		REQUIRE(shop != nullptr);
		CHECK(shop->buys[static_cast<size_t>(ItemKind::Scroll)]);
		return std::ranges::any_of(shop->stock, [&](const auto& w) { return w.first == id; });
	};
	CHECK(sells("ugne", "rune_stick_fire_bolt"));
	CHECK(sells("audrius", "rune_stick_sparks"));
}
