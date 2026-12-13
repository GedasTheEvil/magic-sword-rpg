# Character screen: the Skills page

Status: draft 2026-12-12, size M, needs [inventory-screen](solved/inventory-screen.feature.md) first.

## Idea

The Skills button under the character screen's grid (plan inventory-screen's rework, user 2026-12-12), MM7's look:
the page in place of the grid, the paper doll panel stays.

## Plan

* The skills by group (weapons, armour, magic, misc), each with its level and rank; skill points left; a click spends
  a point on a skill (party-stats' rule), a tooltip with what the next rank gives.
* The shared look (ui_draw).

## Play-test

* `bin/game`: I, Skills: the skills with levels and ranks; a skill point raises one. 
