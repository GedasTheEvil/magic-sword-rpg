# Monster loot: items and enchanted items from corpses

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20: corpses give only gold ("items come with the loot plan", [design.md](../design.md#combat), Death),
no shop or map has an enchanted item, so the enchantments table and the rings and amulet never show in play. MM's
treasure levels (1 to 6) are in the tables already (`MAX_TREASURE_LEVEL`, the enchantments' levels) and unread.

## Plan

* `monsters.tsv`: a `treasure` column, MM's: a chance and a treasure level (`50% 2`), empty for none (animals, wolves
  carry no items).
* A roll at the kill (saved with the corpse): a base item of that level (a `treasure` level per item row, or by
  value), then a chance of an enchantment whose levels include it, its amount rolled. Enchanted and identify-above-0
  items found unidentified ([Items](../design.md#items)).
* Looting a corpse takes the gold and the item (into the first free cell; a full party leaves the item on the corpse
  and says so).
* Animal parts as items where the lore wants them (a wolf pelt, plan wolves; a bat wing as a reagent?): agent's
  choice, a misc row each.
* Save: the corpse's item, a new tag with an empty default for old saves ([development.md](../development.md#save-games)).
* Unit tests: the roll by seed (level, enchantment, amount), the loot into the grid, the full party.

## Open questions

* Chests in dungeons and regions (MM's): here, or a plan of their own? Default: their own.

## Play-test

* A play script in the bat cave with a strong party: some corpses give an item, now and then "Unknown ring".
