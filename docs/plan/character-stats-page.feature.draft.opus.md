# Character screen: the Stats page

Status: draft 2026-12-12, size M, needs [inventory-screen](solved/inventory-screen.feature.md) first.

## Idea

The Stats button under the character screen's grid (plan inventory-screen's rework, user 2026-12-12), MM7's look:
the page in place of the grid, the paper doll panel stays.

## Plan

* Name, class and level, experience; the attributes (base and with bonuses), health, mana, armour class, age;
  the resistances by school; the condition.
* The numbers from party-stats' rules (src/rules/character.*), the shared look (ui_draw), a tooltip per row.

## Play-test

* `bin/game`: I, Stats: the selected character's numbers; another portrait shows theirs. 
