# Items that need a skill rank to use

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size S, needs [data-tables](data-tables.feature.md) first.

## Idea

From the data-tables grill (2026-12-11): an item may need more than the bare skill, e.g. plate armour that only an
expert in the plate skill can wear. MM's items need the skill only; this is an addition the user may want later,
not decided.

## Plan

* Decided (user, 2026-12-11): yes, an optional rank requirement; in design.md.
* If so: an optional `rank` column in the item tables (default: the skill at any rank), checked when equipping, shown
  in the item's tooltip; a unit test.

## Done

* The rule (committed before): `ItemRow::rank`, `EquipCheck::RankTooLow`; knight's plate needs expert plate.
* The inventory screen (plan [inventory-screen](inventory-screen.feature.md)): the item's tooltip says "Needs
  the Plate skill at Expert" (`itemText`); a refused equip says why on the message line (`equipRefusal`: no skill,
  "The Knight's plate needs Plate at Expert: Darius is at Normal", the slot taken). Tests in
  `tests/unit/character_screen_test.cpp`.
* No one in the default party knows plate (the warrior's creation list lacks it): `bin/game --skill N SKILL RANK`
  gives one a skill at a rank for the play-test (`giveSkill`).

## Play-test

`bin/game --character 1 --skill 1 plate normal`, then:
* Hover the knight's plate in Darius's grid: the tooltip says it needs the Plate skill at Expert.
* Drag it onto the doll: refused, "The Knight's plate needs Plate at Expert: Darius is at Normal"; the plain plate
  armour goes on.
* Again with `--skill 1 plate expert`: the knight's plate goes on.
