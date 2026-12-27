// The action events a drop hands out for its sound (plan action-sounds): an item laid down, put on (cloth or metal), a
// potion drunk, a spell learned or refused, a mix brewed, exploded with its tier, or refused. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/world/tables.h"
#include <optional>
#include <string>
#include <vector>

namespace {

using Kind = ActionEvent::Kind;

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

constexpr int MEMBER = 0;

// A character with an empty grid and doll; items dragged from its top left cell.
struct Dragging {
	Party party = defaultParty(shipped().party);
	ItemPictures pictures{MEDIA_DIR};
	Rng rng;
	Dragging() {
		who().inventory = {};
		who().doll = {};
	}
	Character& who() { return party.members[MEMBER]; }
	Dropped dropOn(const char* id, const DropTarget& target) {
		const HeldItem held{
			.item = Item{.id = id},
			.cells = pictures.cells(*shipped().tables.item(id)),
			.member = MEMBER,
			.cell = std::pair{0, 0}
		};
		return drop(shipped().tables, shipped().party, party, MEMBER, held, target, pictures, rng, 0.0);
	}
	Dropped onDoll(const char* id) {
		return dropOn(
			id,
			{.on = DropOn::Doll, .position = dollPositionFor(shipped().tables, who(), *shipped().tables.item(id))}
		);
	}
	// Mixed into `under`, which lies at (6, 0).
	Dropped mixed(const char* id, const char* under) {
		REQUIRE(who().inventory.place(Item{.id = under}, 6, 0, pictures.cells(*shipped().tables.item(under))));
		return dropOn(id, {.on = DropOn::Mix, .x = 6, .y = 0});
	}
};

} // namespace

TEST_CASE("action-sounds: an item laid in a grid, given away or dropped nowhere is put down; no room is refused") {
	Dragging d;
	CHECK(d.dropOn("dagger", {.on = DropOn::Grid, .x = 4, .y = 0}).event == ActionEvent{Kind::PutDown});
	CHECK(d.dropOn("sword", {.on = DropOn::Grid, .x = 4, .y = 0}).event == ActionEvent{Kind::Refused});
	d.who().inventory = {};
	CHECK(d.dropOn("dagger", {.on = DropOn::Portrait, .member = 1}).event == ActionEvent{Kind::PutDown});
	const Dropped nowhere = d.dropOn("dagger", {});
	CHECK(nowhere.event == ActionEvent{Kind::PutDown});
	CHECK(nowhere.text.empty());
}

TEST_CASE("action-sounds: an item put on sounds of cloth or of metal, swapped too; one not allowed is refused") {
	Dragging d;
	CHECK(d.onDoll("wool_cloak").event == ActionEvent{Kind::EquipCloth});
	CHECK(d.onDoll("iron_helm").event == ActionEvent{Kind::EquipMetal});
	CHECK(d.onDoll("sword").event == ActionEvent{Kind::EquipMetal});
	d.who().skills[static_cast<size_t>(Skill::Dagger)] = {1, Rank::Normal};
	CHECK(d.onDoll("dagger").event == ActionEvent{Kind::EquipMetal}); // the sword swapped into the grid
	d.who().inventory = {};
	CHECK(d.onDoll("plate_armour").event == ActionEvent{Kind::Refused});
	const auto metal = [](const char* id) { return wornAsMetal(*shipped().tables.item(id)); };
	CHECK(metal("plate_armour"));
	CHECK(metal("round_shield"));
	CHECK_FALSE(metal("leather_armour"));
	CHECK_FALSE(metal("leather_boots"));
	CHECK_FALSE(metal("staff"));
}

TEST_CASE("action-sounds: a potion of any colour is drunk; the dead are refused") {
	Dragging d;
	for (const char* id : {"potion_healing", "potion_mana", "essence_poison", "potion_white"})
		CHECK(d.onDoll(id).event == ActionEvent{Kind::Drink});
	d.who().conditions.set(static_cast<size_t>(Condition::Dead));
	CHECK(d.onDoll("potion_white").event == ActionEvent{Kind::Refused});
}

TEST_CASE("action-sounds: a spell learned; the same one again, and one without its school, refused") {
	Dragging d;
	d.party.members[MEMBER] = d.party.members[3]; // Eglė, the sorcerer
	d.who().inventory = {};
	d.who().spells = {};
	const SpellRow* spell = firstSpell(shipped().tables, Skill::Air);
	REQUIRE(spell != nullptr);
	const ItemRow* book = teacherOf(shipped().tables, spell->id, &d.who());
	REQUIRE(book != nullptr);
	CHECK(d.onDoll(book->id.c_str()).event == ActionEvent{Kind::Learn});
	d.who().inventory = {};
	CHECK(d.onDoll(book->id.c_str()).event == ActionEvent{Kind::Refused});
	d.who().inventory = {};
	d.who().spells = {};
	d.who().skills[static_cast<size_t>(Skill::Air)] = {};
	CHECK(d.onDoll(book->id.c_str()).event == ActionEvent{Kind::Refused});
}

TEST_CASE(
	"action-sounds: a mix brewed; a bad one explodes, louder by the higher input's tier; the unconscious refused"
) {
	Dragging d;
	const auto mix = [&](const char* held, const char* under) {
		d.who().inventory = {};
		d.who().health = d.who().healthMax;
		d.who().conditions.reset();
		return d.mixed(held, under).event;
	};
	CHECK(mix("bilberry", "empty_bottle") == ActionEvent{Kind::Brew});
	CHECK(mix("essence_poison", "essence_magic") == ActionEvent{Kind::Explode, 0});
	const std::optional<Rank> tier = mixTier(shipped().tables, "potion_healing");
	REQUIRE(tier);
	CHECK(mix("essence_poison", "potion_healing") == ActionEvent{Kind::Explode, 1 + static_cast<int>(*tier)});
	d.who().inventory = {};
	d.who().conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(d.mixed("bilberry", "empty_bottle").event == ActionEvent{Kind::Refused});
}
