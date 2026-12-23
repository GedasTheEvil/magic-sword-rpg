# Magic shop: scrolls and rune sticks, rings, amulets, belts, boots, cloaks, some enchanted

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size M, prio medium. Needs first: [spell-scrolls](spell-scrolls.feature.md).

## Idea

The user, 2026-12-21: a magic shop sells one-time spells (scrolls, rune sticks: plan
[spell-scrolls](spell-scrolls.feature.md), whose proving-ground towns already need one) and worn small
items: rings, belts, boots, cloaks; some enchanted (`enchantments.tsv`), some plain. Not the guild: the guild is its
school's shop, members only, rune stones and books ([design.md](../../design.md#party), Magic guilds); the magic shop
is open to all and sells no spells to learn.

Items there already: jewellery.tsv (copper ring, gem ring, amulet), armour.tsv (leather boots, leather belt, wool
cloak); doll slots for all of them. Enchantment rolling: plan [monster-loot](../monster-loot.feature.md).

## Plan

* A shop kind `magic` in shops.tsv: its stock scrolls or rune sticks (by the town's faith, as books and stones),
  rings, amulets, belts, boots, gloves, cloaks; what it buys: the same kinds.
* Enchanted stock: a share of the shelf rolled from enchantments.tsv (worn), dearer by the enchantment's value; fixed
  per shop visit or restock (with the restock plan, if any).
* Decided (the user, 2026-12-21): it sells amulets and gloves too (gloves: no item yet, a plain pair and its model
  come here). Shops never sell unidentified items: enchanted stock is known. It teaches identify item and repair
  (plan [skill-teachers](skill-teachers.feature.md)). Most towns have one; Pagirys (Laumkiemis) does not.
* Open: the fire proving grounds are in Pagirys, and design.md says the proving-ground towns have a magic shop that
  sells the scrolls; with none in Pagirys, where does the party get Fire Bolt there (the Sorcerer's own spell only?).
* design.md, Items or Towns: the magic shop and what it sells.
* Unit tests: the stock by kind; enchanted prices; the faith's form of the scroll.

## As built

* No shop kind column: a shop's stock and `buys` say what it is; the new column is `enchanted` (how many pieces).
* Where: Kernavė, the Baltic yard_2 by the square (`magic_shop`, Skaistė). Other towns' come with their shops' plans.
* The open point: Fire Bolt in Pagirys comes from the Guild of Fire's rune sticks (plan spell-scrolls), or Kernavė.
* Leather gloves: armour 1, 20 gold; on the doll, their fist is drawn over the bare one that holds the weapon.

## Play-test

* `bin/game --play tests/play/magic-shop.txt`, F, Trade: scrolls, rune sticks, rings, amulets, belts, gloves, boots, cloaks
  on the shelf; the enchanted ones say so under the pointer ("Gem ring of Might") and cost more.
* Buy a rune stick or a scroll, drop it on the doll of who reads it: the spell is cast.
* Buy an enchanted ring and wear it: its bonus shows on the Stats page.
* Buy gloves and wear them with a weapon: both hands are gloved, the right one round the grip.
* Skaistė teaches Identify item and Repair.
