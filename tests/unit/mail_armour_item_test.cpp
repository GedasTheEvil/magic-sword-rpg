// The mail hauberk (plan mail-armour-item): every weapon and armour skill has an item anyone who learned it can use.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/skill_teachers.h"
#include "../../src/world/tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/people_row.h"
#include "../../src/world/item_row.h"
#include "../../src/world/talk.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include <algorithm>
#include <map>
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

} // namespace

TEST_CASE("mail-armour-item: every weapon and armour skill has an item for the normal rank") {
	for (const SkillRow& skill : shipped().party.skills) {
		if (skill.group != SkillGroup::Weapon && skill.group != SkillGroup::Armour)
			continue;
		CAPTURE(skill.name);
		CHECK(std::ranges::any_of(shipped().tables.items, [&](const ItemRow& row) {
			return row.skill == skill.skill && row.rank == Rank::Normal;
		}));
	}
	CHECK(shipped().party.skill(Skill::MediumArmour).startItem == "mail_hauberk");
}

TEST_CASE("mail-armour-item: between leather and plate, worn with the medium armour skill alone") {
	const Tables& t = shipped().tables;
	const ItemRow& mail = *t.item("mail_hauberk");
	CHECK(mail.armour > t.item("fur_armour")->armour);
	CHECK(mail.armour < t.item("plate_armour")->armour);
	CHECK(mail.value > t.item("fur_armour")->value);
	CHECK(mail.value < t.item("plate_armour")->value);

	constexpr int BODY = static_cast<int>(Slot::Body);
	Character c = defaultParty(shipped().party).members[0];
	CHECK(canEquip(t, c, mail, BODY) == EquipCheck::SkillMissing);
	giveSkill(shipped().party, c, Skill::MediumArmour, Rank::Normal);
	REQUIRE(equip(t, c, Item{mail.id}, BODY) == EquipCheck::Ok);
	const ArmourClass worn = armourClass(t, shipped().party, c);
	CHECK(worn.items == mail.armour);
	CHECK(worn.skills == 1); // the skill's level
}

TEST_CASE("mail-armour-item: sold by the smiths of Ritterburg and Belozersk; Kuzma teaches the skill") {
	const Tables& t = shipped().tables;
	for (const char* keeper : {"reinhold", "kuzma"}) {
		CAPTURE(keeper);
		const ShopRow* s = shopOf(shipped().party, keeper);
		REQUIRE(s != nullptr);
		CHECK(stockLeft(defaultParty(shipped().party), *s, "mail_hauberk") > 0);
	}
	std::vector<std::string> errors;
	const std::map<std::string, Talk> talk = loadTalk(TALK_DIR, t, TABLES_DIR, errors);
	REQUIRE(errors.empty());
	CHECK(
		std::ranges::contains(
			skillsTaught(t, &talk.at(t.npc("kuzma")->talk), shopOf(shipped().party, "kuzma")),
			Skill::MediumArmour
		)
	);
}
