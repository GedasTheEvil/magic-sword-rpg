# Monster loot: items and enchanted items from corpses

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20: corpses give only gold ("items come with the loot plan", [design.md](../../design.md#combat), Death),
no shop or map has an enchanted item, so the enchantments table and the rings and amulet never show in play. MM's
treasure levels (1 to 6) are in the tables already (`MAX_TREASURE_LEVEL`, the enchantments' levels) and unread.

## Plan

* `monsters.tsv`: a `treasure` column, MM's: a chance and a treasure level (`50% 2`), empty for none (animals, wolves
  carry no items).
* A roll at the kill (saved with the corpse): a base item of that level (a `treasure` level per item row, or by
  value), then a chance of an enchantment whose levels include it, its amount rolled. Enchanted and identify-above-0
  items found unidentified ([Items](../../design.md#items)).
* Looting a corpse takes the gold and the item (into the first free cell; a full party leaves the item on the corpse
  and says so).
* Animal parts as items where the lore wants them (a wolf pelt, plan wolves; a bat wing as a reagent?): agent's
  choice, a misc row each.
* Save: the corpse's item, a new tag with an empty default for old saves ([development.md](../../development.md#save-games)).
* Unit tests: the roll by seed (level, enchantment, amount), the loot into the grid, the full party.

## Open questions

* Chests in dungeons and regions (MM's): here, or a plan of their own? Default: their own.

## As built (2026-12-22)

* `src/rules/loot.h`: the roll. An item's treasure level comes from its value (30, 60, 120, 300, 700 gold and more), or
  from a new `treasure` column in armour.tsv and melee.tsv (0 never: the Leitis gear). No books, rune stones, reagents,
  keys. The level of the item is the monster's or the one below; its kind is drawn first, so the many scrolls do not
  crowd out the rest.
* Enchanted by 10 % and 10 % more a level; jewellery always.
* Who carries: drowned man 30 % level 1, bog walker 40 % level 2, bog ghost 60 % level 3, villagers 10 % level 1, guards
  40 % level 2; mummies and the jackal statue for later dungeons. Animals, bats and rats none, as the draft says.
* So the play-test is in the bog, not in the bat cave: only bats live there.
* No animal parts yet (a pelt, a bat wing): no plan or recipe uses them.
* Full packs: the gold is taken once, the item stays, the message says so. Saved (`kill-item`); older saves have none.
* Chests: a plan of their own (the draft's default).

## Play-test

* `bin/game --play tests/play/monster-loot.txt`: the bog, a strong party. Fight the dead (or K kills the nearest), Space
  at each corpse: gold, and from about every second one an item ("... takes the Unknown sword").
* Bruno (3) identifies it in the inventory: its enchantment shows.
* Save with a corpse unlooted, load: it still has its item.
