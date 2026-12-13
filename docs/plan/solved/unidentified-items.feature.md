# Unidentified items: what they do before identifying

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [data-tables](data-tables.feature.md) first.

## Idea

From the data-tables grill (2026-12-11): items can be unidentified, shown as "Unknown" and their type ("Unknown
sword", "Unknown ring", "Unknown potion"); the type comes from the item's table (skill, slot or kind). Open: what an
unidentified item does. The user's two options:

1. MM's way: identified or not, it behaves the same; identifying only shows its name, bonuses and value.
2. Other games' way: until identified, its magic does not work (or it works at a reduced strength).

## Plan

* Decided (user, 2026-12-11): option 2, its magic is off until identified (not reduced); in design.md.
* The item instance (`Item`, `src/rules/item.h`): its row's id, the enchantment on it and its rolled amount (a damage
  enchantment rolls its dice per hit: amount 0), `identified`. Plain values: a save game stores it as is. The grid
  (`PlacedItem::item`), the doll (`Character::doll`) and the held item carry it instead of an id.
* Which items start unidentified (`foundItem`): every enchanted item, and a row whose new optional `identify` column
  (any item file, 0 to 6, default 0) is above 0: potion of might 2, antidote 1; the healing potion and plain gear are
  known.
* How to identify (`identify`, `canIdentify`, `identifyPower`; implementer's choice): the Identify item skill, MM's
  way. Difficulty (`identifyDifficulty`): the larger of the row's `identify` and the enchantment's lowest treasure
  level. Power: level times the rank's factor (normal 1, expert 2, master 3), grandmaster anything. A right-click on
  an item on the character's screen: that character tries (`identifyAt`); the message line says what happened or what
  it needs. Picking up in the world, shops, scrolls and spells: their plans (design.md Items).
* Magic off: no rule applies enchantments yet (the combat plan will); `activeEnchantment` is the one gate it must use,
  none while unidentified. The tooltip shows the enchantment's line ("Might +3") only once identified.
* Shop price, written down for the shops' plan (design.md Items): an unidentified item sells for its base row's price
  alone, halved; an identified one at `itemValue` (the row's value times the enchantment's price factor). The tooltip
  hides the value until identified.
* The screen: "Unknown ring" (`unknownName`: a weapon's skill, armour's slot, ring, amulet, potion, else item) in the
  tooltip and the refusals, a red `?` mark on its picture, the tooltip says its magic does not work and the power it
  needs.
* Play-test start: party_default.tsv's items take `id+enchantment=amount` (`parseItem`): Egle carries
  `ring_gem+of_might=3` and the potion of might, Gintaras `amulet+of_health=7`; Egle now picks Identify item (was
  meditation) so the party has an identifier.
* Unit tests: `tests/unit/item_test.cpp` (rules), `tests/unit/character_screen_test.cpp` (the screen, the starting
  items).

## Play-test

`bin/game --character 4`, then:
* Egle's ring and potion show a `?`; hover the ring: "Unknown ring", its magic does not work, no value.
* Right-click the ring: "Egle identifies the Gem ring of Might"; its tooltip shows "Might +3" and its value.
* Right-click the potion: "The Unknown potion needs Identify item 2: Egle has 1". With `--skill 4 identify_item
  expert` it identifies.
* Gintaras's amulet (key 3) is unknown: right-click it there, "Gintaras has no Identify item skill"; drag it onto
  Egle's portrait and identify it on her screen.
