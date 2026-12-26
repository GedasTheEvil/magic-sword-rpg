// The duke's guards' armour, shield, helm and spear (plan leitis-gear): the best of their kind short of relics.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"

#include <optional>
#include <string>
#include <vector>

namespace {

const Tables& T() {
	static const Tables tables = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		REQUIRE(t.has_value());
		REQUIRE(errors.empty());
		return *t;
	}();
	return tables;
}

double average(const Dice& d) { return d.count * (d.sides + 1) / 2.0 + d.bonus; }

struct Piece {
	const char* id;
	Slot slot;
	Skill skill;
};

constexpr Piece SET[] = {
	{"leitis_spear", Slot::MainHand, Skill::Spear},
	{"leitis_shield", Slot::OffHand, Skill::Shield},
	{"leitis_helm", Slot::Head, Skill::None},
	{"leitis_armour", Slot::Body, Skill::MediumArmour},
};

} // namespace

TEST_CASE("leitis-gear: each piece is the best of its kind in the tables") {
	const ItemRow& spear = *T().item("leitis_spear");
	for (const ItemRow& row : T().items) {
		CAPTURE(row.id);
		if (row.id.starts_with("leitis_"))
			continue;
		if (row.slot == Slot::Body && row.skill == Skill::MediumArmour)
			CHECK(row.armour < T().item("leitis_armour")->armour);
		if (row.slot == Slot::OffHand)
			CHECK(row.armour < T().item("leitis_shield")->armour);
		if (row.slot == Slot::Head)
			CHECK(row.armour < T().item("leitis_helm")->armour);
		if (row.skill == Skill::Spear) {
			CHECK(average(row.damage) < average(spear.damage));
			CHECK(row.attack < spear.attack);
		}
	}
}

TEST_CASE(
	"leitis-gear: anyone wears the whole set at once with the skills at master, nobody below; the helm needs none"
) {
	Character c;
	for (const Piece& p : SET) {
		CAPTURE(p.id);
		const ItemRow& row = *T().item(p.id);
		const int at = static_cast<int>(p.slot);
		CHECK(row.skill == p.skill);
		if (p.skill != Skill::None) {
			SkillLevel& skill = c.skills[static_cast<size_t>(p.skill)];
			CHECK(canEquip(T(), c, row, at) == EquipCheck::SkillMissing);
			skill = {.level = 7, .rank = Rank::Expert};
			CHECK(canEquip(T(), c, row, at) == EquipCheck::RankTooLow);
			skill.rank = Rank::Master;
		}
		CHECK(equip(T(), c, Item{p.id}, at) == EquipCheck::Ok);
	}
}
