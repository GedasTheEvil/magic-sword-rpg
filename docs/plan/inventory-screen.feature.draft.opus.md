# Inventory screen and paper doll

Status: draft 2026-12-11, size L, needs [party-ui](party-ui.feature.draft.opus.md) first.

## Idea

From the party-stats grill (2026-12-11): each character carries an inventory grid of their own, MM's way
([design.md](../design.md#party)); party-stats stores it with the placement and equipping rules. This is the screen:
the grid and the paper doll of [design.md](../design.md#items) (Items), with drag and drop.

## Plan

* Click a portrait (fixed camera) for the character's screen: the paper doll with the slots, the grid beside it.
* Drag an item within the grid, onto the doll (party-stats' equipping rule: refused when the skill is missing or the
  slot is taken), onto another portrait (into that character's grid).
* The item pictures at their grid cells (`media/textures/inventory/`), the doll anchors from the item tables.

## Play-test

* `bin/game`: click the Warrior's portrait, drag a sword onto the doll: equipped; drag it to the Seer's portrait: in
  the Seer's grid; the Seer cannot equip plate armour.
