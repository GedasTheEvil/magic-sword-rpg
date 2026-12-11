# Items that need a skill rank to use

Status: draft 2026-12-11, size S, needs [data-tables](solved/data-tables.feature.md) first.

## Idea

From the data-tables grill (2026-12-11): an item may need more than the bare skill, e.g. plate armour that only an
expert in the plate skill can wear. MM's items need the skill only; this is an addition the user may want later,
not decided.

## Plan

* Decide with the user whether items get a rank requirement at all (the skill ranks are decided: [design.md](../design.md#party), plan
  party-stats).
* If so: an optional `rank` column in the item tables (default: the skill at any rank), checked when equipping, shown
  in the item's tooltip; a unit test.

## Play-test

* A character with plate at normal rank cannot put on the expert plate armour; at expert rank they can.
