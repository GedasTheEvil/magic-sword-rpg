// The monster info box (plan monster-info): its values from the monster's row and live state, what the active
// character's Identify monster rank hides (plan identify-monster), and its layout on the 160 x 100 canvas.
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/paths.h"
#include "../../src/rules/monster_info.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include <array>

namespace {

constexpr MonsterHour NOON{DayPart::Noon, true};

MonsterRow oozeRow() {
	MonsterRow row;
	row.id = "ooze";
	row.name = "Ooze";
	row.hp = 30;
	row.armour = 2;
	row.attack = 8;
	row.damage = {1, 6, 0};
	row.resist[static_cast<size_t>(DamageType::Physical)] = IMMUNE;
	row.resist[static_cast<size_t>(DamageType::Fire)] = 50;
	return row;
}

std::string valueOf(const std::vector<MonsterInfoLine>& lines, const std::string& label) {
	const auto it = std::ranges::find(lines, label, &MonsterInfoLine::label);
	REQUIRE(it != lines.end());
	return it->value;
}

bool inside(const ui::Rect& inner, const ui::Rect& outer) {
	return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
		   inner.y + inner.h <= outer.y + outer.h;
}

// The widest label and value of the lines, in the small font's widest letters, plus the space between them.
float widthOf(const std::vector<MonsterInfoLine>& lines) {
	size_t most = 0;
	for (const MonsterInfoLine& l : lines)
		most = std::max(most, l.label.size() + 1 + l.value.size());
	return static_cast<float>(most) * ui::MONSTER_INFO_CHAR;
}

} // namespace

TEST_CASE("monster-info: the numbers and resistances come from the row, the health from the monster") {
	const MonsterInfo info = monsterInfo(oozeRow(), "Ooze", 12, {}, NOON);
	CHECK(info.name == "Ooze");
	CHECK(info.health == 12);
	CHECK(info.healthMax == 30);
	CHECK(valueOf(info.numbers, "Hit points") == "12 / 30");
	CHECK(valueOf(info.numbers, "Armour class") == "2");
	CHECK(valueOf(info.numbers, "Attack") == "8");
	CHECK(valueOf(info.numbers, "Damage") == "1d6");
	CHECK(valueOf(info.numbers, "Spell") == "None");
	CHECK(info.resistances.size() == DAMAGE_TYPE_NAMES.size()); // every type, once
	CHECK(valueOf(info.resistances, "Physical") == "Immune");
	CHECK(valueOf(info.resistances, "Fire") == "50 %");
	CHECK(valueOf(info.resistances, "Dark") == "0");
	CHECK(info.resistances.back().label == "Physical"); // MM8's order: the schools first
	CHECK(info.effects.empty());
}

TEST_CASE("monster-info: a villager goes by their own name; a corpse has no health and is dead") {
	CHECK(monsterInfo(oozeRow(), "Butrimas", 30, {}, NOON).name == "Butrimas");
	const MonsterInfo dead = monsterInfo(oozeRow(), "Ooze", -4, {"Dead"}, NOON);
	CHECK(dead.health == 0);
	CHECK(valueOf(dead.numbers, "Hit points") == "0 / 30");
	CHECK(dead.effects == std::vector<std::string>{"Dead"});
}

TEST_CASE("monster-info: resistance text") {
	CHECK(resistanceText(0) == "0");
	CHECK(resistanceText(25) == "25 %");
	CHECK(resistanceText(IMMUNE) == "Immune");
	CHECK(resistanceText(-50) == "Weak, +50 %"); // plan bog-dead
}

TEST_CASE("monster-info: the box's parts lie inside it, above the party bar; the columns fit their lines") {
	MonsterRow wide = oozeRow();
	wide.hp = 9999; // four digits: far above any row
	wide.armour = 500;
	wide.attack = 500;
	wide.damage = {10, 20, 50};
	const MonsterInfo info = monsterInfo(wide, "Ooze", 9999, {}, NOON);
	const ui::MonsterInfoLayout l = ui::monsterInfoLayout(
		static_cast<int>(info.numbers.size()),
		static_cast<int>(info.resistances.size())
	);
	CHECK(inside(l.page, {0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM}));
	for (const ui::Rect& r : {l.title, l.health, l.picture, l.effects, l.numbers, l.resistances})
		CHECK(inside(r, l.page));
	CHECK(l.picture.w == l.picture.h);
	CHECK(l.health.y + l.health.h <= l.title.y);
	CHECK(l.picture.y >= l.effects.y + l.effects.h); // the effects under the picture
	CHECK(l.numbers.x >= l.picture.x + l.picture.w);
	CHECK(l.resistances.x >= l.numbers.x + l.numbers.w);
	CHECK(widthOf(info.numbers) + 3.f <= l.numbers.w);
	CHECK(widthOf(info.resistances) + 3.f <= l.resistances.w);
	CHECK(l.numbers.h >= static_cast<float>(info.numbers.size()) * ui::MONSTER_INFO_LINE);
	CHECK(l.resistances.h >= static_cast<float>(info.resistances.size() + 1) * ui::MONSTER_INFO_LINE);
	CHECK(l.effects.h >= 3 * ui::MONSTER_INFO_LINE); // "Effects" and two
}

