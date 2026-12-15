// The monster info box (plan monster-info): its values from the monster's row and live state, every one shown for
// now (plan identify-monster hides some later), and its layout on the 160 x 100 canvas.
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/rules/monster_info.h"
#include <algorithm>
#include <string>
#include <vector>

namespace {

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
	const MonsterInfo info = monsterInfo(oozeRow(), "Ooze", 12, {});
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
	CHECK(monsterInfo(oozeRow(), "Butrimas", 30, {}).name == "Butrimas");
	const MonsterInfo dead = monsterInfo(oozeRow(), "Ooze", -4, {"Dead"});
	CHECK(dead.health == 0);
	CHECK(valueOf(dead.numbers, "Hit points") == "0 / 30");
	CHECK(dead.effects == std::vector<std::string>{"Dead"});
}

TEST_CASE("monster-info: resistance text") {
	CHECK(resistanceText(0) == "0");
	CHECK(resistanceText(25) == "25 %");
	CHECK(resistanceText(IMMUNE) == "Immune");
}

TEST_CASE("monster-info: the box's parts lie inside it, above the party bar; the columns fit their lines") {
	MonsterRow wide = oozeRow();
	wide.hp = 9999; // four digits: far above any row
	wide.armour = 500;
	wide.attack = 500;
	wide.damage = {10, 20, 50};
	const MonsterInfo info = monsterInfo(wide, "Ooze", 9999, {});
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
