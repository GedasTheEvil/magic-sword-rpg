# Inventory screen and paper doll

Status: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs [party-ui](solved/party-ui.feature.md) first.

## Idea

From the party-stats grill (2026-12-11): each character carries an inventory grid of their own, MM's way
([design.md](../design.md#party)); party-stats stores it with the placement and equipping rules. This is the screen:
the grid and the paper doll of [design.md](../design.md#items) (Items), with drag and drop.

## Plan

* Click a portrait (fixed camera) for the character's screen: the paper doll with the slots, the grid beside it.
* Drag an item within the grid, onto the doll (party-stats' equipping rule: refused when the skill is missing or the
  slot is taken), onto another portrait (into that character's grid).
* The item pictures at their grid cells (`media/textures/inventory/`), the doll anchors from the item tables.

## Done

* `src/rules/character_screen.*` (GL-free, `tests/unit/character_screen_test.cpp`): the layout on the 160 x 100 canvas
  (page above the party bar and its message line, the doll's wells, the 14 x 9 grid), the hit tests, `pickUp`,
  `dropTarget`, `drop` (grid, doll by `equip`, portrait into that grid's first free cell; refused: back where it came
  from, the message line says why), `equipRefusal`, `itemText` (the tooltip).
* `src/game/character_view.*` draws it with the ui parts; `main.cpp`: a click on the selected one's portrait or I
  opens it, a portrait click on it shows (and selects) that character, Escape closes it, Tab (free look) too, the
  party holds still while it is open; `--character N` starts on it.
* Starting items: party_default.tsv's optional `items` column (`giveStartingItems`, checked by bin/tablecheck): Darius
  has the sword, plate armour, knight's plate and leather armour; the others a few things each.

Choices (the agent's, the user away): the doll is framed wells, no figure (art later); a drop anywhere on the doll goes
to the item's slot (a ring to the ring well under the pointer, else the first free); a taken slot refuses, no swap
(MM swaps into the hand); a click on another portrait while closed still selects, only the selected one's opens it.
In design.md (UI).

## Play-test

`bin/game --map content/maps/test-region` (the default start), then:
* Click Darius's (the Warrior's, selected) portrait: his screen with the sword and three armours in the grid. Drag the
  sword onto the doll: in the main hand well. Drag it within the grid: it lands where dropped.
* Drag the sword from the doll onto Gintaras's (the Seer's) portrait: the message "Sword to Gintaras"; click his
  portrait: it is in his grid.
* Drag the plate armour onto Gintaras's portrait, then onto his doll: refused, "Gintaras has no Plate skill", it stays
  in the grid. Escape closes the screen.