TEST_CASE("identify-monster: each rank tells more, the rest shows ?") {
	const auto seen = [](std::optional<Rank> rank, bool effectsSeen = false) {
		MonsterInfo info = monsterInfo(oozeRow(), "Ooze", 12, {"Afraid"}, NOON);
		hideUnknown(info, rank, effectsSeen);
		return info;
	};
	SUBCASE("none: the name and the health bar only") {
		const MonsterInfo info = seen(std::nullopt);
		CHECK(info.name == "Ooze");
		CHECK(info.healthKnown);
		for (const MonsterInfoLine& l : info.numbers)
			CHECK(l.value == "?");
		for (const MonsterInfoLine& l : info.resistances)
			CHECK(l.value == "?");
		CHECK(info.effects.empty());
		CHECK_FALSE(info.effectsKnown);
	}
	SUBCASE("normal: hit points and armour") {
		const MonsterInfo info = seen(Rank::Normal);
		CHECK(valueOf(info.numbers, "Hit points") == "12 / 30");
		CHECK(valueOf(info.numbers, "Armour class") == "2");
		CHECK(valueOf(info.numbers, "Attack") == "?");
		CHECK(valueOf(info.numbers, "Damage") == "?");
		CHECK(valueOf(info.numbers, "Spell") == "?");
		CHECK(valueOf(info.resistances, "Fire") == "?");
	}
	SUBCASE("expert: attack, damage and spell too") {
		const MonsterInfo info = seen(Rank::Expert);
		CHECK(valueOf(info.numbers, "Attack") == "8");
		CHECK(valueOf(info.numbers, "Damage") != "?");
		CHECK(valueOf(info.numbers, "Spell") == "None");
		CHECK(valueOf(info.resistances, "Fire") == "?");
		CHECK_FALSE(info.effectsKnown);
	}
	SUBCASE("master: the resistances too") {
		const MonsterInfo info = seen(Rank::Master);
		CHECK(valueOf(info.resistances, "Fire") == "50 %");
		CHECK(valueOf(info.resistances, "Physical") == "Immune");
		CHECK(info.effects.empty());
		CHECK_FALSE(info.effectsKnown);
	}
	SUBCASE("grandmaster: the effects too") {
		const MonsterInfo info = seen(Rank::Grandmaster);
		CHECK(info.effects == std::vector<std::string>{"Afraid"});
		CHECK(info.effectsKnown);
	}
	SUBCASE("See Life from expert shows the effects without the skill; the numbers stay hidden") {
		const MonsterInfo info = seen(std::nullopt, true);
		CHECK(info.effects == std::vector<std::string>{"Afraid"});
		CHECK(valueOf(info.numbers, "Attack") == "?");
	}
	SUBCASE("a corpse is Dead whatever the rank") {
		MonsterInfo info = monsterInfo(oozeRow(), "Ooze", 0, {"Dead"}, NOON);
		hideUnknown(info, std::nullopt, false);
		CHECK(info.effects == std::vector<std::string>{"Dead"});
	}
	SUBCASE("hidden health stays ? / max at normal") {
		MonsterInfo info = monsterInfo(oozeRow(), "Ooze", 12, {}, NOON);
		hideHealth(info);
		hideUnknown(info, Rank::Normal, false);
		CHECK(valueOf(info.numbers, "Hit points") == "? / 30");
	}
}

TEST_CASE("identify-monster: the active character's rank counts, not the party's best") {
	Party party;
	party.members[1].skills[static_cast<size_t>(Skill::IdentifyMonster)] = {4, Rank::Master};
	CHECK(identifyMonsterRank(party, 1) == Rank::Master);
	CHECK_FALSE(identifyMonsterRank(party, 0).has_value());
	CHECK_FALSE(identifyMonsterRank(party, -1).has_value());
	for (const char* label : {"Hit points", "Armour class", "Attack", "Damage", "Spell"})
		CHECK(rankToKnow(label).has_value());
}

TEST_CASE("monster-spells: a caster's spell, its damage and its type, from expert; an archer's shot is none") {
	MonsterRow ghost = oozeRow();
	ghost.shot = {3, 4, 0};
	ghost.shotRange = 12.f;
	CHECK(valueOf(monsterInfo(ghost, "Guard", 30, {}, NOON).numbers, "Spell") == "None");
	CHECK(valueOf(monsterInfo(ghost, "Guard", 30, {}, NOON).numbers, "Shot") == "3d4");
	ghost.shotType = DamageType::Water;
	ghost.shotName = "Cold breath";
	const MonsterInfo info = monsterInfo(ghost, "Bog ghost", 30, {}, NOON);
	CHECK(valueOf(info.numbers, "Spell") == "Cold breath");
	CHECK(valueOf(info.numbers, "Spell damage") == "3d4 water");
	CHECK(std::ranges::none_of(info.numbers, [](const MonsterInfoLine& l) { return l.label == "Shot"; }));
	for (const auto& [rank, spell, damage] :
		 {std::tuple{Rank::Normal, "?", "?"}, {Rank::Expert, "Cold breath", "3d4 water"}}) {
		MonsterInfo told = info;
		hideUnknown(told, rank, false);
		CHECK(valueOf(told.numbers, "Spell") == spell);
		CHECK(valueOf(told.numbers, "Spell damage") == damage);
	}
	// The longest shipped name fits the box's column.
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	for (const MonsterRow& m : tables->monsters)
		for (const MonsterHour& hour : {NOON, MonsterHour{DayPart::Night, true}}) { // plan monster-time-of-day
			CAPTURE(m.id);
			const MonsterInfo shown = monsterInfo(m, m.name, m.hp, {}, hour);
			const ui::MonsterInfoLayout l = ui::monsterInfoLayout(
				static_cast<int>(shown.numbers.size()),
				static_cast<int>(shown.resistances.size())
			);
			CHECK(widthOf(shown.numbers) + 3.f <= l.numbers.w);
		}
}
